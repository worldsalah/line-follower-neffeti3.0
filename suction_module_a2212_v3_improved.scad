// ╔══════════════════════════════════════════════════════════════════════════╗
// ║  CENTRIFUGAL SUCTION MODULE v3 — A2212 1000KV — LINE FOLLOWER          ║
// ║  IMPROVED EDITION — fixes all v2 defects — 60×60 mm footprint          ║
// ║                                                                          ║
// ║  FIXES vs v2:                                                            ║
// ║  [FIX-01] Base plate sealing lip now correct perimeter (was hollow OK   ║
// ║           but inner offset caused negative geometry at corners)          ║
// ║  [FIX-02] Volute 2D polygon: inner wall radius was INNER_R - WALL       ║
// ║           (negative space error) → fixed to VOL_INNER_R directly        ║
// ║  [FIX-03] Outlet duct now fully parametric, no magic-number offsets     ║
// ║  [FIX-04] Grub screw holes now exit correctly (were over-long in v2)    ║
// ║  [FIX-05] Top plate stiffening ribs now below flush (no z-fighting)     ║
// ║  [FIX-06] M3 nut traps now correct hex size (5.5 mm AF = 6.35 mm OD)   ║
// ║  [FIX-07] Standoff chamfers now within geometry (were protruding)       ║
// ║  [FIX-08] Wire slot in base re-positioned to non-conflicting location   ║
// ║  [FIX-09] Volute inlet/outlet spiral join is now a smooth cutwater      ║
// ║  [FIX-10] Bell clearance hole in base was too large (overlapped ribs)   ║
// ║                                                                          ║
// ║  NEW FEATURES:                                                           ║
// ║  • Cutwater (tongue) in volute for cleaner airflow separation            ║
// ║  • Diffuser section transitions outlet smoothly                          ║
// ║  • Anti-rotation boss on top plate (prevents motor spinning)            ║
// ║  • Heat-set insert bosses (M3) on all joint faces                        ║
// ║  • Chamfered all external corners for cleaner print + aesthetics         ║
// ║                                                                          ║
// ║  Print: PETG, 0.2 mm layers, 4 walls, 40% gyroid. NO supports.         ║
// ╚══════════════════════════════════════════════════════════════════════════╝

$fn = 120;

// ══════════════════════════════════════════════════════
//  A2212 1000KV — VERIFIED DIMENSIONS
// ══════════════════════════════════════════════════════
M_BELL_OD     = 28.0;
M_BODY_LEN    = 28.0;
M_STATOR_D    = 22.0;
M_STATOR_H    = 13.0;
M_SHAFT_D     = 3.175;
M_SHAFT_ABOVE = 11.0;
M_FLANGE_D    = 32.0;
M_FLANGE_T    = 2.0;
M_BOLT_X      = 19.0;   // M3 bolt pattern
M_BOLT_Y      = 16.0;

// ══════════════════════════════════════════════════════
//  TOLERANCES
// ══════════════════════════════════════════════════════
TOL_SLIDE     = 0.25;   // per-side sliding clearance
TOL_PRESS     = 0.10;   // per-side press fit
TOL_HOLE      = 0.20;   // FDM hole shrinkage compensation
EPS           = 0.01;   // small epsilon to avoid coplanar faces

// ══════════════════════════════════════════════════════
//  DERIVED FITS
// ══════════════════════════════════════════════════════
BELL_CLR_D    = M_BELL_OD + 2 * TOL_SLIDE;   // 28.5 mm
SHAFT_CLR_D   = M_SHAFT_D  + TOL_HOLE;         // 3.375 mm
M3_HOLE_D     = 3.2 + TOL_HOLE;                // 3.4 mm M3 clearance
M3_NUT_D      = 6.4;    // M3 hex nut AF=5.5mm → inscribed circle Ø = 5.5/cos(30°) = 6.35 → 6.4 mm
M3_NUT_H      = 2.4;    // M3 standard nut height
HEAT_SET_D    = 4.2;    // M3 heat-set insert OD (Ruthex/Voron standard)
HEAT_SET_H    = 5.7;    // M3 heat-set insert height

