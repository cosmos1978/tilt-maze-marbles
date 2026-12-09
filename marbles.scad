// 3D-Print-Optimized Enclosure with Flush-Edge Snap-Fit Lid & SS12D10 Slide Switch:
// 1.28" GC9A01 Breakout PCB (jxl V1.1) + LOLIN32 Lite USB-C + GY-291 ADXL345 + SS12D10 Switch
$fn = 72;

// --- Adjustable Dimensions (mm) ---
// 1.28" GC9A01 bare panel / breakout PCB (jxl V1.1)
screen_outer_d      = 36.6;  // Outer diameter across the 4 mounting ears (+clearance)
screen_vis_d        = 32.4;  // Round active viewing opening on front face
screen_chin_w       = 19.0;  // Width of bottom rectangular chin
screen_chin_extend  = 3.8;   // How far chin sticks out past bottom of main circle
screen_total_h      = 3.7;   // 3.5mm display thickness + 0.2mm clearance
front_face_h        = 0.6;   // Thin front bezel face
bezel_step_h        = 0.6;   // Inner bezel step that glass rests against

// LOLIN32 Lite USB-C (25.5 x 49.0 mm)
esp_w               = 25.5;  // Measured board width
esp_l               = 49.0;  // Measured board length
esp_hole_inset_x    = 2.6;   // Hole center distance from left/right long edges
esp_hole_inset_usb  = 6.5;   // Hole center distance from USB-C short edge
esp_hole_inset_ant  = 2.6;   // Hole center distance from PCB antenna short edge
esp_standoff_h      = 4.2;
esp_standoff_od     = 5.0;
esp_standoff_id     = 2.1;   // Pilot hole for M2.5 self-tapping screw

// USB-C cutout on the -Y short end wall
usb_w               = 9.8;
usb_h               = 4.2;
usb_offset_from_esp_center = -6.2;

// GY-291 ADXL345 breakout board (20 x 16 x 5 mm)
adxl_pcb_w          = 16.0;
adxl_pcb_l          = 20.0;
adxl_clearance      = 0.5;
adxl_tray_w         = adxl_pcb_w + adxl_clearance; // 16.5 mm
adxl_tray_l         = adxl_pcb_l + adxl_clearance; // 20.5 mm
adxl_pcb_h          = 1.6;
adxl_hole_spacing_y = 15.0;
adxl_hole_offset_x  = -5.4;
adxl_pin_d          = 2.5;

// SS12D10 3-Pin SPDT Slide Switch (12.7 x 6.6 x 6.4 mm body, 5 mm knob)
sw_body_l           = 12.7;  // Switch body length along Y wall
sw_body_h           = 6.6;   // Switch body height along Z
sw_body_depth       = 6.4;   // Switch body depth into case (excluding 6.8mm pins)
sw_slot_l           = 7.8;   // Exterior slot length for knob + full slide travel
sw_slot_h           = 3.8;   // Exterior slot height for 3.2mm knob + clearance
sw_tol              = 0.35;  // Press-fit cradle clearance

// Case body & Flush Snap-fit lid parameters
wall                = 2.0;   // Perimeter wall thickness
back_plate_h        = 1.6;   // Full-width flush cap thickness
corner_r            = 3.6;
front_chamfer       = 0.8;
back_chamfer        = 0.6;
internal_gap_z      = 17.5;

snap_nub_protrude   = 0.55;  // Snap ridge catch depth (0.45-0.65mm)
snap_lip_h          = 3.2;   // Height of inner snap skirt
snap_tab_w          = 11.0;  // Width of each snap tab

// --- Derived Sizes ---
screen_seat_z = front_face_h + bezel_step_h;
floor_z       = screen_seat_z + screen_total_h;
case_w        = max(esp_w + 2 * wall + 3.6, screen_outer_d + adxl_tray_w + 2 * wall + 5.5);
case_l        = max(esp_l + 2 * wall + 3.6, screen_outer_d + screen_chin_extend + 2 * wall + 4.0);
shell_h       = floor_z + internal_gap_z;
case_h        = shell_h + back_plate_h;

screen_x = -case_w/2 + wall + screen_outer_d/2 + 1.8;
screen_y = screen_chin_extend / 2;

// Position SS12D10 switch on the +X right side wall near the top (+Y) corner
sw_y     = case_l/2 - wall - sw_body_l/2 - 3.5;
sw_z     = floor_z + 1.2 + sw_body_h/2;

// Position ADXL345 right next to the switch on the +X side, shifted slightly -Y for clean clearance
adxl_x   = case_w/2 - wall - adxl_tray_w/2 - 2.0;
adxl_y   = -6.5;

// Inner snap skirt dimensions
skirt_w  = case_w - 2*wall - 0.35;
skirt_l  = case_l - 2*wall - 0.35;

// Position LOLIN32 Lite flush against the -Y inner wall
esp_center_x = 0;
esp_center_y = -skirt_l/2 + esp_l/2 + 0.3;

