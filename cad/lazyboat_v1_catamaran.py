"""
LazyBoat V1 — High-Efficiency Modular PETG Catamaran Airboat (320 mm)
Parametric Build123d CAD model engineered for Anycubic Kobra 4 (250x250 mm bed, PETG).

Zero-Support Modular DFM Architecture:
- 4x Pontoon Halves (160 mm Bow + 160 mm Stern per side):
    * 100% FLAT bulkhead at X=0 on BOTH halves -> prints vertically on X=0 face with ZERO supports!
    * Joined by 2x separate printed PETG alignment spline keys (`hull_key_left`, `hull_key_right`)
      + clamped solidly from above by 8x M3 bolts through the bridge deck.
    * Twin independent sealed watertight air chambers per pontoon (~1,820 g total buoyancy!).
- 1x Sculpted Dual-Arm Bridge Deck + Watertight Electronics Pod:
    * 100% FLAT underside at Z=60 -> prints flat upright on Kobra 4 bed with ZERO supports!
    * 45-deg self-supporting flared top flange with >=2.4 mm wall on both sides of gasket groove.
    * IP67-style unbroken 2.4 mm gasket groove completely INBOARD of 6x outboard M3 fastener ears.
    * Houses 2x 18650 battery holder cradle (low CG), 6x PCB standoffs (ESP32-C3, DRV8833,
      Buck 5V, INA219, MPU6050), front HC-SR04/HC-SR04P bezel, rear cable exits, side switch.
- 1x Translucent Teal PETG Pod Lid:
    * Prints upside-down flat on its top face -> 0% overhangs, ZERO supports!
- 2x Rear Aerodynamic Pylons + Ø72 mm Protective Ducts + DC 130 (FA-130) Double-D Nacelles:
    * Exact flat-sided double-D bore (20.8 x 15.8 mm, 25.2 mm deep) for DC 130 (also accepts DC 180).
    * Pusher duct layout shrouding the 60 mm propeller cleanly inside the Ø72 mm ring.
    * Coplanar flat front face at X=-72 -> prints flat with ZERO overhangs and ZERO supports!
"""

import math
import os
from build123d import *

# =============================================================================
# 1. PARAMETRIC DIMENSIONS (mm)
# =============================================================================

# Catamaran Hull Envelope
HULL_LENGTH = 320.0          # X from -160 (stern) to +160 (bow)
HULL_HALF_L = HULL_LENGTH / 2.0
HULL_WIDTH = 62.0            # Max pontoon beam (slender L/W = 5.16:1)
HULL_HEIGHT = 60.0           # Keel (Z=0) to flat pontoon deck (Z=60)
HULL_SPACING = 176.0         # Center-to-center distance between L/R hulls
HULL_Y = HULL_SPACING / 2.0  # +/- 88.0 mm
HULL_WALL = 2.4              # Watertight PETG wall (6x 0.4 mm perimeters)
FDM_CLEARANCE = 0.25         # Radial clearance for PETG modular slip-fits

# Separate Printed Alignment Key (fits matching sockets at X = 0 in Bow & Stern)
KEY_LEN = 20.0               # 10 mm into Bow (+X), 10 mm into Stern (-X)
KEY_W = 22.0
KEY_H = 20.0
KEY_Z = 30.0

# Hull-to-Bridge M3 Mounting Fasteners (8x per hull = 16x total, or 4x2 pairs)
HULL_BOLT_XS = [-96.0, -78.0, 42.0, 62.0]
M3_CLEARANCE_D = 3.4
M3_INSERT_D = 2.85           # Direct M3 self-tapping pilot bore in PETG (no brass inserts needed)
M3_HOLE_DEPTH = 9.0
BOLT_Y_OFFSETS = [-14.0, 14.0]

# Bridge Deck (100% FLAT bottom at Z = 60.0 mm for zero-support PETG printing!)
BRIDGE_Z_BOT = HULL_HEIGHT           # 60.0 mm
BRIDGE_THICK = 4.6                   # Z = 60.0..64.6 mm
BRIDGE_Z_TOP = BRIDGE_Z_BOT + BRIDGE_THICK
BRIDGE_OUTER_W = HULL_SPACING + HULL_WIDTH  # 238.0 mm (flush with outer hull rails)

# Central Watertight Electronics Pod
POD_X_MIN = -68.0
POD_X_MAX = 66.0
POD_LEN = POD_X_MAX - POD_X_MIN      # 134.0 mm
POD_X_CTR = (POD_X_MIN + POD_X_MAX) / 2.0  # -1.0 mm
POD_W = 92.0                         # Y from -46 to +46 mm
POD_WALL = 2.6                       # Inner cavity: 128.8 x 86.8 mm
POD_FLOOR_THICK = 2.6
POD_HEIGHT = 36.0                    # Z = 60.0..96.0 mm
POD_Z_TOP = BRIDGE_Z_BOT + POD_HEIGHT
POD_FLOOR_Z = BRIDGE_Z_BOT + POD_FLOOR_THICK

# Self-Supporting 45-deg Flared Top Flange (gives >= 2.4 mm wall on BOTH sides of gasket!)
FLANGE_OVERHANG = 6.5                # Flares smoothly over 6.5 mm vertical height (45 deg!)
FLANGE_TOP_THICK = 3.5               # Vertical rim at top of flare
FLANGE_LEN = POD_LEN + 2 * FLANGE_OVERHANG   # 147.0 mm
FLANGE_W = POD_W + 2 * FLANGE_OVERHANG       # 105.0 mm

