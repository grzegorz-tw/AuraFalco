# Airframe study tools

These standard-library Python tools estimate steady level-flight energy use and export illustrative scenarios. They are preliminary engineering calculations. They do not model takeoff, maneuvers, wind, structural limits, or validated flight envelopes.

## Tools

- `endurance.py` / `scenario_report.py` — legacy steady-flight energy estimates (1.50 m / 0.55 m² concept preserved for regression test continuity).
- `wing_calc.py` — preliminary aerodynamic, structural spar bending/deflection, and mass/CG balance calculator for the **1.60 m** Aura Falco baseline (area 0.488 m², MH45 reflex airfoil, 10×8 mm CFRP main spar, 3S 3300 mAh LiPo, Redox BL 2000/900 + APC 11×5.5E pusher).

```powershell
python endurance.py
python scenario_report.py --masses 1.5 1.8 --speeds 8 10 --aux-w 8
python wing_calc.py
python wing_calc.py --with-av
python -B -m unittest discover -s . -p "test_*.py"
```

Note: `wing_calc.py` uses analytical approximations (swept-wing NP at 25% MAC, conservative pultruded CFRP Euler-Bernoulli beam). Final airfoil polars, stability margins, and trim require XFLR5 / FLZ_Vortex analysis and unpowered glide testing.