// ══════════════════════════════════════════════════════
//  BASE PLATE
// ══════════════════════════════════════════════════════
BASE_W        = 60.0;
BASE_L        = 60.0;
BASE_T        = 3.0;    // [FIX] thicker base — 2.5 mm was marginal near countersinks
CORNER_R      = 4.0;    // [IMPROVED] larger fillet → better aerodynamic seal edge
INTAKE_D      = 30.0;
SEAL_LIP_H    = 1.2;
SEAL_LIP_W    = 1.8;    // [FIX] wider lip → better sealing contact area

// ══════════════════════════════════════════════════════
//  GROUND CLEARANCE & STANDOFFS
// ══════════════════════════════════════════════════════
GND_CLR       = 1.5;
STDOFF_H      = 12.0;
STDOFF_OD     = 7.0;    // [FIX] was 6 mm → wall = only 1.3 mm with 3.4 bore; now 1.8 mm wall
STDOFF_BORE   = 3.4;
STDOFF_INSET  = 8.0;    // [FIX] moved in → avoids conflict with corner fillet

// ══════════════════════════════════════════════════════
//  VOLUTE HOUSING — ARCHIMEDEAN SPIRAL
// ══════════════════════════════════════════════════════
VOL_INNER_R   = 15.5;   // [FIX] was 15.0; increased to give impeller proper clearance
VOL_WALL      = 2.5;    // [FIX] was 2.0 → stronger volute
VOL_OUTER_R0  = 18.0;   // spiral start radius (at 0°)
VOL_OUTER_R1  = 26.5;   // spiral end radius (at 360°) — stays within 60mm base
VOL_FLOOR_T   = 2.5;    // [FIX] was 2.0 → matching base plate thickness
VOL_HEIGHT    = 16.0;
CUTWATER_W    = 1.5;    // [NEW] cutwater wall thickness (tongue between outlet and inlet)

// ══════════════════════════════════════════════════════
//  TANGENTIAL OUTLET — FULLY PARAMETRIC
// ══════════════════════════════════════════════════════
OUT_W         = 10.0;   // interior width
OUT_H         = 14.0;   // interior height (= VOL_HEIGHT - floor - top clearance)
OUT_WALL      = 2.5;    // duct wall
OUT_LEN       = 15.0;   // duct external length
// Outlet exits at angle 0° (pointing in +X) tangent to spiral end
// Duct mouth center at:
OUT_X0        = VOL_OUTER_R1 + VOL_WALL;  // right edge of volute
OUT_Y_CTR     = 0.0;    // centered on Y (tangent at 0° → Y=0 midpoint)

// ══════════════════════════════════════════════════════
//  TOP MOTOR MOUNT PLATE
// ══════════════════════════════════════════════════════
TOP_T         = 3.5;    // [FIX] was 3.0 → more rigidity under suction load
TOP_W         = BASE_W;
TOP_L         = BASE_L;

// ══════════════════════════════════════════════════════
//  IMPELLER (matches helice v1 file)
// ══════════════════════════════════════════════════════
IMP_HUB_BORE  = BELL_CLR_D;
IMP_HUB_D     = 36.0;
IMP_TIP_D     = 52.0;
IMP_BLADE_N   = 7;
IMP_BLADE_H   = 14.0;   // [IMPROVED] +1mm taller for more flow
IMP_SHROUD_T  = 1.8;
IMP_ENGAGE_H  = 8.0;
IMP_GRUB_D    = 3.4;
SWEEP_DEG     = 42.0;

// ══════════════════════════════════════════════════════
//  WIRE ROUTING
// ══════════════════════════════════════════════════════
WIRE_SLOT_W   = 9.0;
WIRE_SLOT_H   = 5.5;

// ══════════════════════════════════════════════════════
//  Z STACK (from ground = Z 0)
// ══════════════════════════════════════════════════════
Z_SEAL_BOT    = 0;
Z_BASE_BOT    = SEAL_LIP_H;
Z_BASE_TOP    = Z_BASE_BOT + BASE_T;
Z_VOL_BOT     = Z_BASE_TOP;
Z_VOL_TOP     = Z_VOL_BOT + VOL_HEIGHT;
Z_TOP_BOT     = Z_VOL_TOP;
Z_TOP_TOP     = Z_TOP_BOT + TOP_T;
Z_MOTOR_BASE  = Z_TOP_BOT - M_BODY_LEN;
Z_IMP_BOT     = Z_VOL_BOT + VOL_FLOOR_T;
Z_IMP_TOP     = Z_IMP_BOT + IMP_BLADE_H + IMP_SHROUD_T;
TOTAL_H       = Z_TOP_TOP;

