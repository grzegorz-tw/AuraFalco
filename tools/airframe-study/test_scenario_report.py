import unittest
from scenario_report import rows


class ScenarioTests(unittest.TestCase):
    def test_cartesian_product(self):
        result = list(rows([1.5, 1.8], [8, 10]))
        self.assertEqual(len(result), 4)
        self.assertEqual(result[-1]["mass_kg"], 1.8)
        self.assertEqual(result[-1]["airspeed_m_s"], 10)

    def test_below_assumed_stall_is_flagged(self):
        self.assertTrue(list(rows([1.5], [4]))[0]["below_assumed_stall"])

    def test_invalid_inputs(self):
        for masses, speeds in (([-1], [10]), ([1.5], [0])):
            with self.assertRaises(ValueError):
                list(rows(masses, speeds))
