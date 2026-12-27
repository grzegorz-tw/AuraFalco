"""Preliminary aerodynamic, structural, and mass/CG calculator for Aura Falco.

Standard-library-only engineering sizing tool for the 1.60 m tailless swept
flying wing baseline. All analytical formulas (neutral point, spar bending,
deflection, Reynolds numbers, and CG balance) are preliminary estimates and
must be verified in XFLR5 / FLZ_Vortex and by unpowered glide tests prior to
powered flight.

Coordinate convention for longitudinal X (mm, positive aft):
    x = 0 mm    : wing root leading edge (LE)
    x < 0 mm    : forward of wing root LE (fuselage pod nose, Pitot, battery)
    x > 0 mm    : aft of wing root LE (wing, spar, FC, motor, pusher prop)
"""

from __future__ import annotations

import argparse
import json
import math
from dataclasses import dataclass, field
from typing import Iterable


G = 9.80665
RHO_AIR = 1.225  # kg/m^3, ISA sea level
MU_AIR = 1.7894e-5  # Pa*s, ISA sea level dynamic viscosity


@dataclass(frozen=True)
class WingGeometry:
    """Trapezoidal swept flying-wing planform parameters."""

    span_m: float = 1.50
    root_chord_m: float = 0.380
    tip_chord_m: float = 0.195
    sweep_le_deg: float = 22.0
    washout_deg: float = 2.0  # geometric twist, tip trailing edge up
    airfoil_name: str = "MH45"
    thickness_ratio: float = 0.0985
    elevon_span_start_frac: float = 0.24  # fraction of half-span
    elevon_span_end_frac: float = 0.94  # leave tip margin for winglet/protection
    elevon_chord_frac: float = 0.23  # average chord fraction
    cl_max_assumed: float = 0.95  # conservative reflex flying-wing estimate
    # Fuselage center-section geometry (used for clearance/reference)
    nose_extension_m: float = 0.14  # pod nose extends ahead of root LE (x = -0.14 m)
    motor_offset_aft_te_m: float = 0.06  # prop plane clearance aft of root TE

    def __post_init__(self) -> None:
        if min(self.span_m, self.root_chord_m, self.tip_chord_m, self.thickness_ratio, self.cl_max_assumed) <= 0:
            raise ValueError("Wing dimensions, thickness ratio, and CLmax must be positive")
        if self.tip_chord_m > self.root_chord_m:
            raise ValueError("Tip chord must not exceed root chord")
        if not (0.0 <= self.sweep_le_deg < 60.0):
            raise ValueError("Leading-edge sweep must be in [0, 60) deg")
        if not (0.0 < self.elevon_span_start_frac < self.elevon_span_end_frac <= 1.0):
            raise ValueError("Invalid elevon span fractions")
        if not (0.0 < self.elevon_chord_frac < 0.5):
            raise ValueError("Invalid elevon chord fraction")


@dataclass(frozen=True)
class SparProperties:
    """Pultruded carbon-fiber main tube spar properties."""

    outer_d_m: float = 0.010
    inner_d_m: float = 0.008
    length_m: float = 1.00  # continuous center-joined main tube (center 0.5 m per side + outer splice)
    youngs_modulus_pa: float = 120e9  # conservative pultruded CFRP E_11 (110-140 GPa typical)
    allowable_stress_pa: float = 600e6  # conservative pultruded CFRP flexural/tensile design limit

    def __post_init__(self) -> None:
        if not (0.0 < self.inner_d_m < self.outer_d_m):
            raise ValueError("Spar inner diameter must be positive and less than outer diameter")
        if self.youngs_modulus_pa <= 0 or self.allowable_stress_pa <= 0:
            raise ValueError("Spar material properties must be positive")


@dataclass(frozen=True)
class MassItem:
    """Single airframe/avionics/propulsion component for mass & CG budget."""

    name: str
    mass_g: float
    x_mm: float  # longitudinal position relative to wing root LE (+aft, -fwd)
    category: str = "other"
    optional: bool = False
    note: str = ""

    def __post_init__(self) -> None:
        if not math.isfinite(self.mass_g) or self.mass_g < 0:
            raise ValueError(f"Mass must be finite and non-negative for {self.name}")
        if not math.isfinite(self.x_mm):
            raise ValueError(f"x_mm must be finite for {self.name}")