# IP67-Style Unbroken Gasket Groove (centered cleanly inside flange wall: >= 2.4 mm inner & outer!)
# Inner cavity edge is at POD_W/2 - POD_WALL = 43.4 mm
# Groove inner edge at 46.0 mm -> 2.6 mm solid inner wall!
# Groove outer edge at 48.4 mm -> outer flange at 52.5 mm -> 4.1 mm solid outer wall!
GASKET_CTR_LEN = POD_LEN + 2.4       # Centerline X half-span = 68.2 mm
GASKET_CTR_W = POD_W + 2.4           # Centerline Y half-span = 47.2 mm
GASKET_W = 2.4
GASKET_D = 1.6

# Pod Lid (Translucent Teal PETG — prints upside down with 0% overhangs!)
LID_THICK = 2.8
LID_LIP_W = 1.7              # 0.35 mm side clearance inside 2.4 mm groove
LID_LIP_H = 1.2

# 6x Outboard M3 Lid Fastener Ears (cleanly outboard of gasket loop, with 45-deg self-supporting gussets!)
EAR_X_OFF = POD_LEN / 2.0 + 1.0
EAR_Y_OFF = FLANGE_W / 2.0 + 3.0
LID_BOLT_PTS = [
    (POD_X_CTR - EAR_X_OFF + 12.0, -EAR_Y_OFF),
    (POD_X_CTR - EAR_X_OFF + 12.0,  EAR_Y_OFF),
    (POD_X_CTR,                    -EAR_Y_OFF),
    (POD_X_CTR,                     EAR_Y_OFF),
    (POD_X_CTR + EAR_X_OFF - 12.0, -EAR_Y_OFF),
    (POD_X_CTR + EAR_X_OFF - 12.0,  EAR_Y_OFF),
]

# Internal Component Layout (inside 128.8 x 86.8 x 33.4 mm dry cavity)
BATT_L = 79.0                # 2x 18650 holder (77 x 41 x 21 mm)
BATT_W = 43.0
BATT_X_CTR = -8.0
BATT_Y_CTR = -16.0
BATT_WALL_H = 10.0

# Front Integrated Ultrasonic Sensor Bezel (HC-SR04 / HC-SR04P)
# Starts right at BRIDGE_Z_BOT (60.0) so it sits flat on the build plate with ZERO overhang!
US_TRANS_D = 16.8
US_PITCH = 26.0
US_Z_CTR = 77.5
US_BEZEL_LEN = 11.0

# Rear Cable Pass-Throughs & Side Mini Rocker Switch
CABLE_HOLE_D = 6.0
CABLE_Y_OFFSET = 26.0
CABLE_Z = 78.0
SWITCH_L = 13.4
SWITCH_H = 9.0
SWITCH_X = -26.0
SWITCH_Z = 78.0

# Twin Rear Aerodynamic Pylons + Protective Propeller Ducts (DC 130 FA-130 Pusher)
PYLON_X_FRONT = -72.0        # Coplanar flat print-bed face (base + mast + duct + stators + nacelle!)
PYLON_Y = HULL_Y
DUCT_ID = 72.0               # Fits 55-65 mm CW/CCW propellers cleanly (6 mm radial clearance for 60 mm)
DUCT_WALL = 2.4
DUCT_OD = DUCT_ID + 2 * DUCT_WALL  # 76.8 mm
DUCT_LEN = 39.0              # X = -72.0..-111.0 (shrouds 60 mm pusher prop with 5 mm rear lip!)
HUB_Z = 128.0                # Clears M3x16 base bolt drop-in & gives >= 7.5 mm radial gap to pod lid
MOTOR_W = 20.8               # DC 130/180 curved width (20.0-20.4 mm) + 0.4 mm PETG slip-fit
MOTOR_H = 15.8               # DC 130/180 flat-to-flat height (15.0-15.4 mm) + 0.4 mm PETG slip-fit
MOTOR_BORE_DEPTH = 25.2      # Fits 25.0 mm DC 130 body flush at X=-72 (rear tabs open for wire routing)
NACELLE_WALL = 3.0           # Solid flat top wall -> M3x6 set screw gets 3 mm thread + 3 mm clamp stroke
NACELLE_BULKHEAD = 2.2       # Rear thrust wall behind motor front face (leaves ~6.3-6.8 mm exposed shaft)
NACELLE_LEN = MOTOR_BORE_DEPTH + NACELLE_BULKHEAD  # 27.4 mm (X = -72.0..-99.4)
SHAFT_HOLE_D = 7.0           # Clears DC 130 Ø6.15 mm front bearing boss + Ø2.0 mm shaft
SET_SCREW_X = -84.0          # Centered over DC 130 metal can, with coaxial Ø7.5 mm duct access hole
SET_SCREW_ACCESS_D = 7.5
STATOR_LEN = 12.0            # X = -72.0..-84.0 (16 mm upstream of propeller plane, flush on print bed)
PYLON_BASE_Z = BRIDGE_Z_TOP  # 64.6 mm
PYLON_BASE_X_MIN = -104.0
PYLON_BASE_X_MAX = PYLON_X_FRONT
PYLON_BASE_W = 44.0
PYLON_BASE_THICK = 4.0
PYLON_BOLT_XS = [-96.0, -78.0]


# =============================================================================
# 2. HYDRODYNAMIC PONTOON BUILDER (ZERO-SUPPORT SPLIT + ALIGNMENT KEY)
# =============================================================================

def hull_station_params(x: float):
    """Returns (half_width, keel_z) at longitudinal station X in [-160, +160]."""
    if x >= 35.0:
        t = (x - 35.0) / (HULL_HALF_L - 35.0)
        w_factor = max(0.08, math.cos(t * math.pi * 0.5) ** 0.78)
        half_w = (HULL_WIDTH / 2.0) * w_factor
        keel_z = 12.0 * (t ** 2.2)
    elif x <= -95.0:
        t = (-95.0 - x) / (HULL_HALF_L - 95.0)
        half_w = (HULL_WIDTH / 2.0) * (1.0 - 0.14 * (t ** 1.6))
        keel_z = 3.5 * (t ** 1.8)
    else:
        half_w = HULL_WIDTH / 2.0
        keel_z = 0.0
    return half_w, keel_z


