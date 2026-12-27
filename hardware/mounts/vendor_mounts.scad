// Aura Falco — Parametric component mounts from vendor-verified dimensions
// Source: docs/hardware/vendor_mount_dimensions.md (2026-12-27)
// Units: mm. Verify X-mount cross pitch & LiPo brick with calipers before flight print.

$fn = 48;

// Clearances & wall thickness
clr = 0.35;
wall = 2.4;
base_t = 3.0;

// 1. Redox BL 2000/900 (RDX-BM2009) pusher motor plate (dia 37 mm, len 33 mm, shaft 4 mm)
module motor_plate_redox(x_mount_pitch_a = 16.0, x_mount_pitch_b = 19.0, plate_t = 5.0) {
    difference() {
        union() {
            cylinder(d = 46, h = plate_t);
            translate([-23, -23, 0]) cube([46, 23, plate_t]);
        }
        // Center shaft / ventilation bore
        translate([0, 0, -0.5]) cylinder(d = 12, h = plate_t + 1);
        // 4x slotted mounting holes covering 16 mm and 19 mm X-mount pitches
        for (ang = [45, 135, 225, 315]) {
            rotate([0, 0, ang])
                hull() {
                    translate([x_mount_pitch_a, 0, -0.5]) cylinder(d = 3.3, h = plate_t + 1);
                    translate([x_mount_pitch_b, 0, -0.5]) cylinder(d = 3.3, h = plate_t + 1);
                }
        }
        // 4x cooling slots
        for (ang = [0, 90, 180, 270]) {
            rotate([0, 0, ang])
                translate([13, 0, -0.5]) cylinder(d = 6.5, h = plate_t + 1);
        }
        // 4x firewall attachment holes (M3)
        for (sx = [-18, 18], sy = [-18, 18]) {
            translate([sx, sy, -0.5]) cylinder(d = 3.3, h = plate_t + 1);
        }
    }
}

// 2. Hitec HS-311 servo pocket (40.0 x 20.0 x 36.5 mm body; 52.8 mm incl tabs; 47.8 x 10.0 mm holes)
module servo_mount_hs311() {
    body_l = 40.0 + clr * 2;
    body_w = 20.0 + clr * 2;
    outer_l = 58.0;
    outer_w = body_w + wall * 2;
    flange_t = 4.0;
    difference() {
        translate([-outer_l/2, -outer_w/2, 0]) cube([outer_l, outer_w, flange_t]);
        translate([-body_l/2, -body_w/2, -0.5]) cube([body_l, body_w, flange_t + 1]);
        // 4x tab holes (47.8 mm longitudinal, 10.0 mm transverse)
        for (sx = [-47.8/2, 47.8/2], sy = [-5.0, 5.0]) {
            translate([sx, sy, -0.5]) cylinder(d = 2.6, h = flange_t + 1);
        }
    }
}

// 3. Raspberry Pi Zero 2 W carrier (65 x 30 mm; 4x M2.5 at 58 x 23 mm)
module rpi_zero2w_standoffs(post_h = 5.0) {
    plate_l = 65.0 + 4.0;
    plate_w = 30.0 + 4.0;
    difference() {
        union() {
            translate([-plate_l/2, -plate_w/2, 0]) cube([plate_l, plate_w, base_t]);
            for (sx = [-29.0, 29.0], sy = [-11.5, 11.5]) {
                translate([sx, sy, base_t]) cylinder(d = 6.0, h = post_h);
            }
        }
        // Weight-reduction window
        translate([-22, -8, -0.5]) cube([44, 16, base_t + 1]);
        // 4x M2.5 mounting holes
        for (sx = [-29.0, 29.0], sy = [-11.5, 11.5]) {
            translate([sx, sy, -0.5]) cylinder(d = 2.75, h = base_t + post_h + 1);
        }
    }
}

// 4. Pololu D24V50F5 buck mount (17.8 x 20.3 mm; 2x M2 holes separated 13.5 x 13.5 mm)
module pololu_d24v50f5_mount(post_h = 3.0) {
    difference() {
        union() {
            translate([-11, -12, 0]) cube([22, 24, base_t]);
            translate([-6.75, -6.75, base_t]) cylinder(d = 5.0, h = post_h);
            translate([ 6.75,  6.75, base_t]) cylinder(d = 5.0, h = post_h);
        }
        translate([-6.75, -6.75, -0.5]) cylinder(d = 2.2, h = base_t + post_h + 1);
        translate([ 6.75,  6.75, -0.5]) cylinder(d = 2.2, h = base_t + post_h + 1);
    }
}

// 5. GY-GPSV3-NEO-M8N PCB + 25.5x25.5 mm ceramic patch tray (36.0 x 25.8 mm)
module gps_neo_m8n_tray() {
    inner_l = 36.0 + clr * 2;
    inner_w = 25.8 + clr * 2;
    difference() {
        translate([-inner_l/2 - wall, -inner_w/2 - wall, 0])
            cube([inner_l + wall*2, inner_w + wall*2, base_t + 3.0]);
        translate([-inner_l/2, -inner_w/2, base_t])
            cube([inner_l, inner_w, 4.0]);
        // Cable exit notch
        translate([inner_l/2 - 1, -6, base_t])
            cube([wall + 2, 12, 4.0]);
        // Center weight cutout
        translate([-10, -7, -0.5]) cube([20, 14, base_t + 1]);
    }
}

// 6. Rigid modGY-87 IMU pad (~22 x 17 mm)
module imu_gy87_pad() {
    inner_l = 22.0 + clr * 2;
    inner_w = 17.0 + clr * 2;
    difference() {
        translate([-inner_l/2 - wall, -inner_w/2 - wall, 0])
            cube([inner_l + wall*2, inner_w + wall*2, base_t + 2.5]);
        translate([-inner_l/2, -inner_w/2, base_t])
            cube([inner_l, inner_w, 3.5]);
        // Header notch
        translate([-inner_l/2 - wall - 0.5, -inner_w/2 + 2, base_t])
            cube([wall + 1.5, inner_w - 4, 3.5]);
    }
}

// 7. T-Motor AT30A ESC cooling cradle (42 x 25 x 8 mm, open airflow + zip-tie slots)
module esc_at30a_cradle() {
    l = 42.0 + clr * 2;
    w = 25.0 + clr * 2;
    difference() {
        translate([-l/2 - wall, -w/2 - wall, 0])
            cube([l + wall*2, w + wall*2, base_t + 5.0]);
        translate([-l/2, -w/2, base_t])
            cube([l, w, 6.0]);
        // Airflow cutout underneath
        translate([-15, -8, -0.5]) cube([30, 16, base_t + 1]);
        // Zip-tie slots
        for (sx = [-12, 12]) {
            translate([sx - 2, -w/2 - wall - 0.5, base_t + 0.8])
                cube([4, w + wall*2 + 1, 2.2]);
        }
    }
}

// Arrange all parts flat on the build plate for quick visual check / export
translate([  0,   0, 0]) motor_plate_redox();
translate([ 70,   0, 0]) servo_mount_hs311();
translate([150,   0, 0]) rpi_zero2w_standoffs();
translate([  0, -55, 0]) pololu_d24v50f5_mount();
translate([ 55, -55, 0]) gps_neo_m8n_tray();
translate([115, -55, 0]) imu_gy87_pad();
translate([175, -55, 0]) esc_at30a_cradle();