@dataclass(frozen=True)
class DerivedWing:
    area_m2: float
    aspect_ratio: float
    taper_ratio: float
    mac_m: float
    y_mac_m: float
    x_le_mac_m: float
    sweep_c4_deg: float
    tip_le_x_m: float
    tip_te_x_m: float
    root_thickness_m: float
    tip_thickness_m: float
    neutral_point_x_m: float
    cg_fwd_8pct_m: float
    cg_nom_6_5pct_m: float
    cg_aft_5pct_m: float
    elevon_single_area_m2: float
    elevon_total_area_m2: float
    elevon_area_ratio: float
    elevon_span_single_m: float
    elevon_chord_inboard_m: float
    elevon_chord_outboard_m: float


def compute_wing_geometry(w: WingGeometry) -> DerivedWing:
    half_span = w.span_m / 2.0
    taper = w.tip_chord_m / w.root_chord_m
    area = 0.5 * (w.root_chord_m + w.tip_chord_m) * w.span_m
    ar = w.span_m**2 / area
    mac = (2.0 / 3.0) * w.root_chord_m * (1.0 + taper + taper**2) / (1.0 + taper)
    y_mac = (w.span_m / 6.0) * (1.0 + 2.0 * taper) / (1.0 + taper)

    tan_le = math.tan(math.radians(w.sweep_le_deg))
    x_le_mac = y_mac * tan_le
    tip_le_x = half_span * tan_le
    tip_te_x = tip_le_x + w.tip_chord_m

    # Quarter-chord sweep: tan(Lam_c4) = tan(Lam_LE) - (c_r - c_t) / (2 * b)
    tan_c4 = tan_le - (w.root_chord_m - w.tip_chord_m) / (2.0 * w.span_m)
    sweep_c4_deg = math.degrees(math.atan(tan_c4))

    # Analytical swept-wing neutral point approximation (25% MAC).
    # Note: 3D tip vortex / taper / low-AR effects typically shift NP slightly;
    # XFLR5 / FLZ_Vortex verification is mandatory before flight.
    np_x = x_le_mac + 0.25 * mac

    cg_fwd = np_x - 0.08 * mac
    cg_nom = np_x - 0.065 * mac
    cg_aft = np_x - 0.05 * mac

    # Elevon sizing (one side)
    y_in = half_span * w.elevon_span_start_frac
    y_out = half_span * w.elevon_span_end_frac
    e_span = y_out - y_in
    c_in = w.root_chord_m - (w.root_chord_m - w.tip_chord_m) * w.elevon_span_start_frac
    c_out = w.root_chord_m - (w.root_chord_m - w.tip_chord_m) * w.elevon_span_end_frac
    ec_in = c_in * w.elevon_chord_frac
    ec_out = c_out * w.elevon_chord_frac
    e_single_area = 0.5 * (ec_in + ec_out) * e_span
    e_total_area = 2.0 * e_single_area

    return DerivedWing(
        area_m2=area,
        aspect_ratio=ar,
        taper_ratio=taper,
        mac_m=mac,
        y_mac_m=y_mac,
        x_le_mac_m=x_le_mac,
        sweep_c4_deg=sweep_c4_deg,
        tip_le_x_m=tip_le_x,
        tip_te_x_m=tip_te_x,
        root_thickness_m=w.root_chord_m * w.thickness_ratio,
        tip_thickness_m=w.tip_chord_m * w.thickness_ratio,
        neutral_point_x_m=np_x,
        cg_fwd_8pct_m=cg_fwd,
        cg_nom_6_5pct_m=cg_nom,
        cg_aft_5pct_m=cg_aft,
        elevon_single_area_m2=e_single_area,
        elevon_total_area_m2=e_total_area,
        elevon_area_ratio=e_total_area / area,
        elevon_span_single_m=e_span,
        elevon_chord_inboard_m=ec_in,
        elevon_chord_outboard_m=ec_out,
    )


def wing_loading(mass_kg: float, area_m2: float) -> tuple[float, float, float]:
    """Return (kg/m^2, g/dm^2, N/m^2)."""
    if mass_kg <= 0 or area_m2 <= 0:
        raise ValueError("Mass and area must be positive")
    kg_m2 = mass_kg / area_m2
    g_dm2 = kg_m2 * 10.0
    n_m2 = kg_m2 * G
    return kg_m2, g_dm2, n_m2


