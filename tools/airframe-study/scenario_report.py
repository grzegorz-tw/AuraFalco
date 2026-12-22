"""Export illustrative steady-flight scenarios as CSV."""
import argparse
import csv
import sys
from endurance import Inputs, estimate, stall_speed


def rows(masses, speeds, auxiliary_w=8.0):
    for mass in masses:
        p = Inputs(mass_kg=mass, auxiliary_w=auxiliary_w)
        for speed in speeds:
            cl, drag, watts, minutes = estimate(p, speed)
            yield {
                "mass_kg": mass,
                "airspeed_m_s": speed,
                "assumed_stall_m_s": round(stall_speed(p), 3),
                "lift_coefficient": round(cl, 4),
                "drag_n": round(drag, 3),
                "electrical_w": round(watts, 3),
                "modeled_minutes": round(minutes, 2),
                "below_assumed_stall": speed < stall_speed(p),
            }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--masses", type=float, nargs="+", default=[1.5], help="Masses in kg")
    parser.add_argument("--speeds", type=float, nargs="+", default=[8, 10, 12],
                        help="Airspeeds in m/s")
    parser.add_argument("--aux-w", type=float, default=8, help="Auxiliary power in W")
    args = parser.parse_args()
    try:
        result = list(rows(args.masses, args.speeds, args.aux_w))
    except ValueError as exc:
        parser.error(str(exc))
    writer = csv.DictWriter(sys.stdout, fieldnames=list(result[0]))
    writer.writeheader()
    writer.writerows(result)


if __name__ == "__main__":
    main()