def make_hull_section_sketch(x: float, inset: float = 0.0, top_z: float = HULL_HEIGHT):
    """Smooth symmetric wave-piercing cross-section on Plane.YZ at offset X."""
    half_w, keel_z = hull_station_params(x)
    hw = max(1.8, half_w - inset)
    kz = keel_z + inset
    tz = top_z
    h_avail = max(4.0, tz - kz)
    pts_curve = [
        (-hw, tz),
        (-hw * 0.99, kz + h_avail * 0.50),
        (-hw * 0.84, kz + h_avail * 0.20),
        (-hw * 0.45, kz + h_avail * 0.04),
        (0.0, kz),
        (hw * 0.45, kz + h_avail * 0.04),
        (hw * 0.84, kz + h_avail * 0.20),
        (hw * 0.99, kz + h_avail * 0.50),
        (hw, tz),
    ]
    with BuildSketch(Plane.YZ.offset(x)) as sk:
        with BuildLine():
            Spline(*pts_curve)
            Line((hw, tz), (-hw, tz))
        make_face()
    return sk.sketch


def build_pontoon_and_key(side_sign: float):
    """
    Builds one 320 mm pontoon split cleanly at X=0 into Bow (160 mm) + Stern (160 mm)
    with matching flat X=0 bulkheads + a separate printed PETG alignment spline key.
    Returns (bow_solid, stern_solid, key_solid, outer_buoyancy_cm3).
    """
    # Dense station grid across hull prevents B-spline overshoot in straight midbody
    outer_xs = [
        -160.0, -142.0, -124.0, -108.0, -95.0, -70.0, -35.0, 0.0,
        35.0, 55.0, 75.0, 95.0, 115.0, 136.0, 150.0, 160.0,
    ]
    with BuildPart() as outer_bp:
        for sx in outer_xs:
            add(make_hull_section_sketch(sx, inset=0.0, top_z=HULL_HEIGHT))
        loft()
    outer_solid = outer_bp.part
    outer_buoyancy_cm3 = outer_solid.volume / 1000.0

    # Hollow bow watertight chamber (X = +13.5..+140.0 behind socket)
    # Built as two ruled lofts (main chamber + 45-deg self-supporting ceiling cap)
    # to mathematically eliminate B-spline loft overshoot / wall-thinning.
    bow_cav_xs = [13.5, 35.0, 55.0, 75.0, 95.0, 112.0, 126.0]
    with BuildPart() as bow_cav_main_bp:
        for sx in bow_cav_xs:
            add(make_hull_section_sketch(sx, inset=HULL_WALL + 0.4, top_z=HULL_HEIGHT - 2.6))
        loft(ruled=True)
    with BuildPart() as bow_cav_cap_bp:
        add(make_hull_section_sketch(126.0, inset=HULL_WALL + 0.4, top_z=HULL_HEIGHT - 2.6))
        add(make_hull_section_sketch(140.0, inset=7.5, top_z=HULL_HEIGHT - 15.0))
        loft(ruled=True)
    bow_cavity = bow_cav_main_bp.part + bow_cav_cap_bp.part

    # Hollow stern watertight chamber (X = -157.0..-13.5 behind socket)
    # Built as two ruled lofts (main chamber + 45-deg self-supporting transom cap)
    # so the transom taper NEVER causes cubic-spline overshoot along the main walls!
    stern_cav_xs = [-137.0, -124.0, -108.0, -95.0, -70.0, -40.0, -13.5]
    with BuildPart() as stern_cav_main_bp:
        for sx in stern_cav_xs:
            add(make_hull_section_sketch(sx, inset=HULL_WALL + 0.4, top_z=HULL_HEIGHT - 2.6))
        loft(ruled=True)
    with BuildPart() as stern_cav_cap_bp:
        add(make_hull_section_sketch(-157.0, inset=20.0, top_z=HULL_HEIGHT - 19.0))
        add(make_hull_section_sketch(-137.0, inset=HULL_WALL + 0.4, top_z=HULL_HEIGHT - 2.6))
        loft(ruled=True)
    stern_cavity = stern_cav_main_bp.part + stern_cav_cap_bp.part

    # Split cleanly at X = 0
    bow_box = Pos(100.0, 0.0, 35.0) * Box(200.0, 100.0, 100.0)
    stern_box = Pos(-100.0, 0.0, 35.0) * Box(200.0, 100.0, 100.0)

    bow_solid = (outer_solid & bow_box) - bow_cavity
    stern_solid = (outer_solid & stern_box) - stern_cavity

    # Self-supporting 45-deg ramped internal M3 bolt mounting rails (ZERO floating bosses
    # when bow/stern halves print vertically on their flat X=0 bulkhead!)
    boss_r = 5.4
    boss_depth = 12.0                     # >= 2.5 mm solid PETG below 9.5 mm blind M3 pilot hole
    z_bot = HULL_HEIGHT - boss_depth      # 48.0 mm
    z_wall = HULL_HEIGHT - 2.6            # 57.4 mm (underside of deck skin)
    ramp_len = 10.5                       # 10.5 mm axial ramp for 9.4 mm drop -> 41.8 deg (< 45 deg!)

    bow_xs = sorted(bx for bx in HULL_BOLT_XS if bx > 0)      # [42.0, 62.0]
    stern_xs = sorted(bx for bx in HULL_BOLT_XS if bx < 0)    # [-96.0, -78.0]

    for by in BOLT_Y_OFFSETS:
        # Bow rail: grows vertically from X=0 toward +X -> 45-deg start ramp on the -X (bed-facing) side!
        bx_min = bow_xs[0] - boss_r       # 36.6 mm
        bx_max = bow_xs[-1] + boss_r      # 67.4 mm
        with BuildPart() as bow_rib_bp:
            with BuildSketch(Plane.YZ.offset(bx_min - ramp_len)):
                with Locations((by, (z_wall + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, HULL_HEIGHT - z_wall)
            with BuildSketch(Plane.YZ.offset(bx_min)):
                with Locations((by, (z_bot + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, boss_depth)
            loft()
            with BuildSketch(Plane.YZ.offset(bx_min)):
                with Locations((by, (z_bot + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, boss_depth)
            extrude(amount=bx_max - bx_min)
        bow_solid = bow_solid + (bow_rib_bp.part & outer_solid)

        # Stern rail: grows vertically from X=0 toward -X -> 45-deg start ramp on the +X (bed-facing) side!
        sx_max = stern_xs[-1] + boss_r    # -72.6 mm
        sx_min = stern_xs[0] - boss_r     # -101.4 mm
        with BuildPart() as stern_rib_bp:
            with BuildSketch(Plane.YZ.offset(sx_max + ramp_len)):
                with Locations((by, (z_wall + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, HULL_HEIGHT - z_wall)
            with BuildSketch(Plane.YZ.offset(sx_max)):
                with Locations((by, (z_bot + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, boss_depth)
            loft()
            with BuildSketch(Plane.YZ.offset(sx_min)):
                with Locations((by, (z_bot + HULL_HEIGHT) / 2.0)):
                    Rectangle(2.0 * boss_r, boss_depth)
            extrude(amount=sx_max - sx_min)
        stern_solid = stern_solid + (stern_rib_bp.part & outer_solid)

    # Matching alignment key sockets on BOTH halves at X = 0 (each 10.4 mm deep)
    sock_half_l = KEY_LEN / 2.0 + 0.4
    socket_bow = Pos(sock_half_l / 2.0, 0.0, KEY_Z) * Box(
        sock_half_l, KEY_W + 2 * FDM_CLEARANCE, KEY_H + 2 * FDM_CLEARANCE
    )
    socket_bow = fillet(socket_bow.edges().filter_by(Axis.X), radius=3.0)

    socket_stern = Pos(-sock_half_l / 2.0, 0.0, KEY_Z) * Box(
        sock_half_l, KEY_W + 2 * FDM_CLEARANCE, KEY_H + 2 * FDM_CLEARANCE
    )
    socket_stern = fillet(socket_stern.edges().filter_by(Axis.X), radius=3.0)

    bow_solid = bow_solid - socket_bow
    stern_solid = stern_solid - socket_stern

    # Separate printed alignment spline key (sits flush across X=0 inside both sockets)
    # Slightly raised/seated on bottom socket face (Z_shift = -FDM_CLEARANCE) so zero floating!
    key_solid = Pos(0.0, 0.0, KEY_Z - FDM_CLEARANCE) * Box(KEY_LEN, KEY_W, KEY_H)
    key_solid = fillet(key_solid.edges().filter_by(Axis.X), radius=3.0)

    # Drill M3 direct-thread pilot holes in PETG (Ø2.85 mm)
    for bx in HULL_BOLT_XS:
        for by in BOLT_Y_OFFSETS:
            hole = Pos(bx, by, HULL_HEIGHT - M3_HOLE_DEPTH / 2.0) * Cylinder(
                radius=M3_INSERT_D / 2.0, height=M3_HOLE_DEPTH + 1.0
            )
            if bx > 0:
                bow_solid = bow_solid - hole
            else:
                stern_solid = stern_solid - hole

    shift = Pos(0.0, side_sign * HULL_Y, 0.0)
    return shift * bow_solid, shift * stern_solid, shift * key_solid, outer_buoyancy_cm3


# =============================================================================
# 3. ZERO-SUPPORT BRIDGE DECK + WATERTIGHT ELECTRONICS POD
# =============================================================================

def build_bridge_and_pod():
    """
    Single monolithic PETG print with a 100% FLAT underside at Z = 60.0 mm
    and 45-degree self-supporting top flange & ear gussets (ZERO supports!).
    """
    # 3A. Flat-bottom sculpted dual-beam bridge deck (Z = 60.0..64.6 mm)
    with BuildPart() as bridge_bp:
        with BuildSketch(Plane.XY.offset(BRIDGE_Z_BOT)):
            # Front crossbeam spanning both bow halves
            with Locations((52.0, 0.0)):
                RectangleRounded(44.0, BRIDGE_OUTER_W, radius=7.0)
            # Rear crossbeam spanning both stern halves & pylon pads
            with Locations((-85.0, 0.0)):
                RectangleRounded(42.0, BRIDGE_OUTER_W, radius=7.0)
            # Longitudinal mounting saddles over both pontoons
            for sy in (-1.0, 1.0):
                with Locations((-16.0, sy * HULL_Y)):
                    RectangleRounded(180.0, 52.0, radius=7.0)
            # Central pod base footprint
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(POD_LEN, POD_W, radius=8.0)
        extrude(amount=BRIDGE_THICK)
    bridge = bridge_bp.part

    # 3B. Thin-walled watertight pod + 45-deg self-supporting flared top flange + bolt ears
    flare_z_bot = POD_Z_TOP - FLANGE_TOP_THICK - FLANGE_OVERHANG  # 86.0 mm
    flare_z_top = POD_Z_TOP - FLANGE_TOP_THICK                    # 92.5 mm

    with BuildPart() as pod_bp:
        # Main vertical pod body (Z = 60.0..96.0 mm)
        with BuildSketch(Plane.XY.offset(BRIDGE_Z_BOT)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(POD_LEN, POD_W, radius=8.0)
        extrude(amount=POD_HEIGHT)

        # 45-degree self-supporting lofted flare up to top gasket flange!
        with BuildSketch(Plane.XY.offset(flare_z_bot)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(POD_LEN, POD_W, radius=8.0)
        with BuildSketch(Plane.XY.offset(flare_z_top)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(FLANGE_LEN, FLANGE_W, radius=9.0)
        loft()

        # Top flange rim (Z = 92.5..96.0 mm)
        with BuildSketch(Plane.XY.offset(flare_z_top)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(FLANGE_LEN, FLANGE_W, radius=9.0)
        extrude(amount=FLANGE_TOP_THICK)

        # 6x Outboard M3 fastener ears with full-height 45-deg tapered gussets down to deck!
        for bx, by in LID_BOLT_PTS:
            # Top vertical boss cylinder (Z = 84..96 mm)
            with Locations((bx, by, POD_Z_TOP - 12.0)):
                Cylinder(radius=5.2, height=12.0, align=(Align.CENTER, Align.CENTER, Align.MIN))
            # Self-supporting 45-deg tapered wedge gusset from pod wall up to ear bottom!
            y_wall = (POD_W / 2.0 - 1.5) if by > 0 else (-POD_W / 2.0 + 1.5)
            y_outer = (by + 5.0) if by > 0 else (by - 5.0)
            y_mid_top = (y_wall + y_outer) / 2.0
            span_y = abs(y_outer - y_wall)
            with BuildSketch(Plane.XY.offset(POD_Z_TOP - 12.0 - span_y)):
                with Locations((bx, y_wall)):
                    Rectangle(10.4, 2.0)
            with BuildSketch(Plane.XY.offset(POD_Z_TOP - 12.0)):
                with Locations((bx, y_mid_top)):
                    Rectangle(10.4, span_y)
            loft()
            # Connect top vertical ear solidly back into top flange
            with Locations((bx, y_mid_top, POD_Z_TOP - 12.0)):
                Box(10.4, span_y, 12.0, align=(Align.CENTER, Align.CENTER, Align.MIN))

        # Front integrated ultrasonic sensor nose bezel (starts flush at Z=60.0 -> 0 overhangs!)
        with BuildSketch(Plane.XY.offset(BRIDGE_Z_BOT)):
            with Locations((POD_X_MAX + US_BEZEL_LEN / 2.0 - 2.0, 0.0)):
                RectangleRounded(US_BEZEL_LEN + 4.0, 50.0, radius=5.0)
        extrude(amount=31.0)

    combined = bridge + pod_bp.part

    # 3C. Carve main internal dry cavity (leaves 2.6 mm watertight side walls & floor)
    cav_len = POD_LEN - 2 * POD_WALL
    cav_w = POD_W - 2 * POD_WALL
    with BuildPart() as cav_bp:
        with BuildSketch(Plane.XY.offset(POD_FLOOR_Z)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(cav_len, cav_w, radius=5.5)
        extrude(amount=POD_HEIGHT + 2.0)
    combined = combined - cav_bp.part

    # 3D. Carve HC-SR04 PCB pocket & twin Ø16.8 mm transducer eyes
    us_pcb_pocket = Pos(POD_X_MAX - 1.0, 0.0, US_Z_CTR) * Box(10.0, 46.5, 22.5)
    combined = combined - us_pcb_pocket
    for sy in (-1.0, 1.0):
        eye = (
            Pos(POD_X_MAX + US_BEZEL_LEN / 2.0, sy * (US_PITCH / 2.0), US_Z_CTR)
            * Rot(0, 90, 0)
            * Cylinder(radius=US_TRANS_D / 2.0, height=US_BEZEL_LEN + 16.0)
        )
        combined = combined - eye

    # 3E. Add internal 2x 18650 battery holder cradle + 6x PCB mounting standoffs
    with BuildPart() as internal_bp:
        with BuildSketch(Plane.XY.offset(POD_FLOOR_Z - 0.5)):
            with Locations((BATT_X_CTR, BATT_Y_CTR)):
                Rectangle(BATT_L + 4.4, BATT_W + 4.4)
                Rectangle(BATT_L, BATT_W, mode=Mode.SUBTRACT)
                Rectangle(BATT_L + 8.0, 16.0, mode=Mode.SUBTRACT)
        extrude(amount=BATT_WALL_H + 0.5)

        for sx in (-44.0, -8.0, 28.0):
            for sy in (16.0, 34.0):
                with Locations((sx, sy, POD_FLOOR_Z - 0.5)):
                    Cylinder(radius=3.0, height=5.5, align=(Align.CENTER, Align.CENTER, Align.MIN))
                    Cylinder(radius=1.1, height=6.0, align=(Align.CENTER, Align.CENTER, Align.MIN), mode=Mode.SUBTRACT)
    combined = combined + internal_bp.part

    # 3F. Cut continuous IP67-style gasket groove (>= 2.6 mm solid PETG wall on BOTH sides!)
    with BuildPart() as groove_bp:
        with BuildSketch(Plane.XY.offset(POD_Z_TOP - GASKET_D)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(GASKET_CTR_LEN + GASKET_W, GASKET_CTR_W + GASKET_W, radius=8.5)
                RectangleRounded(GASKET_CTR_LEN - GASKET_W, GASKET_CTR_W - GASKET_W, radius=6.2, mode=Mode.SUBTRACT)
        extrude(amount=GASKET_D + 1.0)
    combined = combined - groove_bp.part

    # 3G. Drill 6x M3 direct-thread pilot holes in the outboard fastener ears (Ø2.85 mm)
    for bx, by in LID_BOLT_PTS:
        hole = Pos(bx, by, POD_Z_TOP - 5.0) * Cylinder(radius=M3_INSERT_D / 2.0, height=11.0)
        combined = combined - hole

    # 3H. Rear motor cable exits (2x Ø6 mm) + side mini rocker switch cutout
    for sy in (-1.0, 1.0):
        cable = (
            Pos(POD_X_MIN + 2.0, sy * CABLE_Y_OFFSET, CABLE_Z)
            * Rot(0, 90, 0)
            * Cylinder(radius=CABLE_HOLE_D / 2.0, height=16.0)
        )
        combined = combined - cable

    switch_cut = Pos(SWITCH_X, POD_W / 2.0, SWITCH_Z) * Box(SWITCH_L, 14.0, SWITCH_H)
    combined = combined - switch_cut

    # 3I. Drill M3 clearance holes through bridge saddles coaxial with pontoon/pylon bosses
    for sy_hull in (-1.0, 1.0):
        for bx in HULL_BOLT_XS:
            for by_off in BOLT_Y_OFFSETS:
                by = sy_hull * HULL_Y + by_off
                hole = Pos(bx, by, BRIDGE_Z_BOT + BRIDGE_THICK / 2.0) * Cylinder(
                    radius=M3_CLEARANCE_D / 2.0, height=BRIDGE_THICK + 4.0
                )
                combined = combined - hole

    return combined


# =============================================================================
# 4. WATERTIGHT TRANSLUCENT TEAL PETG POD LID
# =============================================================================

def build_pod_lid():
    """Bolted translucent PETG lid with unbroken gasket bead (prints flat upside-down!)."""
    with BuildPart() as lid_bp:
        with BuildSketch(Plane.XY.offset(POD_Z_TOP)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(FLANGE_LEN, FLANGE_W, radius=9.0)
        extrude(amount=LID_THICK)

        for bx, by in LID_BOLT_PTS:
            with Locations((bx, by, POD_Z_TOP)):
                Cylinder(radius=5.2, height=LID_THICK, align=(Align.CENTER, Align.CENTER, Align.MIN))
            y_inner = (FLANGE_W / 2.0 - 2.0) if by > 0 else (-FLANGE_W / 2.0 + 2.0)
            y_mid = (by + y_inner) / 2.0
            with Locations((bx, y_mid, POD_Z_TOP)):
                Box(10.4, abs(by - y_inner) + 2.0, LID_THICK, align=(Align.CENTER, Align.CENTER, Align.MIN))

        # Unbroken downward compression bead centered cleanly inside gasket groove
        with BuildSketch(Plane.XY.offset(POD_Z_TOP - LID_LIP_H)):
            with Locations((POD_X_CTR, 0.0)):
                RectangleRounded(GASKET_CTR_LEN + LID_LIP_W, GASKET_CTR_W + LID_LIP_W, radius=8.2)
                RectangleRounded(GASKET_CTR_LEN - LID_LIP_W, GASKET_CTR_W - LID_LIP_W, radius=6.6, mode=Mode.SUBTRACT)
        extrude(amount=LID_LIP_H)

    lid = lid_bp.part

    for bx, by in LID_BOLT_PTS:
        thru = Pos(bx, by, POD_Z_TOP + LID_THICK / 2.0) * Cylinder(
            radius=M3_CLEARANCE_D / 2.0, height=LID_THICK + 4.0
        )
        lid = lid - thru

    return lid


# =============================================================================
# 5. TWIN AERODYNAMIC MOTOR PYLONS + PROTECTIVE PROPELLER DUCTS
# =============================================================================

def _make_double_d_prism(width_y: float, height_z: float, x_start: float, x_end: float, center_z: float):
    """
    True FA-130 / FK-180 double-D cross-section: circle of diameter `width_y`
    clipped top and bottom to `height_z`, extruded along X from `x_start` to `x_end`.
    """
    x_min = min(x_start, x_end)
    length = abs(x_end - x_start)
    with BuildPart() as bp:
        with BuildSketch(Plane.YZ.offset(x_min)):
            with Locations((0.0, center_z)):
                Circle(radius=width_y / 2.0)
                Rectangle(width_y + 4.0, height_z, mode=Mode.INTERSECT)
        extrude(amount=length)
    return bp.part


def build_motor_pylon(side_sign: float):
    """
    Rear aerodynamic pylon + Ø72 mm protective pusher duct + exact DC 130 (FA-130)
    flat-sided double-D nacelle.

    All primary features share a 100% coplanar flat front face at X = PYLON_X_FRONT (-72 mm),
    so the part prints upright on that face with ZERO supports:
    - Motor slides in from the open front (X = -72 mm) toward the rear bulkhead (X = -97.2 mm).
    - Wires exit right at X = -72 mm facing the electronics pod cable holes (X = -68 mm).
    - Ø2.0 mm shaft exits rearward (X = -99.4..-106.0 mm) so the 60 mm prop spins completely
      shrouded inside the Ø72 mm duct (X = -72.0..-111.0 mm) with 5 mm rear protective lip.
    - Top M3x6 set screw threads into the 3.0 mm flat nacelle top via a coaxial Ø7.5 mm
      screwdriver access port in the top of the duct.
    """
    duct_x_ctr = PYLON_X_FRONT - DUCT_LEN / 2.0
    base_len = PYLON_BASE_X_MAX - PYLON_BASE_X_MIN
    base_x_ctr = (PYLON_BASE_X_MIN + PYLON_BASE_X_MAX) / 2.0
    nacelle_outer_w = MOTOR_W + 2.0 * NACELLE_WALL
    nacelle_outer_h = MOTOR_H + 2.0 * NACELLE_WALL

    with BuildPart() as base_bp:
        with BuildSketch(Plane.XY.offset(PYLON_BASE_Z)):
            with Locations((base_x_ctr, 0.0)):
                RectangleRounded(base_len, PYLON_BASE_W, radius=5.0)
        extrude(amount=PYLON_BASE_THICK)
    pylon = base_bp.part

    # Mast flush with PYLON_X_FRONT (-72.0 mm) for zero-support bed contact
    with BuildPart() as mast_bp:
        with BuildSketch(Plane.XY.offset(PYLON_BASE_Z + PYLON_BASE_THICK - 1.0)):
            with Locations((PYLON_X_FRONT - 11.0, 0.0)):
                RectangleRounded(22.0, 12.0, radius=4.0)
        with BuildSketch(Plane.XY.offset(HUB_Z - DUCT_OD / 2.0 + 3.0)):
            with Locations((PYLON_X_FRONT - 10.0, 0.0)):
                RectangleRounded(20.0, 9.0, radius=3.0)
        loft()
    pylon = pylon + mast_bp.part

    # Protective Ø72 mm pusher duct (X = -72.0..-111.0 mm)
    duct_outer = (
        Pos(duct_x_ctr, 0.0, HUB_Z)
        * Rot(0, 90, 0)
        * Cylinder(radius=DUCT_OD / 2.0, height=DUCT_LEN)
    )
    duct_inner = (
        Pos(duct_x_ctr, 0.0, HUB_Z)
        * Rot(0, 90, 0)
        * Cylinder(radius=DUCT_ID / 2.0, height=DUCT_LEN + 4.0)
    )
    pylon = pylon + (duct_outer - duct_inner)

    # 3 aerodynamic stator arms flush at X = PYLON_X_FRONT (16 mm upstream of propeller!)
    stator_x_ctr = PYLON_X_FRONT - STATOR_LEN / 2.0
    stator_inner_r = (nacelle_outer_h / 2.0) - 2.0
    stator_outer_r = (DUCT_ID / 2.0) + 1.5
    stator_len = stator_outer_r - stator_inner_r
    stator_r_mid = (stator_inner_r + stator_outer_r) / 2.0
    for deg, thick in ((270.0, 3.2), (30.0, 2.8), (150.0, 2.8)):
        rad = math.radians(deg)
        sy = stator_r_mid * math.cos(rad)
        sz = HUB_Z + stator_r_mid * math.sin(rad)
        arm = (
            Pos(stator_x_ctr, sy, sz)
            * Rot(deg, 0, 0)
            * Box(STATOR_LEN, stator_len, thick)
        )
        pylon = pylon + arm

    # Double-D outer nacelle shell (X = -72.0..-99.4 mm, flat top & bottom walls = 3.0 mm)
    nacelle_outer = _make_double_d_prism(
        nacelle_outer_w, nacelle_outer_h, PYLON_X_FRONT, PYLON_X_FRONT - NACELLE_LEN, HUB_Z
    )
    pylon = pylon + nacelle_outer

    # Exact FA-130 double-D motor bore (open at X = -72.0 mm, stops at X = -97.2 mm)
    bore_end_x = PYLON_X_FRONT - MOTOR_BORE_DEPTH
    motor_bore = _make_double_d_prism(
        MOTOR_W, MOTOR_H, PYLON_X_FRONT + 1.0, bore_end_x, HUB_Z
    )
    # 0.4 mm stepped FDM bridge slot inside bulkhead so Ø7.0 mm shaft bore prints support-free!
    bridge_step = Pos(bore_end_x - 0.2, 0.0, HUB_Z) * Box(0.45, MOTOR_W - 2.0, SHAFT_HOLE_D)
    shaft_hole = (
        Pos(PYLON_X_FRONT - NACELLE_LEN, 0.0, HUB_Z)
        * Rot(0, 90, 0)
        * Cylinder(radius=SHAFT_HOLE_D / 2.0, height=NACELLE_BULKHEAD * 2.0 + 4.0)
    )
    # Top M3x6 direct-thread set screw hole in nacelle + coaxial screwdriver access in duct
    set_screw = Pos(SET_SCREW_X, 0.0, HUB_Z + MOTOR_H / 2.0 + NACELLE_WALL / 2.0) * Cylinder(
        radius=M3_INSERT_D / 2.0, height=NACELLE_WALL + 4.0
    )
    duct_driver_port = Pos(SET_SCREW_X, 0.0, HUB_Z + DUCT_ID / 2.0 + DUCT_WALL / 2.0) * Cylinder(
        radius=SET_SCREW_ACCESS_D / 2.0, height=DUCT_WALL + 6.0
    )
    pylon = pylon - motor_bore - bridge_step - shaft_hole - set_screw - duct_driver_port

    for bx in PYLON_BOLT_XS:
        for by_off in BOLT_Y_OFFSETS:
            hole = Pos(bx, by_off, PYLON_BASE_Z + PYLON_BASE_THICK / 2.0) * Cylinder(
                radius=M3_CLEARANCE_D / 2.0, height=PYLON_BASE_THICK + 4.0
            )
            pylon = pylon - hole

    return Pos(0.0, side_sign * PYLON_Y, 0.0) * pylon


# =============================================================================
# 6. ASSEMBLE ALL 10 MODULAR PETG PARTS + EXPORT PRINT-ORIENTED STLS
# =============================================================================

hull_left_bow, hull_left_stern, key_left, buoy_left_cm3 = build_pontoon_and_key(-1.0)
hull_right_bow, hull_right_stern, key_right, buoy_right_cm3 = build_pontoon_and_key(+1.0)
bridge_pod = build_bridge_and_pod()
pod_lid = build_pod_lid()
pylon_left = build_motor_pylon(-1.0)
pylon_right = build_motor_pylon(+1.0)

hull_left_bow.label = "hull_left_bow"
hull_left_bow.color = Color(0.93, 0.94, 0.96)

hull_left_stern.label = "hull_left_stern"
hull_left_stern.color = Color(0.89, 0.91, 0.94)

key_left.label = "hull_key_left"
key_left.color = Color(0.25, 0.72, 0.76)

hull_right_bow.label = "hull_right_bow"
hull_right_bow.color = Color(0.93, 0.94, 0.96)

hull_right_stern.label = "hull_right_stern"
hull_right_stern.color = Color(0.89, 0.91, 0.94)

key_right.label = "hull_key_right"
key_right.color = Color(0.25, 0.72, 0.76)

bridge_pod.label = "bridge_electronics_pod"
bridge_pod.color = Color(0.85, 0.88, 0.92)

pod_lid.label = "pod_lid_translucent_teal"
pod_lid.color = Color(0.08, 0.62, 0.68, 0.72)

pylon_left.label = "pylon_duct_left"
pylon_left.color = Color(0.22, 0.25, 0.29)

pylon_right.label = "pylon_duct_right"
pylon_right.color = Color(0.22, 0.25, 0.29)

parts_list = [
    hull_left_bow,
    hull_left_stern,
    key_left,
    hull_right_bow,
    hull_right_stern,
    key_right,
    bridge_pod,
    pod_lid,
    pylon_left,
    pylon_right,
]

for p in parts_list:
    assert len(p.solids()) == 1, f"{p.label} expected 1 solid, got {len(p.solids())}"

# Export ready-to-slice STLs pre-oriented flat on Z=0 for Anycubic Kobra 4 (zero rotation needed!)
def place_flat_on_bed(shape, rot_xyz=(0, 0, 0)):
    s = Rot(*rot_xyz) * shape
    bb = s.bounding_box()
    return Pos(-bb.center().X, -bb.center().Y, -bb.min.Z) * s

print_orientations = {
    "hull_left_bow":            (0, -90, 0),   # Flat X=0 bulkhead on bed, nose pointing +Z (0 supports!)
    "hull_left_stern":          (0,  90, 0),   # Flat X=0 bulkhead on bed, transom pointing +Z (0 supports!)
    "hull_key_left":            (0,   0, 0),   # Flat on bed (0 supports!)
    "hull_right_bow":           (0, -90, 0),   # Flat X=0 bulkhead on bed, nose pointing +Z (0 supports!)
    "hull_right_stern":         (0,  90, 0),   # Flat X=0 bulkhead on bed, transom pointing +Z (0 supports!)
    "hull_key_right":           (0,   0, 0),   # Flat on bed (0 supports!)
    "bridge_electronics_pod":   (0,   0, 0),   # Flat Z=60 underside on bed (0 supports!)
    "pod_lid_translucent_teal": (180, 0, 0),   # Flipped upside-down flat on top face (0 supports!)
    "pylon_duct_left":          (0,  90, 0),   # Flat coplanar front face X=-72 on bed (0 supports!)
    "pylon_duct_right":         (0,  90, 0),   # Flat coplanar front face X=-72 on bed (0 supports!)
}

stl_dir = "/home/pedrogobis/IA-Projects/LazyBoat/cad/stl"
os.makedirs(stl_dir, exist_ok=True)
for p in parts_list:
    bed_part = place_flat_on_bed(p, print_orientations[p.label])
    export_stl(bed_part, os.path.join(stl_dir, f"{p.label}.stl"), tolerance=0.02, angular_tolerance=0.05)

# Real OpenCASCADE Hydrostatic & Mass Audit
total_petg_vol_cm3 = sum(p.volume for p in parts_list) / 1000.0
petg_mass_solid_g = total_petg_vol_cm3 * 1.27
est_elec_mass_g = 260.0
total_auw_solid_g = petg_mass_solid_g + est_elec_mass_g
est_petg_typical_g = petg_mass_solid_g * 0.72   # 3-4 watertight walls + 15-20% gyroid infill
total_auw_typical_g = est_petg_typical_g + est_elec_mass_g
total_buoyancy_g = (buoy_left_cm3 + buoy_right_cm3) * 1.0

print("=== LazyBoat V1 Catamaran (Rev B) — Real B-Rep Metrology & Hydrostatics ===")
for p in parts_list:
    bb = place_flat_on_bed(p, print_orientations[p.label]).bounding_box()
    print(
        f"  - {p.label:26s}: {p.volume/1000.0:6.1f} cm^3 ({p.volume/1000.0*1.27:5.1f} g solid) | "
        f"print bbox {bb.size.X:5.1f} x {bb.size.Y:5.1f} x {bb.size.Z:5.1f} mm"
    )
print(f"Total PETG volume (100% solid) : {total_petg_vol_cm3:.1f} cm^3 ({petg_mass_solid_g:.0f} g solid / ~{est_petg_typical_g:.0f} g typical PETG)")
print(f"Estimated AUW (+260g elec)     : ~{total_auw_typical_g:.0f} g typical (max {total_auw_solid_g:.0f} g @ 100% solid)")
print(f"Total Pontoon Buoyancy         : {total_buoyancy_g:.0f} g ({buoy_left_cm3:.0f} + {buoy_right_cm3:.0f} cm^3)")
print(f"Submerged Draft Ratio (typical): {100.0*total_auw_typical_g/total_buoyancy_g:.1f}% (Reserve buoyancy: {100.0*(1 - total_auw_typical_g/total_buoyancy_g):.1f}%)")

result = Compound(label="LazyBoat_V1_Catamaran", children=parts_list)