def reynolds_number(speed_m_s: float, chord_m: float, rho: float = RHO_AIR, mu: float = MU_AIR) -> float:
    if speed_m_s <= 0 or chord_m <= 0 or rho <= 0 or mu <= 0:
        raise ValueError("Reynolds number inputs must be positive")
    return rho * speed_m_s * chord_m / mu


def stall_speed_m_s(mass_kg: float, area_m2: float, cl_max: float, rho: float = RHO_AIR) -> float:
    if min(mass_kg, area_m2, cl_max, rho) <= 0:
        raise ValueError("Stall speed inputs must be positive")
    return math.sqrt(2.0 * mass_kg * G / (rho * area_m2 * cl_max))


def spar_check(
    mass_kg: float,
    span_m: float,
    load_factor_g: float,
    spar: SparProperties,
    lift_distribution: str = "elliptic",
) -> dict[str, float]:
    """Root bending moment, peak bending stress, and tip deflection for a half-wing spar.

    Assumes the main carbon tube alone resists 100% of bending (conservative — ignores
    foam/glass/tape skin contribution).
    """
    if min(mass_kg, span_m, load_factor_g) <= 0:
        raise ValueError("mass_kg, span_m, load_factor_g must be positive")
    half_span = span_m / 2.0
    half_lift_n = 0.5 * mass_kg * G * load_factor_g

    # Centroid of lift along half-span (y_cp / (b/2)) and tip deflection coefficient
    if lift_distribution == "elliptic":
        y_cp_frac = 4.0 / (3.0 * math.pi)  # ~0.4244
        # Approximate cantilever tip deflection factor for elliptic load:
        # w_tip ≈ (F * L^3) / (E * I) * 0.145
        defl_factor = 0.145
    elif lift_distribution == "uniform":
        y_cp_frac = 0.5
        defl_factor = 1.0 / 8.0  # exact (q*L^4)/(8EI) = F*L^3/(8EI)
    else:
        raise ValueError(f"Unsupported lift_distribution: {lift_distribution}")

    root_moment_nm = half_lift_n * (y_cp_frac * half_span)
    i_m4 = (math.pi / 64.0) * (spar.outer_d_m**4 - spar.inner_d_m**4)
    c_m = spar.outer_d_m / 2.0
    max_stress_pa = root_moment_nm * c_m / i_m4
    safety_factor = spar.allowable_stress_pa / max_stress_pa
    tip_deflection_m = defl_factor * half_lift_n * half_span**3 / (spar.youngs_modulus_pa * i_m4)

    return {
        "load_factor_g": load_factor_g,
        "half_lift_n": half_lift_n,
        "root_moment_nm": root_moment_nm,
        "area_moment_m4": i_m4,
        "max_stress_mpa": max_stress_pa / 1e6,
        "safety_factor": safety_factor,
        "tip_deflection_mm": tip_deflection_m * 1000.0,
    }