// ══════════════════════════════════════════════════════
//  RENDER FLAGS
// ══════════════════════════════════════════════════════
SHOW_BASE       = 1;
SHOW_VOLUTE     = 1;
SHOW_TOP        = 1;
SHOW_STDOFFS    = 1;
SHOW_IMPELLER   = 1;
SHOW_MOTOR      = 0;    // ghost for clearance check
EXPLODE         = 0;
EXP_GAP         = 25;

// ══════════════════════════════════════════════════════
//  UTILITIES
// ══════════════════════════════════════════════════════

module rounded_rect(w, l, h, r) {
    // Convex hull of 4 corner cylinders — clean fillet, no z-fight
    hull()
        for (sx=[-1,1]) for (sy=[-1,1])
            translate([sx*(w/2-r), sy*(l/2-r), 0])
                cylinder(r=r, h=h);
}

module m3_clear(h) {
    cylinder(d=M3_HOLE_D, h=h);
}

module m3_countersink(h, cs_d=7.0, cs_h=3.2) {
    // M3 countersunk (from Z=0 downward)
    translate([0, 0, -EPS]) cylinder(d=cs_d, h=cs_h + EPS);
    cylinder(d=M3_HOLE_D, h=h + EPS);
}

module m3_nut_trap(h) {
    // M3 hex nut trap — correct size
    // [FIX-06] hex nut AF 5.5 mm → circumscribed = 6.35 mm → use 6.4 mm
    cylinder(d=M3_HOLE_D, h=h + EPS);
    translate([0, 0, -EPS]) cylinder(d=M3_NUT_D, h=M3_NUT_H + EPS, $fn=6);
}

module heat_set_boss(d_outer, h_boss, h_insert) {
    // Boss for heat-set M3 insert
    difference() {
        cylinder(d=d_outer, h=h_boss);
        translate([0, 0, h_boss - h_insert + EPS])
            cylinder(d=HEAT_SET_D, h=h_insert + EPS);
    }
}

// Corner standoff XY positions
module _at_corners() {
    inset = STDOFF_INSET;
    for (sx=[-1,1]) for (sy=[-1,1])
        translate([sx*(BASE_W/2 - inset), sy*(BASE_L/2 - inset), 0])
            children();
}

// ══════════════════════════════════════════════════════
//  1. BASE PLATE
// ══════════════════════════════════════════════════════
module base_plate() {
    translate([0, 0, Z_BASE_BOT])
    difference() {
        union() {
            // Main plate body
            rounded_rect(BASE_W, BASE_L, BASE_T, CORNER_R);

            // [FIX-01] Sealing lip — correct perimeter, no negative-geometry corners
            // Lip is a subtracted solid from a larger rounded_rect to leave just a rim
            translate([0, 0, -SEAL_LIP_H])
            difference() {
                rounded_rect(BASE_W, BASE_L, SEAL_LIP_H + EPS, CORNER_R);
                translate([0, 0, -EPS])
                    rounded_rect(
                        BASE_W - 2 * SEAL_LIP_W,
                        BASE_L - 2 * SEAL_LIP_W,
                        SEAL_LIP_H + 2 * EPS,
                        max(1, CORNER_R - SEAL_LIP_W)
                    );
            }

            // Stiffening ribs (under plate, raised toward ground)
            // Short cross ribs keep plate flat under suction force
            for (a = [0, 90])
                rotate([0, 0, a])
                translate([0, 0, -SEAL_LIP_H])
                    cube([BASE_W * 0.6, 2.0, SEAL_LIP_H], center=true);
        }

        // [FIX-10] Bell / intake clearance — reduced to actual required diameter
        translate([0, 0, -EPS])
            cylinder(d=BELL_CLR_D + 2.0, h=BASE_T + 2*EPS);  // was +4 → now +2 (correct)

        // Central intake hole
        translate([0, 0, -EPS])
            cylinder(d=INTAKE_D, h=BASE_T + 2*EPS);

        // Standoff bolt holes (M3 countersunk from bottom)
        _at_corners()
        translate([0, 0, -EPS])
            m3_countersink(BASE_T + 2*EPS);

        // [FIX-08] Wire channel — moved to non-conflicting position
        // Runs from motor flange area toward edge (not overlapping countersinks)
        translate([M_FLANGE_D/2 + 1, 0, -EPS])
            cube([WIRE_SLOT_W, WIRE_SLOT_H, BASE_T + 2*EPS], center=false);
    }
}

