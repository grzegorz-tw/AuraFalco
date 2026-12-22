"""Simplified steady, level-flight energy estimate for the flying-wing concept."""
import argparse
import math
from dataclasses import dataclass


@dataclass(frozen=True)
class Inputs:
    mass_kg: float = 1.5
    span_m: float = 1.5
    area_m2: float = 0.55
    rho: float = 1.225
    cd0: float = 0.035
    efficiency: float = 0.75
    propulsion_efficiency: float = 0.55
    auxiliary_w: float = 8.0
    battery_v: float = 11.1
    battery_ah: float = 3.3
    usable_fraction: float = 0.8
    clmax: float = 1.0

    def __post_init__(self):
        if any(not math.isfinite(v) for v in vars(self).values()):
            raise ValueError("Inputs must be finite")
        if min(self.mass_kg, self.span_m, self.area_m2, self.rho, self.cd0,
               self.efficiency, self.propulsion_efficiency, self.battery_v,
               self.battery_ah, self.usable_fraction, self.clmax) <= 0:
            raise ValueError("Inputs must be positive")
        if self.auxiliary_w < 0 or max(self.efficiency, self.propulsion_efficiency,
                                       self.usable_fraction) > 1:
            raise ValueError("Invalid efficiency, usable fraction or auxiliary load")


def stall_speed(p):
    return math.sqrt(2 * p.mass_kg * 9.81 / (p.rho * p.area_m2 * p.clmax))


def estimate(p, speed):
    if not math.isfinite(speed) or speed <= 0:
        raise ValueError("Speed must be positive and finite")
    weight = p.mass_kg * 9.81
    q = 0.5 * p.rho * speed**2
    ar = p.span_m**2 / p.area_m2
    cl = weight / (q * p.area_m2)
    cd = p.cd0 + cl**2 / (math.pi * p.efficiency * ar)
    drag = q * p.area_m2 * cd
    electrical_w = drag * speed / p.propulsion_efficiency + p.auxiliary_w
    energy_wh = p.battery_v * p.battery_ah * p.usable_fraction
    return cl, drag, electrical_w, 60 * energy_wh / electrical_w


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mass", type=float, default=1.5)
    parser.add_argument("--cd0", type=float, default=0.035)
    parser.add_argument("--span-efficiency", type=float, default=0.75)
    parser.add_argument("--prop-efficiency", type=float, default=0.55)
    parser.add_argument("--aux-w", type=float, default=8)
    parser.add_argument("--usable", type=float, default=0.8)
    args = parser.parse_args()
    p = Inputs(mass_kg=args.mass, cd0=args.cd0, efficiency=args.span_efficiency,
               propulsion_efficiency=args.prop_efficiency, auxiliary_w=args.aux_w,
               usable_fraction=args.usable)
    print(f"Assumed stall speed {stall_speed(p):.2f} m/s")
    print(f"Usable energy {p.battery_v*p.battery_ah*p.usable_fraction:.2f} Wh")
    print("Speed m/s | CL | Drag N | Electrical W | Minutes")
    for speed in (8, 9, 10, 11, 12):
        cl, drag, watts, minutes = estimate(p, speed)
        flag = " (below assumed stall)" if speed < stall_speed(p) else ""
        print(f"{speed:9.1f} | {cl:.3f} | {drag:.2f} | {watts:.1f} | {minutes:.1f}{flag}")
    lower = 1.3 * stall_speed(p)
    speeds = (lower + i * 0.01 for i in range(1001))
    best = max(speeds, key=lambda v: estimate(p, v)[3])
    print(f"Best modeled endurance at >=1.3 × stall: {best:.2f} m/s, {estimate(p,best)[3]:.1f} min")


if __name__ == "__main__":
    main()
