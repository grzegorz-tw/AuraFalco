import unittest

from wing_calc import (
    MassItem,
    SparProperties,
    WingGeometry,
    baseline_mass_items,
    build_report,
    compute_cg_balance,
    compute_wing_geometry,
    reynolds_number,
    solve_battery_x_for_sm,
    spar_check,
    stall_speed_m_s,
    wing_loading,
)


class WingCalcTests(unittest.TestCase):
    def test_baseline_geometry(self):
        w = WingGeometry()
        dw = compute_wing_geometry(w)
        # 1.50 m * (0.380 + 0.195) / 2 = 0.43125 m^2 (efficient 1.5 m AR=5.22)
        self.assertAlmostEqual(dw.area_m2, 0.43125, places=4)
        self.assertAlmostEqual(dw.aspect_ratio, 1.50**2 / 0.43125, places=3)
        self.assertAlmostEqual(dw.taper_ratio, 0.195 / 0.380, places=3)
        self.assertAlmostEqual(dw.mac_m, 0.2974, places=3)
        # Safe CG bounds bracket nominal 6.5% SM
        self.assertLess(dw.cg_fwd_8pct_m, dw.cg_nom_6_5pct_m)
        self.assertLess(dw.cg_nom_6_5pct_m, dw.cg_aft_5pct_m)
        self.assertLess(dw.cg_aft_5pct_m, dw.neutral_point_x_m)
        # Elevon ratio in typical 10-20% flying-wing band
        self.assertTrue(0.10 <= dw.elevon_area_ratio <= 0.20)

    def test_wing_loading_and_stall(self):
        kg_m2, g_dm2, n_m2 = wing_loading(1.5, 0.43125)
        self.assertAlmostEqual(kg_m2, 3.4783, places=3)
        self.assertAlmostEqual(g_dm2, 34.783, places=2)
        self.assertAlmostEqual(n_m2, 34.110, places=2)
        vs = stall_speed_m_s(1.5, 0.43125, 0.95)
        self.assertTrue(7.0 < vs < 8.5)

    def test_reynolds_number_scales_linearly(self):
        re1 = reynolds_number(10.0, 0.30)
        re2 = reynolds_number(20.0, 0.30)
        self.assertAlmostEqual(re2, 2.0 * re1, places=5)
        self.assertTrue(150_000 < re1 < 260_000)

    def test_spar_bending_and_deflection(self):
        spar = SparProperties()
        s4 = spar_check(1.5, 1.60, 4.0, spar)
        s6 = spar_check(1.5, 1.60, 6.0, spar)
        self.assertAlmostEqual(s6["root_moment_nm"], 1.5 * s4["root_moment_nm"], places=5)
        self.assertGreater(s4["safety_factor"], 2.0)
        self.assertGreater(s6["safety_factor"], 1.3)
        self.assertLess(s4["tip_deflection_mm"], 80.0)

    def test_mass_and_cg_budget_balance(self):
        dw = compute_wing_geometry(WingGeometry())
        items = baseline_mass_items(include_av_pod=False)
        cg = compute_cg_balance(items, dw)
        # Near 1.5 kg target AUW (+/- 120 g pre-build tolerance)
        self.assertTrue(1350.0 <= cg["total_mass_g"] <= 1550.0)
        bat_x = solve_battery_x_for_sm(items, dw, target_sm_pct=6.5)
        # Verify battery position is physically inside the forward center bay (-135..+140 mm, well ahead of ~185 mm CG)
        self.assertTrue(-135.0 <= bat_x <= 140.0)
        # Check optional AV pod adds mass without breaking computation
        items_av = baseline_mass_items(include_av_pod=True)
        cg_av = compute_cg_balance(items_av, dw)
        self.assertGreater(cg_av["total_mass_g"], cg["total_mass_g"])

    def test_cg_solver_invalid_and_exact(self):
        dw = compute_wing_geometry(WingGeometry())
        items = [
            MassItem("LiPo 3S test", 200.0, 0.0),
            MassItem("Rear motor", 200.0, 400.0),
        ]
        bat_x = solve_battery_x_for_sm(items, dw, target_sm_pct=6.5)
        adjusted = [MassItem("LiPo 3S test", 200.0, bat_x), items[1]]
        cg = compute_cg_balance(adjusted, dw)
        self.assertAlmostEqual(cg["static_margin_pct"], 6.5, places=5)

    def test_invalid_inputs_rejected(self):
        with self.assertRaises(ValueError):
            WingGeometry(root_chord_m=0.2, tip_chord_m=0.3)
        with self.assertRaises(ValueError):
            SparProperties(outer_d_m=0.008, inner_d_m=0.010)
        with self.assertRaises(ValueError):
            wing_loading(-1.0, 0.48)
        with self.assertRaises(ValueError):
            reynolds_number(0.0, 0.3)
        with self.assertRaises(ValueError):
            spar_check(1.5, 1.6, 4.0, SparProperties(), lift_distribution="invalid")

    def test_report_json_structure(self):
        rep = build_report(include_av_pod=True)
        for key in ("geometry", "loading_sensitivity", "reynolds", "spar_10x8_cfrp", "mass_cg"):
            self.assertIn(key, rep)


if __name__ == "__main__":
    unittest.main()