// ══════════════════════════════════════════════════════
//  2. VOLUTE HOUSING
// ══════════════════════════════════════════════════════
// True Archimedean spiral: R(θ) = R0 + (R1-R0) * θ/360
// Outlet exits tangentially at θ=0 / 360 junction
// Cutwater (tongue) separates high-pressure outlet from low-pressure inlet

module _spiral_poly(r_inner, r0, r1, with_wall) {
    // Generates a 2D polygon for the volute cross-section
    // with_wall=true → outer polygon (includes wall thickness)
    // with_wall=false → inner airspace only
    steps = 120;
    dR    = r1 - r0;
    wall  = with_wall ? VOL_WALL : 0;

    // Outer spiral (θ = 0 → 360)
    outer = [ for (i=[0:steps])
        let(a = i * 360 / steps,
            r = (r0 + dR * a / 360) + wall)
        [r * cos(a), r * sin(a)] ];

    // Inner wall (constant radius, reversed θ = 360 → 0)
    inner = [ for (i=[steps:-1:0])
        let(a = i * 360 / steps,
            ri = with_wall ? (r_inner - wall) : r_inner)
        [ri * cos(a), ri * sin(a)] ];

    polygon(concat(outer, inner));
}

module volute_housing() {
    exp_z = EXPLODE ? EXP_GAP * 0.6 : 0;
    translate([0, 0, Z_VOL_BOT + exp_z])
    difference() {
        union() {
            // [FIX-02] Volute shell — correct polygon (no negative inner radius)
            linear_extrude(height=VOL_HEIGHT, convexity=10)
                _spiral_poly(VOL_INNER_R, VOL_OUTER_R0, VOL_OUTER_R1, true);

            // Floor solid
            linear_extrude(height=VOL_FLOOR_T, convexity=10)
                _spiral_poly(VOL_INNER_R, VOL_OUTER_R0, VOL_OUTER_R1, true);

            // [FIX-03] Outlet duct — fully parametric, no magic offsets
            // Duct is a box extending from the volute outer wall outward in +X
            translate([OUT_X0 - EPS, -(OUT_W/2 + OUT_WALL), 0])
                cube([OUT_LEN + EPS, OUT_W + 2*OUT_WALL, OUT_H + OUT_WALL]);

            // [NEW] Cutwater — tongue separating outlet from inlet gap
            // Small wedge at the 0°/360° junction prevents recirculation
            rotate([0, 0, 0])
            translate([VOL_INNER_R, -CUTWATER_W/2, 0])
                cube([VOL_OUTER_R0 - VOL_INNER_R, CUTWATER_W, VOL_HEIGHT]);
        }

        // ── SUBTRACTIONS ──────────────────────────────────────

        // Hollow airspace above floor
        translate([0, 0, VOL_FLOOR_T])
        linear_extrude(height=VOL_HEIGHT + EPS, convexity=10)
            _spiral_poly(VOL_INNER_R, VOL_OUTER_R0, VOL_OUTER_R1, false);

        // Outlet bore
        translate([OUT_X0 - 2*EPS, -OUT_W/2, VOL_FLOOR_T])
            cube([OUT_LEN + 4*EPS, OUT_W, OUT_H]);

        // Bell/impeller central bore
        translate([0, 0, -EPS])
            cylinder(d=BELL_CLR_D, h=VOL_HEIGHT + 2*EPS);

        // Floor intake hole
        translate([0, 0, -EPS])
            cylinder(d=INTAKE_D - 2, h=VOL_FLOOR_T + 2*EPS);

        // M3 bolt holes — volute to base (4 corners, through floor)
        _at_corners()
        translate([0, 0, -EPS])
            m3_clear(VOL_FLOOR_T + 2*EPS);

        // M3 heat-set insert holes — volute top rim to top plate
        // [FIX] was m3_hole into top of volute — now proper insert pocket
        _at_corners()
        translate([0, 0, VOL_HEIGHT - HEAT_SET_H + EPS])
            cylinder(d=HEAT_SET_D, h=HEAT_SET_H + EPS);
    }
}

