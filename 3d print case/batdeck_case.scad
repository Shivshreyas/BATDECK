// ===================================================================
// BATDECK Parametric Enclosure for Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3
// Design: Desktop Wedge Console (Angled Stream Deck Style)
// ===================================================================

$fn = 60; // Smooth curves

// --- Board & Display Dimensions (in mm) ---
board_w        = 114.6;   // PCB width (with 0.4mm clearance)
board_h        = 67.2;    // PCB height (with 0.4mm clearance)
board_thick    = 13.5;    // Total thickness with components & display
bezel_overlap  = 3.0;     // Overlap on glass perimeter to hold screen
wall_thick     = 2.4;     // Outer wall thickness
corner_radius  = 4.0;     // Outer corner fillet radius

// --- Stand / Wedge Parameters ---
tilt_angle     = 35;      // Tilt angle (degrees) for comfortable desk use
base_pad       = 3.0;     // Bottom thickness under board
lip_height     = 4.0;     // Front retaining lip height

// --- Ports & Cutouts ---
usbc_w         = 13.0;    // USB-C cutout width (fits beefy molded cables)
usbc_h         = 7.0;     // USB-C cutout height
usbc_z_offset  = 4.5;     // Offset from PCB base to USB-C center

// ===================================================================
// Helper Modules
// ===================================================================

// Rounded 2D rectangle
module rounded_rect(w, h, r) {
    hull() {
        translate([r, r]) circle(r);
        translate([w - r, r]) circle(r);
        translate([w - r, h - r]) circle(r);
        translate([r, h - r]) circle(r);
    }
}

// Rounded 3D box
module rounded_box(w, h, d, r) {
    linear_extrude(height = d) {
        rounded_rect(w, h, r);
    }
}

// ===================================================================
// Part 1: Front Bezel / Screen Cradle (Top Half)
// ===================================================================
module front_bezel() {
    outer_w = board_w + 2 * wall_thick;
    outer_h = board_h + 2 * wall_thick;
    depth   = board_thick + wall_thick;

    difference() {
        // Outer shell
        rounded_box(outer_w, outer_h, depth, corner_radius);

        // Screen window cutout (Active display: ~95mm x 57mm)
        translate([wall_thick + bezel_overlap, wall_thick + bezel_overlap, -1])
            cube([board_w - 2 * bezel_overlap, board_h - 2 * bezel_overlap, wall_thick + 2]);

        // Internal cavity for PCB and glass
        translate([wall_thick, wall_thick, wall_thick])
            cube([board_w, board_h, depth + 1]);

        // USB-C port cutout (right/bottom edge depending on board orientation)
        translate([outer_w - wall_thick - 1, outer_h/2 - usbc_w/2, wall_thick + usbc_z_offset])
            cube([wall_thick + 2, usbc_w, usbc_h]);

        // Screw holes for assembly (M2.5 self-tapping / heat-set inserts)
        for (pos = [
            [wall_thick + 3, wall_thick + 3],
            [outer_w - wall_thick - 3, wall_thick + 3],
            [wall_thick + 3, outer_h - wall_thick - 3],
            [outer_w - wall_thick - 3, outer_h - wall_thick - 3]
        ]) {
            translate([pos[0], pos[1], -1])
                cylinder(r = 1.3, h = depth + 2); // 2.6mm hole for M2.5
        }
    }
}

// ===================================================================
// Part 2: Desktop Angled Wedge Base (Bottom Half)
// ===================================================================
module angled_desktop_wedge() {
    outer_w = board_w + 2 * wall_thick;
    outer_h = board_h + 2 * wall_thick;
    wedge_depth = 45; // Rear elevation

    difference() {
        // Wedge body using hull of front and raised rear
        hull() {
            // Front low edge
            translate([0, 0, 0])
                cube([outer_w, 4, 6]);

            // Rear elevated edge (creating ~35 degree tilt)
            translate([0, outer_h - 4, 0])
                cube([outer_w, 4, wedge_depth]);
        }

        // Hollow interior for cable routing and weight reduction
        translate([wall_thick, wall_thick, wall_thick])
            hull() {
                translate([0, 0, 0])
                    cube([outer_w - 2 * wall_thick, 4, 2]);
                translate([0, outer_h - 2 * wall_thick - 8, 0])
                    cube([outer_w - 2 * wall_thick, 4, wedge_depth - wall_thick - 4]);
            }

        // Cable pass-through slot on rear wall
        translate([outer_w / 2 - 12, outer_h - wall_thick - 2, 8])
            cube([24, wall_thick + 4, 12]);

        // Passive ventilation slots on bottom
        for (i = [0 : 5]) {
            translate([outer_w / 2 - 30 + i * 12, outer_h / 2 - 15, -1])
                cube([4, 30, wall_thick + 2]);
        }

        // Anti-slip rubber foot indents (4 corners on bottom base)
        translate([12, 12, -0.5]) cylinder(r = 4.5, h = 1.5);
        translate([outer_w - 12, 12, -0.5]) cylinder(r = 4.5, h = 1.5);
        translate([12, outer_h - 12, -0.5]) cylinder(r = 4.5, h = 1.5);
        translate([outer_w - 12, outer_h - 12, -0.5]) cylinder(r = 4.5, h = 1.5);
    }
}

// ===================================================================
// Preview Layout: Display both parts side-by-side for 3D printing
// ===================================================================

// Part 1: Front Bezel (face down for cleanest top surface)
translate([0, 0, 0])
    front_bezel();

// Part 2: Wedge Stand (placed alongside for slicing)
translate([0, board_h + 20, 0])
    angled_desktop_wedge();
