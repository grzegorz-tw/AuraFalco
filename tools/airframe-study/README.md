# Airframe study tools

These standard-library Python tools estimate steady level-flight energy use and export illustrative scenarios. They are preliminary engineering calculations. They do not model takeoff, maneuvers, wind, structural limits, or validated flight envelopes.

Run from this directory

```powershell
python endurance.py
python scenario_report.py --masses 1.5 1.8 --speeds 8 10 --aux-w 8
python -B -m unittest discover -s . -p "test_*.py"
```

The CSV report uses airspeed in metres per second. Its stall flag depends on an assumed maximum lift coefficient and does not establish a safe operating speed. The default drag, propulsion efficiency, auxiliary power and usable battery fraction are assumptions in `endurance.py`. Replace them with measured values when available.

The calculation assumes a 1.50 m span and 0.55 m² area. The nominal battery is 11.1 V and 3.3 Ah. No airspeed sensor is required for these calculations.