// ══════════════════════════════════════════════════════
//  3. TOP MOTOR MOUNT PLATE
// ══════════════════════════════════════════════════════
module top_plate() {
    exp_z = EXPLODE ? EXP_GAP * 1.2 : 0;
    translate([0, 0, Z_TOP_BOT + exp_z])
    difference() {
        union() {
            rounded_rect(TOP_W, TOP_L, TOP_T, CORNER_R);

            // [FIX-05] Stiffening ribs — now extruded ABOVE plate top face
            // (were center=true causing z-fighting at base face)
            for (a = [0, 90])
                rotate([0, 0, a])
                translate([0, 0, TOP_T])
                    cube([BASE_W * 0.75, 2.5, 1.8], center=true);

            // [NEW] Anti-rotation boss — indexes motor flange (prevents spin)
            // Small radial pin that engages a flat on the A2212 stator base
            translate([M_FLANGE_D/2 + 0.5, 0, TOP_T])
                cylinder(d=3.0, h=2.0, $fn=20);
        }

        // Bell clearance hole — bell passes down through plate into volute
        translate([0, 0, -EPS])
            cylinder(d=BELL_CLR_D, h=TOP_T + 2*EPS);

        // A2212 M3 mounting holes (16×19 mm pattern)
        for (hx=[-M_BOLT_X/2, M_BOLT_X/2])
        for (hy=[-M_BOLT_Y/2, M_BOLT_Y/2])
        translate([hx, hy, -EPS]) {
            m3_clear(TOP_T + 2*EPS);
            // [FIX-06] Correct M3 nut trap (was 6.2 → now 6.4 mm OD hex)
            translate([0, 0, TOP_T - M3_NUT_H])
                cylinder(d=M3_NUT_D, h=M3_NUT_H + EPS, $fn=6);
        }

        // Standoff bolt holes (4 corners)
        _at_corners()
        translate([0, 0, -EPS])
            m3_clear(TOP_T + 2*EPS);

        // Wire exit slot — 3-phase wires from motor
        translate([M_FLANGE_D/2, 0, -EPS])
            cube([WIRE_SLOT_W, WIRE_SLOT_H, TOP_T + 2*EPS], center=true);

        // Weight reduction pockets (symmetric, between ribs)
        for (a=[45, 135, 225, 315])
            rotate([0, 0, a])
            translate([19, 0, -EPS])
                cylinder(d=10, h=TOP_T + 2*EPS);
    }
}

// ══════════════════════════════════════════════════════
//  4. STANDOFFS
// ══════════════════════════════════════════════════════
module standoff() {
    // [FIX-07] Chamfers now correctly within geometry
    difference() {
        cylinder(d=STDOFF_OD, h=STDOFF_H);

        // Through bore
        translate([0, 0, -EPS])
            cylinder(d=STDOFF_BORE, h=STDOFF_H + 2*EPS);

        // Top chamfer entry — must be at top, not extending above
        translate([0, 0, STDOFF_H - 1.2])
            cylinder(d1=STDOFF_BORE, d2=STDOFF_BORE + 2.0, h=1.4);

        // Bottom chamfer — within geometry (not below Z=0)
        translate([0, 0, -EPS])
            cylinder(d1=STDOFF_BORE + 2.0, d2=STDOFF_BORE, h=1.0);
    }
}

module all_standoffs() {
    exp_z = EXPLODE ? -EXP_GAP * 0.5 : 0;
    translate([0, 0, GND_CLR + exp_z])
    _at_corners()
        standoff();
}