// USB-C cutout Z-height relative to main shell
usb_z_from_front = shell_h - esp_standoff_h - 1.6 - usb_h/2;

module rounded_box(w, l, h, r) {
    hull() {
        for (x = [-w/2 + r, w/2 - r]) {
            for (y = [-l/2 + r, l/2 - r]) {
                translate([x, y, 0])
                    cylinder(h = h, r = r);
            }
        }
    }
}

module chamfered_box(w, l, h, r, ch) {
    hull() {
        rounded_box(w - 2*ch, l - 2*ch, 0.01, max(0.5, r - ch));
        translate([0, 0, ch])
            rounded_box(w, l, h - ch, r);
    }
}

module screen_pocket_shape(h) {
    chin_bottom_y = -screen_outer_d/2 - screen_chin_extend;
    union() {
        cylinder(h = h, d = screen_outer_d);
        hull() {
            translate([0, -screen_outer_d * 0.15, 0])
                cylinder(h = h, d = screen_outer_d);
            translate([-screen_chin_w/2, chin_bottom_y, 0])
                cube([screen_chin_w, 3.0, h]);
        }
    }
}

module peaked_slot_y(w, h, depth) {
    peak_h = 1.1;
    translate([0, depth/2, 0])
    rotate([90, 0, 0])
    linear_extrude(height = depth) {
        polygon([
            [-w/2, 0],
            [ w/2, 0],
            [ w/2, h - peak_h],
            [ w/2 - peak_h, h],
            [-w/2 + peak_h, h],
            [-w/2, h - peak_h]
        ]);
    }
}

module peaked_slot_x(l, h, depth) {
    peak_h = 1.0;
    translate([-depth/2, 0, -h/2])
    rotate([90, 0, 90])
    linear_extrude(height = depth) {
        polygon([
            [-l/2, 0],
            [ l/2, 0],
            [ l/2, h - peak_h],
            [ l/2 - peak_h, h],
            [-l/2 + peak_h, h],
            [-l/2, h - peak_h]
        ]);
    }
}

module snap_nub_profile(depth, h) {
    lock_h = 0.7;
    ramp_h = h - lock_h;
    polygon([
        [-0.2, 0],
        [depth, 0],
        [depth, lock_h],
        [0, lock_h + ramp_h],
        [-0.2, lock_h + ramp_h]
    ]);
}

module snap_groove_cutter(tab_w, depth, h) {
    clearance_z = 0.25;
    total_h = h + clearance_z;
    rotate([90, 0, 0])
    linear_extrude(height = tab_w + 0.8, center = true) {
        snap_nub_profile(depth + 0.15, total_h);
    }
}

module snap_nub_tab(tab_w, depth, h) {
    rotate([90, 0, 0])
    linear_extrude(height = tab_w, center = true) {
        snap_nub_profile(depth, h);
    }
}

module case_shell() {
    groove_z = shell_h - 2.3;
    groove_h = 1.5;
    right_snap_y = -6.0;

    cradle_w = sw_body_depth + 1.2;
    cradle_l = sw_body_l + sw_tol + 2.4;
    cradle_h = sw_body_h + sw_tol + 1.4;