def baseline_mass_items(include_av_pod: bool = False) -> list[MassItem]:
    """Component mass & longitudinal CG budget for Aura Falco (x=0 at wing root LE, +aft)."""
    items = [
        # --- Structure ---
        MassItem("EPP/XPS foam wing cores (L+R, ~0.49 m^2, 30 kg/m^3)", 310.0, 235.0, "structure",
                 note="Approx. volume ~10.3 L with cutouts/taper"),
        MassItem("Wing lamination / glass tape / hinge tape / finish", 95.0, 240.0, "structure",
                 note="Bi-directional filament tape + light covering film"),
        MassItem("Main carbon spar tube 10x8x1000 mm + 8x6 joiner", 58.0, 145.0, "structure",
                 note="Positioned near 28% root chord (x=112..145 mm)"),
        MassItem("Secondary carbon strips (2x 6x1 mm, LE/TE stiffeners)", 42.0, 290.0, "structure"),
        MassItem("Winglets (2x 3 mm corrugated PP / printed mount)", 48.0, 495.0, "structure",
                 note="Outboard tips, x near tip chord center"),
        MassItem("3D-printed hybrid fuselage pod (ASA/PETG shell + rails)", 135.0, 55.0, "structure",
                 note="Includes nose cone, LiPo tray, canopy latch, spar saddle"),
        MassItem("Birch plywood 3 mm bulkheads (spar box + motor firewall)", 48.0, 195.0, "structure",
                 note="Distributed: spar box near x=135, firewall near x=405"),
        MassItem("3D-printed motor mount cradle/shroud (ASA)", 36.0, 415.0, "structure"),
        MassItem("Adhesives (UHU Por, epoxy, CA), Velcro, M3/M4 fasteners", 52.0, 185.0, "structure"),
        # --- Propulsion ---
        MassItem("Motor Redox BL 2000/900 (RDX-BM2009)", 108.0, 435.0, "propulsion",
                 note="Confirmed datasheet mass; includes shaft, excl. X-mount"),
        MassItem("Motor X-mount + prop adapter + M3 screws", 20.0, 422.0, "propulsion"),
        MassItem("Propeller APC 11x5.5E (LP11055E)", 23.0, 458.0, "propulsion",
                 note="279.4 mm dia; ~60 mm aft of root TE for clearance"),
        MassItem("ESC T-Motor AT30A (incl. wires + XT60)", 38.0, 225.0, "propulsion",
                 note="Mounted in top/side cooling duct away from IMU"),
        MassItem("LiPo 3S 3300 mAh 30-35C (XT60, e.g. Gens Ace / Redox / Tattu)", 260.0, -35.0, "propulsion",
                 note="On adjustable CG rail (-85 to +25 mm); typical 242-275 g"),
        # --- Control & Avionics ---
        MassItem("Elevon servos 2x MG90S / Emax ES08MA II + horns/pushrods", 34.0, 315.0, "avionics"),
        MassItem("FC carrier PCB + Seeed XIAO RP2350 + protection + INA226", 30.0, 175.0, "avionics",
                 note="Rigid vibration-damped mount near CG"),
        MassItem("modGY-87 IMU/mag/baro (mounted near CG)", 4.0, 185.0, "avionics"),
        MassItem("GPS GYGPSV1 NEO-8M (25x25 ceramic antenna)", 18.0, 65.0, "avionics",
                 note="Top clear sky view, separated from AV RF & ESC"),
        MassItem("Pitot tube + silicone tubing + SDP810-500Pa", 14.0, -105.0, "avionics",
                 note="Nose-mounted ahead of fuselage stagnation zone"),
        MassItem("868 MHz RC/Telemetry RX + antenna + pigtail", 14.0, 95.0, "avionics",
                 note="Separated from AV/ESC/servo wiring"),
        MassItem("Wiring harness, servo extensions, XT60/shunt leads", 48.0, 190.0, "avionics"),
    ]
    if include_av_pod:
        items.extend([
            MassItem("AV SBC: RPi Zero 2 W (optional pod)", 15.0, 75.0, "av_optional"),
            MassItem("AV camera + mic + cable + heatsink", 18.0, -110.0, "av_optional"),
            MassItem("AV 5V/3A buck converter + USB Wi-Fi dongle + antenna", 36.0, 45.0, "av_optional",
                     note="Dedicated 5V rail, NOT ESC BEC"),
            MassItem("AV pod printable fairing / duct", 22.0, -30.0, "av_optional"),
        ])
    return items


def compute_cg_balance(items: Iterable[MassItem], wing: DerivedWing) -> dict[str, float]:
    items_list = list(items)
    total_mass_g = sum(i.mass_g for i in items_list)
    if total_mass_g <= 0:
        raise ValueError("Total mass must be positive")
    cg_mm = sum(i.mass_g * i.x_mm for i in items_list) / total_mass_g
    np_mm = wing.neutral_point_x_m * 1000.0
    mac_mm = wing.mac_m * 1000.0
    static_margin_pct = (np_mm - cg_mm) / mac_mm * 100.0
    return {
        "total_mass_g": total_mass_g,
        "total_mass_kg": total_mass_g / 1000.0,
        "cg_x_mm": cg_mm,
        "np_x_mm": np_mm,
        "mac_mm": mac_mm,
        "static_margin_pct": static_margin_pct,
        "cg_fwd_limit_mm": wing.cg_fwd_8pct_m * 1000.0,
        "cg_aft_limit_mm": wing.cg_aft_5pct_m * 1000.0,
        "in_safe_range": 5.0 <= static_margin_pct <= 8.0,
    }