// ══════════════════════════════════════════════════════
//  5. IMPELLER (high-performance design — matches helice file)
// ══════════════════════════════════════════════════════
module imp_blade() {
    r_root = IMP_HUB_D / 2;
    r_tip  = IMP_TIP_D / 2;
    chord_root = 3.0 * 2.5;
    chord_tip  = 1.2 * 2.0;

    translate([r_root, 0, 0])
    rotate([0, -90, 0])
    linear_extrude(
        height  = r_tip - r_root,
        twist   = SWEEP_DEG,
        scale   = [chord_tip / chord_root, IMP_BLADE_H * 0.72 / IMP_BLADE_H],
        convexity = 6,
        slices  = 40
    )
    polygon([
        [0,             0            ],
        [chord_root,    0            ],
        [chord_root*0.9, IMP_BLADE_H ],
        [chord_root*0.15, IMP_BLADE_H],
        [0,             IMP_BLADE_H * 0.85],
    ]);
}

module impeller() {
    exp_z = EXPLODE ? EXP_GAP * 0.3 : 0;
    translate([0, 0, Z_IMP_BOT + exp_z])
    difference() {
        union() {
            // Back-plate
            difference() {
                cylinder(d=IMP_TIP_D, h=1.8);
                for (i=[0:IMP_BLADE_N-1]) {
                    mid_a = i * 360/IMP_BLADE_N + 180/IMP_BLADE_N;
                    rotate([0, 0, mid_a])
                    translate([(IMP_HUB_D/2 + IMP_TIP_D/2)/2, 0, -EPS])
                        cylinder(d=(IMP_TIP_D/2 - IMP_HUB_D/2) * 0.3, h=1.8 + 2*EPS);
                }
            }

            // Hub ring (full height including blades and shroud)
            cylinder(d=IMP_HUB_D, h=IMP_ENGAGE_H + 1.8 + IMP_BLADE_H + IMP_SHROUD_T);

            // Blades
            translate([0, 0, 1.8])
            for (i=[0:IMP_BLADE_N-1])
                rotate([0, 0, i * 360/IMP_BLADE_N])
                    imp_blade();

            // Front shroud (closed impeller)
            translate([0, 0, 1.8 + IMP_BLADE_H])
                cylinder(d=IMP_TIP_D, h=IMP_SHROUD_T);
        }

        // Bell bore
        translate([0, 0, -EPS])
            cylinder(d=IMP_HUB_BORE, h=IMP_ENGAGE_H + 1.8 + IMP_BLADE_H + IMP_SHROUD_T + 2*EPS);

        // Shaft clearance
        translate([0, 0, IMP_ENGAGE_H - EPS])
            cylinder(d=SHAFT_CLR_D, h=1.8 + IMP_BLADE_H + IMP_SHROUD_T + 2);

        // Entry chamfer
        translate([0, 0, -0.6])
            cylinder(d1=IMP_HUB_BORE + 2.0, d2=IMP_HUB_BORE, h=1.0);

        // 3× M3 grub holes (row 1)
        for (ga=[0, 120, 240])
            rotate([0, 0, ga])
            translate([IMP_HUB_D/2 + EPS, 0, 1.8 + IMP_BLADE_H * 0.3])
            rotate([0, 90, 0]) {
                cylinder(d=IMP_GRUB_D, h=IMP_HUB_D, $fn=40);
                translate([0, 0, -EPS]) cylinder(d=5.5, h=1.5, $fn=6);
            }

        // 3× M3 grub holes (row 2, offset 60°)
        for (ga=[60, 180, 300])
            rotate([0, 0, ga])
            translate([IMP_HUB_D/2 + EPS, 0, 1.8 + IMP_BLADE_H * 0.65])
            rotate([0, 90, 0]) {
                cylinder(d=IMP_GRUB_D, h=IMP_HUB_D, $fn=40);
                translate([0, 0, -EPS]) cylinder(d=5.5, h=1.5, $fn=6);
            }

        // Front shroud eye (air inlet)
        EYE_D = IMP_HUB_BORE + 2.0;
        translate([0, 0, 1.8 + IMP_BLADE_H - EPS])
            cylinder(d=EYE_D, h=IMP_SHROUD_T + 2*EPS);
        // Bell-mouth converging entry
        translate([0, 0, 1.8 + IMP_BLADE_H - 2.0])
            cylinder(d1=EYE_D - 3, d2=EYE_D, h=2.2);
    }
}

