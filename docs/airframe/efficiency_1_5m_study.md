# 1.50 m Efficient Flying-Wing Architecture Study

Comparing the current `Airframe concept/` 1.50 m CAD baseline against slimmer, higher-aspect-ratio **1.50 m** variants designed to reduce parasitic and induced drag while preserving cruise/top speed (target mass: **1.50 kg**, MH45 9.85% airfoil, `ρ = 1.225 kg/m³`, assumed whole-aircraft `CLmax = 0.95` and `e = 0.80`).

| Variant (all 1.50 m span) | Root / Tip chord | Gross area | Aspect Ratio (AR) | Wing loading | Est. stall (`CL=0.95`) | `CL` @ 12 m/s | `CDi` @ 12 m/s (`e=0.80`) | Wetted area delta vs CAD |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| **Current CAD (`Airframe concept/`)** | 480 / 253 mm | 0.550 m² | 4.09 | 2.73 kg/m² | 6.8 m/s | 0.303 | 0.0089 | baseline |
| **Balanced 1.50 m** | 400 / 210 mm | 0.458 m² | 4.92 | 3.28 kg/m² | 7.4 m/s | 0.365 | 0.0108 | **−17%** |
| **Efficient 1.50 m (`wing_calc.py` default)** | **380 / 195 mm** | **0.431 m²** | **5.22** | **3.48 kg/m²** | **7.7 m/s** | **0.387** | **0.0114** | **−22%** |
| **High-speed / slim 1.50 m** | 360 / 180 mm | 0.405 m² | 5.56 | 3.70 kg/m² | 7.9 m/s | 0.412 | 0.0122 | **−26%** |

### Why smaller chord improves real cruise efficiency at speed
Total drag at cruise speed $V$ is $D = \frac{1}{2}\rho V^2 S C_{D0} + \frac{2(mg)^2}{\pi e \rho V^2 b^2}$:
- At **fixed 1.50 m span ($b$) and mass ($m$)**, induced drag force $\frac{2(mg)^2}{\pi e \rho V^2 b^2}$ is **identical** across all rows (it depends on span loading $m/b$, NOT chord or $S$!).
- Cutting gross wing area from `0.550 m²` to **`0.431 m²` (−22%)** directly cuts **parasitic/profile drag force** ($\frac{1}{2}\rho V^2 S C_{D0}$) by ~20%+ at high cruise speeds (12–18 m/s) **and** cuts foam core mass by ~50–70 g!
- Best additional efficiency levers for **1.50 m**:
  1. **Reduce total mass** (every −150 g cuts induced drag force by **−19%**!).
  2. **Clean winglets / blended center pod** (no sharp wing–pod intersection step; flush hatch).
  3. **Smoother surface finish + gap-sealed elevon hinges** (reduces $C_{D0}$ and prevents transition trips at $Re \approx 150\text{k}–280\text{k}$).
  4. **Verify MH45 vs PW51 / S5010 in XFLR5 / FLZ_Vortex** at exact 1.50 m sweep, washout, and measured AUW before cutting foam cores.