    // Outer difference ensures the slide switch slot punctures cleanly through BOTH the outer wall and internal cradle
    difference() {
        union() {
            difference() {
                chamfered_box(case_w, case_l, shell_h, corner_r, front_chamfer);

                // Hollow interior cavity
                translate([0, 0, floor_z])
                    rounded_box(case_w - 2*wall, case_l - 2*wall, shell_h, max(1.0, corner_r - wall));

                // Widened screen pocket clearing all 4 brass standoff ears + bottom chin
                translate([screen_x, screen_y, screen_seat_z])
                    screen_pocket_shape(screen_total_h + 1.0);

                // Round external viewing window
                translate([screen_x, screen_y, -0.1])
                    cylinder(h = front_face_h + 0.15, d1 = screen_vis_d + 0.8, d2 = screen_vis_d);
                translate([screen_x, screen_y, front_face_h])
                    cylinder(h = bezel_step_h + 0.2, d = screen_vis_d);

                // Support-free peaked USB-C cutout on the -Y wall
                translate([esp_center_x + usb_offset_from_esp_center, -case_l/2 + wall/2, usb_z_from_front])
                    peaked_slot_y(usb_w, usb_h, wall + 1.5);

                // Internal catch grooves for the 4 snap-fit lid clips
                translate([-(case_w/2 - wall), 0, groove_z])
                    rotate([0, 0, 180])
                        snap_groove_cutter(snap_tab_w, snap_nub_protrude, groove_h);

                translate([case_w/2 - wall, right_snap_y, groove_z])
                    snap_groove_cutter(snap_tab_w, snap_nub_protrude, groove_h);

                translate([0, case_l/2 - wall, groove_z])
                    rotate([0, 0, 90])
                        snap_groove_cutter(snap_tab_w, snap_nub_protrude, groove_h);

                translate([9.0, -case_l/2 + wall, groove_z])
                    rotate([0, 0, -90])
                        snap_groove_cutter(snap_tab_w - 2.0, snap_nub_protrude, groove_h);
            }

            // Internal press-fit cradle for the SS12D10 slide switch on the +X right wall
            translate([case_w/2 - wall - cradle_w/2, sw_y, floor_z + cradle_h/2]) {
                difference() {
                    cube([cradle_w, cradle_l, cradle_h], center = true);
                    // Inner switch housing pocket (open on the inside -X for the 3 solder pins)
                    translate([-0.8, 0, 0])
                        cube([sw_body_depth + 0.4, sw_body_l + sw_tol, sw_body_h + sw_tol], center = true);
                }
            }

            // Single top (+Y) 45-degree retention clip for 3.5mm thick display
            translate([screen_x, screen_y + screen_outer_d/2, floor_z]) {
                hull() {
                    translate([0, 0.7, 0.3])
                        cube([5.5, 1.8, 0.6], center = true);
                    translate([0, -0.7, 1.5])
                        cube([5.0, 1.6, 0.5], center = true);
                }
            }

            // GY-291 ADXL345 (20 x 16 mm) tray & matching 2-hole alignment pins
            translate([adxl_x, adxl_y, floor_z]) {
                difference() {
                    translate([0, 0, 0.8])
                        cube([adxl_tray_w + 2.0, adxl_tray_l + 2.0, 1.6], center = true);
                    translate([0, 0, 1.0])
                        cube([adxl_tray_w, adxl_tray_l, 2.0], center = true);
                }
                for (sy = [-adxl_hole_spacing_y/2, adxl_hole_spacing_y/2]) {
                    translate([adxl_hole_offset_x, sy, 0])
cylinder(h = adxl_pcb_h + 1.4, d1 = adxl_pin_d, d2 = adxl_pin_d - 0.5);
}
}
}
// Complete through-cut for the SS12D10 slide switch knob (cuts all the way from switch pocket out past +X wall)
translate([case_w/2 - wall/2, sw_y, floor_z + cradle_h/2])
peaked_slot_x(sw_slot_l, sw_slot_h, wall + 4.0);
}
}
module back_cover() {
hx     = esp_w/2 - esp_hole_inset_x;
hy_usb = -esp_l/2 + esp_hole_inset_usb;
hy_ant =  esp_l/2 - esp_hole_inset_ant;
nub_z = back_plate_h + 0.8;
nub_h = 1.5;
right_snap_y = -6.0;
translate([0, -case_l - 8, 0]) {
// Full-width outer cap
chamfered_box(case_w, case_l, back_plate_h, corner_r, back_chamfer);
// Stepped inner snap skirt
difference() {
translate([0, 0, back_plate_h])
rounded_box(skirt_w, skirt_l, snap_lip_h, max(0.8, corner_r - wall - 0.15));
translate([0, 0, back_plate_h - 0.1])
rounded_box(skirt_w - 2.2, skirt_l - 2.2, snap_lip_h + 0.3, max(0.5, corner_r - wall - 1.15));
}
// 4 Snap-fit nubs on the inner skirt
translate([-(skirt_w/2 - 0.1), 0, nub_z])
rotate([0, 0, 180])
snap_nub_tab(snap_tab_w, snap_nub_protrude, nub_h);
translate([skirt_w/2 - 0.1, right_snap_y, nub_z])
snap_nub_tab(snap_tab_w, snap_nub_protrude, nub_h);
translate([0, skirt_l/2 - 0.1, nub_z])
rotate([0, 0, 90])
snap_nub_tab(snap_tab_w, snap_nub_protrude, nub_h);
translate([9.0, -skirt_l/2 + 0.1, nub_z])
rotate([0, 0, -90])
snap_nub_tab(snap_tab_w - 2.0, snap_nub_protrude, nub_h);
// Two diagonal screw standoffs ([+hx, hy_usb] and [-hx, hy_ant])
for (pos = [[hx, hy_usb], [-hx, hy_ant]]) {
translate([esp_center_x + pos[0], esp_center_y + pos[1], back_plate_h]) {
difference() {
cylinder(h = esp_standoff_h, d1 = esp_standoff_od + 0.8, d2 = esp_standoff_od);
translate([0, 0, 0.5])
cylinder(h = esp_standoff_h, d = esp_standoff_id);
}
}
}
// Two flat support pads on the opposite corners
for (pos = [[-hx, -esp_l/2 + 2.8], [hx, hy_ant]]) {
translate([esp_center_x + pos[0], esp_center_y + pos[1], back_plate_h])
cylinder(h = esp_standoff_h, d1 = 4.6, d2 = 4.0);
}
}
}
// Render both parts flat on build plate
case_shell();
back_cover();