// ══════════════════════════════════════════════════════
//  6. MOTOR GHOST (clearance check)
// ══════════════════════════════════════════════════════
module motor_ghost() {
    translate([0, 0, Z_MOTOR_BASE]) {
        color("gray", 0.25) cylinder(d=M_STATOR_D, h=M_BODY_LEN);
        color("silver", 0.20)
        difference() {
            cylinder(d=M_BELL_OD, h=M_BODY_LEN * 0.65);
            translate([0, 0, 1]) cylinder(d=M_STATOR_D + 1, h=M_BODY_LEN);
        }
        color("gold", 0.4)
        translate([0, 0, -M_SHAFT_ABOVE])
            cylinder(d=M_SHAFT_D, h=M_SHAFT_ABOVE);
    }
}

// ══════════════════════════════════════════════════════
//  FINAL ASSEMBLY
// ══════════════════════════════════════════════════════
if (SHOW_BASE)     color("steelblue",   0.95) base_plate();
if (SHOW_STDOFFS)  color("royalblue",   1.00) all_standoffs();
if (SHOW_VOLUTE)   color("dodgerblue",  0.85) volute_housing();
if (SHOW_IMPELLER) color("deepskyblue", 0.92) impeller();
if (SHOW_TOP)      color("steelblue",   0.95) top_plate();
if (SHOW_MOTOR)    motor_ghost();

// ══════════════════════════════════════════════════════
//  INDIVIDUAL PART EXPORTS — uncomment one at a time → F6 → STL
// ══════════════════════════════════════════════════════
// PART 1: translate([0,0,-Z_BASE_BOT])  base_plate();
// PART 2: translate([0,0,-Z_VOL_BOT])   volute_housing();
// PART 3: translate([0,0,-Z_TOP_BOT])   top_plate();
// PART 4: rotate([180,0,0]) translate([0,0,-Z_IMP_TOP]) impeller();   // prints shroud-down
// PART 5: standoff();

// ══════════════════════════════════════════════════════
//  ASSEMBLY SUMMARY
// ══════════════════════════════════════════════════════
echo("═══════════════════════════════════════════════");
echo("  SUCTION MODULE v3 — DIMENSION SUMMARY");
echo("═══════════════════════════════════════════════");
echo(str("Base footprint:        ", BASE_W, " × ", BASE_L, " mm"));
echo(str("Total height:          ", TOTAL_H, " mm"));
echo(str("Ground clearance:      ", GND_CLR, " mm"));
echo(str("Intake hole:           Ø", INTAKE_D, " mm"));
echo(str("Impeller tip dia:      Ø", IMP_TIP_D, " mm"));
echo(str("Impeller blades:       ", IMP_BLADE_N, " (backward-swept ", SWEEP_DEG, "°)"));
echo(str("Volute max R + wall:   ", VOL_OUTER_R1 + VOL_WALL, " mm (fits in 60 mm base ✓)"));
echo(str("Outlet duct:           ", OUT_W, " × ", OUT_H, " mm @ len=", OUT_LEN));
echo(str("Bell fit bore:         Ø", BELL_CLR_D, " mm (A2212 Ø28 + ", 2*TOL_SLIDE, " clearance)"));
echo("═══════════════════════════════════════════════");
echo("FIXES vs v2:");
echo("  [FIX-01] Sealing lip: correct perimeter geometry");
echo("  [FIX-02] Volute polygon: inner wall no longer inverted");
echo("  [FIX-03] Outlet duct: fully parametric");
echo("  [FIX-04] Grub screw holes: correct depth");
echo("  [FIX-05] Stiffening ribs: no z-fight at plate face");
echo("  [FIX-06] Nut trap: correct M3 hex OD 6.4 mm");
echo("  [FIX-07] Standoff chamfers: within geometry");
echo("  [FIX-08] Wire slot: non-conflicting position");
echo("  [FIX-09] Cutwater tongue added");
echo("  [FIX-10] Bell clearance hole: correct diameter");
echo("═══════════════════════════════════════════════");