def solve_battery_x_for_sm(items: Iterable[MassItem], wing: DerivedWing, target_sm_pct: float = 6.5,
                           battery_prefix: str = "LiPo 3S") -> float:
    """Return required battery x_mm to hit target static margin."""
    items_list = list(items)
    bat = next((i for i in items_list if i.name.startswith(battery_prefix)), None)
    if bat is None or bat.mass_g <= 0:
        raise ValueError(f"Battery item with prefix {battery_prefix!r} not found")
    total_mass = sum(i.mass_g for i in items_list)
    target_cg_mm = (wing.neutral_point_x_m - (target_sm_pct / 100.0) * wing.mac_m) * 1000.0
    other_moment = sum(i.mass_g * i.x_mm for i in items_list if i is not bat)
    return (target_cg_mm * total_mass - other_moment) / bat.mass_g


def build_report(include_av_pod: bool = False) -> dict[str, object]:
    w = WingGeometry()
    dw = compute_wing_geometry(w)
    spar = SparProperties()
    items = baseline_mass_items(include_av_pod=include_av_pod)
    cg = compute_cg_balance(items, dw)
    bat_x_for_6_5 = solve_battery_x_for_sm(items, dw, target_sm_pct=6.5)

    loading_sensitivity = {}
    for m_kg in (1.3, 1.4, 1.5, 1.6, 1.7, 1.8):
        kg_m2, g_dm2, n_m2 = wing_loading(m_kg, dw.area_m2)
        vs = stall_speed_m_s(m_kg, dw.area_m2, w.cl_max_assumed)
        loading_sensitivity[f"{m_kg:.1f}kg"] = {
            "kg_m2": round(kg_m2, 2),
            "g_dm2": round(g_dm2, 2),
            "n_m2": round(n_m2, 2),
            "stall_m_s": round(vs, 2),
            "cruise_12_cl": round((m_kg * G) / (0.5 * RHO_AIR * 12.0**2 * dw.area_m2), 3),
        }

    re_table = {}
    for label, v in (("stall_7.2", 7.2), ("cruise_12", 12.0), ("fast_18", 18.0)):
        re_table[label] = {
            "root": round(reynolds_number(v, w.root_chord_m)),
            "mac": round(reynolds_number(v, dw.mac_m)),
            "tip": round(reynolds_number(v, w.tip_chord_m)),
        }

    spar_4g = spar_check(1.5, w.span_m, 4.0, spar)
    spar_6g = spar_check(1.5, w.span_m, 6.0, spar)

    return {
        "geometry": {
            "span_m": w.span_m,
            "root_chord_m": w.root_chord_m,
            "tip_chord_m": w.tip_chord_m,
            "sweep_le_deg": w.sweep_le_deg,
            "sweep_c4_deg": round(dw.sweep_c4_deg, 2),
            "washout_deg": w.washout_deg,
            "airfoil": w.airfoil_name,
            "area_m2": round(dw.area_m2, 4),
            "aspect_ratio": round(dw.aspect_ratio, 3),
            "taper_ratio": round(dw.taper_ratio, 3),
            "mac_mm": round(dw.mac_m * 1000.0, 1),
            "y_mac_mm": round(dw.y_mac_m * 1000.0, 1),
            "x_le_mac_mm": round(dw.x_le_mac_m * 1000.0, 1),
            "root_thickness_mm": round(dw.root_thickness_m * 1000.0, 1),
            "tip_thickness_mm": round(dw.tip_thickness_m * 1000.0, 1),
            "np_x_mm": round(dw.neutral_point_x_m * 1000.0, 1),
            "cg_fwd_8pct_mm": round(dw.cg_fwd_8pct_m * 1000.0, 1),
            "cg_nom_6_5pct_mm": round(dw.cg_nom_6_5pct_m * 1000.0, 1),
            "cg_aft_5pct_mm": round(dw.cg_aft_5pct_m * 1000.0, 1),
            "elevon_span_single_mm": round(dw.elevon_span_single_m * 1000.0, 1),
            "elevon_chord_in_mm": round(dw.elevon_chord_inboard_m * 1000.0, 1),
            "elevon_chord_out_mm": round(dw.elevon_chord_outboard_m * 1000.0, 1),
            "elevon_area_ratio_pct": round(dw.elevon_area_ratio * 100.0, 2),
        },
        "loading_sensitivity": loading_sensitivity,
        "reynolds": re_table,
        "spar_10x8_cfrp": {
            "4G": {k: round(v, 3) for k, v in spar_4g.items()},
            "6G": {k: round(v, 3) for k, v in spar_6g.items()},
        },
        "mass_cg": {
            **{k: (round(v, 2) if isinstance(v, float) else v) for k, v in cg.items()},
            "battery_x_mm_for_6_5pct_sm": round(bat_x_for_6_5, 1),
            "include_av_pod": include_av_pod,
        },
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--with-av", action="store_true", help="Include optional RPi Zero 2 W AV pod")
    parser.add_argument("--json", action="store_true", help="Output machine-readable JSON report")
    args = parser.parse_args()
    report = build_report(include_av_pod=args.with_av)
    if args.json:
        print(json.dumps(report, indent=2))
        return

    g = report["geometry"]
    print(f"=== Aura Falco {g['span_m']:.2f} m Wing Sizing ({g['airfoil']}) ===")
    print(f"Area: {g['area_m2']:.4f} m^2 | AR: {g['aspect_ratio']:.2f} | Taper: {g['taper_ratio']:.3f}")
    print(f"MAC: {g['mac_mm']:.1f} mm @ y={g['y_mac_mm']:.1f} mm (x_LE_MAC={g['x_le_mac_mm']:.1f} mm)")
    print(f"Sweep LE: {g['sweep_le_deg']:.1f} deg | c/4: {g['sweep_c4_deg']:.2f} deg | Washout: {g['washout_deg']:.1f} deg")
    print(f"Thickness: root {g['root_thickness_mm']:.1f} mm | tip {g['tip_thickness_mm']:.1f} mm")
    print(f"NP (25% MAC approx): {g['np_x_mm']:.1f} mm aft of root LE")
    print(f"Safe CG (5-8% SM): {g['cg_fwd_8pct_mm']:.1f} .. {g['cg_aft_5pct_mm']:.1f} mm (nom 6.5%: {g['cg_nom_6_5pct_mm']:.1f} mm)")
    print(f"Elevon (each): span {g['elevon_span_single_mm']:.1f} mm, chord {g['elevon_chord_in_mm']:.1f}->{g['elevon_chord_out_mm']:.1f} mm, total {g['elevon_area_ratio_pct']:.2f}% S")
    print("\n--- Wing Loading & Stall Sensitivity ---")
    for k, v in report["loading_sensitivity"].items():
        print(f"  {k}: {v['kg_m2']:.2f} kg/m^2 ({v['g_dm2']:.1f} g/dm^2, {v['n_m2']:.1f} N/m^2) | Vs={v['stall_m_s']:.2f} m/s | CL@12={v['cruise_12_cl']:.3f}")
    print("\n--- Reynolds Numbers ---")
    for k, v in report["reynolds"].items():
        print(f"  {k} m/s: root={v['root']:,} | MAC={v['mac']:,} | tip={v['tip']:,}")
    print("\n--- Main Spar 10x8 mm CFRP Check (1.5 kg, elliptic lift) ---")
    for lf, s in report["spar_10x8_cfrp"].items():
        print(f"  {lf}: M_root={s['root_moment_nm']:.2f} Nm | sigma={s['max_stress_mpa']:.1f} MPa | SF={s['safety_factor']:.2f} | tip_defl={s['tip_deflection_mm']:.1f} mm")
    mc = report["mass_cg"]
    print(f"\n--- Mass & CG Budget (with_av={mc['include_av_pod']}) ---")
    print(f"  Total mass: {mc['total_mass_g']:.1f} g ({mc['total_mass_kg']:.3f} kg)")
    print(f"  CG x: {mc['cg_x_mm']:.1f} mm | SM: {mc['static_margin_pct']:.2f}% | safe(5-8%): {mc['in_safe_range']}")
    print(f"  Battery x for 6.5% SM: {mc['battery_x_mm_for_6_5pct_sm']:.1f} mm")


if __name__ == "__main__":
    main()
