import unittest
from endurance import Inputs, estimate, stall_speed


class EnduranceTests(unittest.TestCase):
    def test_reference_stall(self):
        self.assertAlmostEqual(stall_speed(Inputs()), 6.61, places=2)

    def test_energy_accounting(self):
        p = Inputs()
        _, _, watts, minutes = estimate(p, 10)
        self.assertAlmostEqual(minutes * watts / 60, 11.1 * 3.3 * 0.8)

    def test_auxiliary_load_reduces_duration(self):
        self.assertLess(estimate(Inputs(auxiliary_w=15), 10)[3],
                        estimate(Inputs(auxiliary_w=8), 10)[3])

    def test_invalid_inputs(self):
        with self.assertRaises(ValueError):
            Inputs(propulsion_efficiency=0)
        with self.assertRaises(ValueError):
            estimate(Inputs(), 0)


if __name__ == "__main__":
    unittest.main()
