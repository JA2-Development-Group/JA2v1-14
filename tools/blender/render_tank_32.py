"""Render a tank's hull and turret in the game's 32 directions with Blender
(docs/blender-render-settings.md).

Run with Blender in the background, the hull's .blend as the file:

  blender -b Tank_Hull.blend -P tools/blender/render_tank_32.py -- \
      --turret Tank_Turret.blend --out OUT_DIR [--model parts|entire] [--muzzle-reach 4.7]
      [--only hull|turret] [--frames 0,8,16] [--shadow [--shadow-vector -9,1]] [--fire] [--gear 8]
      [--lights] [--mg-fire] [--shtora]

The .blend files are only read; nothing is saved. Writes OUT_DIR/hull_00.png ...
hull_31.png (the hull alone) and OUT_DIR/turret_00.png ... turret_31.png (the
turret alone, its axis on the world's origin at the height where it sits on the
hull), all RESOLUTION x RESOLUTION at 4 times the game's size, the world's
origin (the vehicle's middle on the ground) in the image's middle, and
OUT_DIR/render.json: the scale, and the turret's offset per hull frame in game
pixels (the turret ring's place on the hull, for <turret>.offsets.json).

With --shadow (docs/vehicle-code-shadow-plan.md, S1 D) it renders the shadows
instead: OUT_DIR/hull_shd_00.png ... and turret_shd_00.png ..., each part's
shadow alone on a shadow-catcher ground (Cycles), the part itself invisible,
the same size and anchor as the colour frames; the alpha is the shadow. The
turret's shadow is rendered with the turret over the origin, as its colour
frames: the game draws it at the turret's offset (a flat ground and a sun's
parallel light move a shadow as the ground point under the turret moves).
The sun: --shadow-vector SX,SY, the screen pixels (at the game's size) that
the shadow of a point moves on the ground per metre of the point's height;
the default -9,1 was measured on the mercs' shadows (S_R_STD.STI: a 1.6 m
merc's head's shadow about 15 px left, 2 px down).

With --gear N (docs/m1a2-abrams-pipeline-plan.md, stage G3) the hull's file
holds a running gear of its own (stage B3: the Hull's children wheel_*,
sprocket_*, idler_*, track_*, and the empty running_gear whose property
'phase', 0 ... 1 = one track link, drives them): it renders the hull without
its running gear (hull_KK.png) and the running gear alone at N phases a
direction, the hull as holdout (trk_KK_PP.png, for pack_gear.py); the
running gear stands on the ground as it does in the full hull.
With --gear N --steer -30,-20,-10,0,10,20,30 (docs/m923a2-pipeline-plan.md,
stage B3) the wheels on kingpins (children of kingpin_*, turned by the
property 'steer' of running_gear, degrees, + = right) are left out of
trk_KK_PP.png and rendered alone at every angle: str_KK_AA_PP.png, the hull
and the other wheels as holdouts. --steer-only skips the hull and trk.

With --lights (stage G4.2) it renders the lamps' glow alone (lgt_KK.png): the
lens objects *_lens of the hull's file (emissive materials lamp_lens and
tail_lens, off in the normal render) switched on with a soft halo in their
plane, the hull and its running gear as holdouts, so a lamp facing away is
hidden.

With --mg-fire it renders the roof machine gun's flash alone (mgf_KK_FF.png,
MG_FLASH frames a turret direction): a long ragged flame pointed at both ends
ahead of the model's mg_tip, the turret as holdout; pack_fire.py --mg packs it
as <turret>_mgf.png.

With --shtora the T-90's Shtora jammers' faint red glow alone (stg_KK.png, one
frame a turret direction): lens and halo discs at the model's shtora_place,
the turret as holdout; pack_gear.py --lights --layer stg packs it as
<turret>_stg.png, drawn by the game over the turret while game.json
tank_shtora_glow is true.

A helicopter (docs/ah-64d-apache-pipeline-plan.md, stages B2, B3) is one file whose
Hull has the parts with layers of their own as children: main_rotor (level, its
origin on the hub, turning about Z) and mast_top (what stands still above it),
tail_rotor (its origin on its hub, turning about Y), gun (level, its origin on
the trunnion; gun_ball, if there is one, turns with it and does not nod) and missile_1
... missile_N in the order they are fired. Of missiles in launch tubes these are only the
tubes' front covers; then flying_missile is the missile itself (front -X, its origin its
middle, seen in flight only) with the properties tube_middle and tube_rear, how far the
missile's middle and the tube's open rear lie behind the cover. The hull,
its shadow (with the missiles) and its wheels are rendered as any vehicle's, and:
- --rotor N: the main rotor with the mast's top at N phases of one blade pitch
  (mro_PP.png), the hub on the anchor; level, so one set serves all directions.
  Phase p: a blade points p / N of a pitch anticlockwise of the world's +X;
- --tail-rotor N: 32 directions x N phases of its repeat (tro_KK_PP.png), the
  hull as holdout;
- --missiles: 32 directions x how many are left (msl_KK_SS.png: SS + 1 left), the
  hull and the wheels as holdouts;
- --belly-gun 0,11,22: the gun alone (--gun-object: another object of the file)
  at these angles below the horizon (gun_KK_EE.png), the ground under its
  trunnion on the anchor as a turret; with --shadow its shadow, gun_shd_KK_EE.png;
- --belly-fire 0,11,22: that gun's muzzle flash alone at these angles, the gun as
  holdout (fla_KK_EE_FF.png); --flash: its shape (BELLY_JETS or a cannon's), else
  the model's belly_flash;
- --missile-fly 0,11,22: a missile in flight, its motor burning, at these angles
  below the horizon (fly_KK_EE_FF.png), its middle on the anchor;
- --missile-fire: the flash of a missile's launch (mfl_KK_S_FF.png; S 0: from the
  left wing, 1: from the right one), the hull and the wheels as holdouts, the middle
  of that wing's missiles on the anchor; --flash: its shape (flame or a cannon's),
  else the model's missile_flash.

Frame k: rotation Z = 45 - k * 11.25 degrees of a vehicle whose front points
along Blender's +Y (the game's north): frame 0 straight up on the screen,
frame 4 the game's north, frame 8 straight right.

The model's own values (MODELS below) were measured in the .blend files:
- parts: Tank_Hull.blend and Tank_Turret.blend (2026-12-10), two models made
  apart: both normalised to about 1.9 units long, the hull's front -X, the
  turret's barrel along -X, the turret scaled onto the hull's ring;
- entire: tank_hull_from_entire.blend and tank_turret_from_entire.blend, one
  model (entire_tank.blend) cut in two in the same coordinates (2026-12-10):
  the ring's middle is the empty circle in the hull's deck (r 0.23), the
  turret stays at its own height and size;
- realistic: tank_realistic_hull.blend and tank_realistic_turret.blend, one
  model (tank_realistic.blend) cut in two the same way (2026-12-11).
"""

import argparse
import cmath
import json
import math
import os
import sys

import bmesh
import bpy
import mathutils
from bpy_extras.object_utils import world_to_camera_view

# --- the game's projection (docs/blender-render-settings.md) ---------------
PX_PER_M_GAME = 40 / math.sqrt(2)      # 28.28 px per metre across the screen
SUPERSAMPLE = 4                        # rendered 4 times larger
PX_PER_M = PX_PER_M_GAME * SUPERSAMPLE  # 113.14
RESOLUTION = 1280                      # the turret's barrel reaches about 570 px
CAMERA_ROT = (60, 0, 45)               # degrees: 30 above the ground, 45 turned
CAMERA_DIST = 30.0

# --- the models (units of the .blend files) --------------------------------
MODELS = {
    'parts': {
        # the hull's front: -X; its turret ring's middle and the ring's top
        'hull_front_deg': 90,          # rotation that turns -X to +Y is -90; front angle of -X is 90
        'hull_middle': (0.0, 0.0),     # the vehicle's middle (the mesh's origin)
        'hull_ring': (0.087, 0.001),   # ring middle (fitted to the ring's inner edge, r 0.266)
        'hull_ring_top': 0.256,        # top of the ring's rim (z)
        # the turret: barrel along -X; axis = middle of its bottom ring (r 0.328)
        'turret_front_deg': 90,
        'turret_axis': (0.4775, 0.0012),
        'turret_barrel_tip_x': -0.951,
        # the turret's ring outer radius on the hull's rim, about 0.30 hull units:
        # turret units -> hull units
        'turret_to_hull': 0.30 / 0.328,
    },
    'entire': {
        'hull_front_deg': 90,
        'hull_middle': (0.1725, 0.0),  # the hull's bounding box: x -0.606..0.951
        'hull_ring': (0.1612, -0.0020),  # the empty circle in the deck, r 0.230
        'hull_ring_top': None,         # the turret sits at its own height (its lowest z)
        'turret_front_deg': 90,
        'turret_axis': (0.1612, -0.0020),  # the same coordinates as the hull
        'turret_barrel_tip_x': -0.952,
        'turret_to_hull': 1.0,
        # the roof machine gun's muzzle (its front-most vertex, left of the roof)
        'mg_tip': (-0.0749, -0.1513, 0.3087),
    },
    'm1a2': {
        # the M1A2 Abrams (docs/m1a2-abrams-pipeline-plan.md, stage B2, 2026-12-12):
        # m1a2_hull.blend (Hull + lamp lenses + empties) and m1a2_turret.blend
        # (Turret with its child Gun + empties), cut by
        # K:/JA2v1-14_Data/VEHICLES/m1a2_abrams/b2_split.py; the gun's
        # overhang lengthened to 1.84 m
        'hull_front_deg': 90,
        'hull_middle': (0.1515, 0.0),  # the hull's bounding box: x -0.647..0.950
        'hull_ring': (0.08, 0.0),      # the empty circle in the deck, r 0.215
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.08, 0.0),
        'turret_barrel_tip_x': -1.0175,
        'gun_axis': (0.0, 0.021),      # y, z of the bore (the muzzle flash, --fire)
        'gun_recoil': 0.060,           # 0.3 m at 4.97 m a unit (the M256's stroke)
        # its own white fireball from the user's photo (docs/tank-muzzle-flashes-plan.md,
        # stage 4): 12 frames, 0.7 of the photo's size, chosen on game-size
        # previews of 0.4 / 0.55 / 0.7 / 1.0
        'flash': 'abrams',
        'flash_scale': 0.7,
        # the head lamps' lenses (X, |Y|, Z; --lights): in the dark recesses of the
        # fenders' front faces (stage G4.2, checked in the game: the B2 estimate
        # -0.639, 0.33, -0.075 sat on the fenders' outer top corners)
        'lamp_place': (-0.626, 0.28, -0.13),
        'turret_to_hull': 1.0,
        # the commander's M2 on the cupola (its front-most vertex)
        'mg_tip': (-0.1786, 0.1021, 0.2020),
        # metres from the middle to the muzzle: the T-55's game scale (4.00 m a
        # unit at 4.7) x the real hull ratio 7.93 / 6.45 -> 4.49 m a unit (P4)
        'muzzle_reach': 5.25,
    },
    't90': {
        # the T-90 (docs/t90-pipeline-plan.md, stage B2, 2026-12-14):
        # t90_hull.blend (Hull + lamp lenses + empties) and t90_turret.blend
        # (Turret with its child Gun + empties), cut by
        # K:/JA2v1-14_Data/VEHICLES/t90/b2_split.py from the 600 k model;
        # the gun's overhang lengthened to the real 2.67 m (T3 A)
        'hull_front_deg': 90,
        'hull_middle': (0.1505, 0.0),  # the bounding box with the fuel drums: x -0.650..0.951
        'hull_ring': (0.07, 0.0),      # the deck's hole x -0.15..0.30
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.07, 0.0),
        'turret_barrel_tip_x': -1.2434,
        'gun_axis': (0.0, 0.0035),     # y, z of the bore (the muzzle flash, --fire)
        'gun_recoil': 0.067,           # 0.3 m at 4.50 real metres a unit
        # its own big fireball from the user's photo (docs/tank-muzzle-flashes-plan.md,
        # stage 3; was 'billow', now the T-55's improved 'billow2'), 0.55 of the
        # photo's size, chosen on game-size previews of 0.4 / 0.55 / 0.7 / 1.0
        'flash': 'fireball',
        'flash_scale': 0.55,
        # the round head lamps on the upper glacis (X, |Y|, Z; --lights)
        'lamp_place': (-0.488, 0.17, -0.115),
        # the Shtora's two round lenses in the boxes beside the gun, the boxes'
        # front faces at x -0.233 (X, |Y|, Z in the turret's file; --shtora)
        'shtora_place': (-0.234, 0.19, 0.01),
        'turret_to_hull': 1.0,
        # the commander's 12.7 mm on the turret roof (its front-most vertex)
        'mg_tip': (-0.1523, 0.1113, 0.1900),
        # metres from the middle to the muzzle at 4.06 game metres a unit
        # (stage B1: the T-55's 4.00 x the real hull ratio): 1.394 x 4.06
        'muzzle_reach': 5.66,
    },
    'hummer': {
        # the Hummer (docs/hummer-3d-pipeline-plan.md, stage H-B2, 2026-12-14), in the game
        # the M1025: pack its pictures as m1025* (docs/m1025-separate-vehicle-plan.md):
        # hummer_hull.blend (Hull + lamp lenses + empties) and hummer_turret.blend
        # (Turret: the ring, the shields raised by D3, the M2), cut by
        # K:/JA2v1-14_Data/VEHICLES/hummer/b2_split.py from the 600 k model
        'hull_front_deg': 90,
        'hull_middle': (-0.006, 0.0),  # the bounding box: x -0.952..0.940
        'hull_ring': (0.01, 0.0),      # the ring x -0.183..0.209
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.01, 0.0),
        'turret_barrel_tip_x': -0.531, # the M2's muzzle
        # the round head lamps in the grille (X, |Y|, Z; --lights)
        'lamp_place': (-0.875, 0.18, -0.089),
        'turret_to_hull': 1.0,
        'mg_tip': (-0.531, 0.0, 0.409),
        # metres from the middle to the M2's muzzle at the tanks' game scale:
        # 2.57 real metres a unit x 0.9025 (the T-90's 4.06 / 4.50) = 2.319 m a
        # unit, x 0.525 units
        'muzzle_reach': 1.2175,
    },
    'tigr': {
        # the AMN 233114 Tigr-M (docs/tigr-m-pipeline-plan.md, stage B2, 2026-12-23):
        # tigr_hull.blend (Hull + lamp lenses + empties) and tigr_turret.blend (Turret:
        # the round plate with the weapon station), cut by
        # E:/ToBeMerged/Animations/VEHICLES/hummers/tigr/b2_split.py from the 600 k model
        'hull_front_deg': 90,
        'hull_middle': (-0.0077, 0.0),  # the bounding box: x -0.9528..0.9375
        'hull_ring': (0.227, -0.0008),  # the plate, r 0.2075
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.227, -0.0008),
        'turret_barrel_tip_x': -0.4401, # the Kord's muzzle
        # the round head lamps beside the grille (X, |Y|, Z; --lights)
        'lamp_place': (-0.824, 0.26, -0.13),
        'turret_to_hull': 1.0,
        'mg_tip': (-0.4401, -0.0008, 0.4798),
        # metres from the middle to the muzzle: 2.95 real metres a unit x 0.9025
        # = 2.662 m a unit, x 0.4324 units
        'muzzle_reach': 1.1512,
    },
    'm923': {
        # the M923A2 cargo truck (docs/m923a2-pipeline-plan.md, stage B2, 2026-12-23):
        # m923_hull.blend (Hull + six wheels, the front two on kingpins + lamp lenses +
        # empties), made by trucks/m923/b1_*.py and b2_hull.py; no turret
        'hull_front_deg': 90,
        'hull_middle': (-0.0006, 0.0),  # the bounding box: x -0.9517..0.9504
        'lamp_place': (-0.8945, 0.172, 0.0),
        'tail_place': (0.9366, 0.217, 0.013),
        # 4.10 real metres a unit x 0.9025
        'metres_per_unit': 3.70,
    },
    'ural': {
        # the Ural-4320 truck (docs/ural-4320-pipeline-plan.md, stage B1, 2026-12-24):
        # ural_wheels.blend (Hull + six wheels), then with lamp lenses and empties,
        # made by trucks/ural/b1_*.py and b2_hull.py; no turret, no steering
        'hull_front_deg': 90,
        'hull_middle': (0.0008, 0.0),  # the bounding box: x -0.9501..0.9517
        'lamp_place': (-0.878, 0.183, -0.037),
        'tail_place': (0.9075, 0.252, -0.088),
        # 3.873 real metres a unit x 0.9025
        'metres_per_unit': 3.495,
    },
    'ah64': {
        # the AH-64D Apache Longbow (docs/ah-64d-apache-pipeline-plan.md, stage B1,
        # 2026-12-24): ah64_hull.blend (Hull + three wheels + the helicopter's parts +
        # lamp lenses + empties), made by helicopters/ah64/b1_*.py and b2_hull.py
        'hull_front_deg': 90,
        'hull_middle': (0.0822, 0.0),  # the hull's bounding box: x -0.7501..0.9144
        # 9.10 real metres a unit x 0.9025
        'metres_per_unit': 8.213,
        'rotor_blades': 4,
        'tail_rotor_repeat': 180,      # degrees: two pairs of blades crossed like scissors
        'belly_flash': 'jets',         # version B, chosen by the user in the game, 2026-12-25
        'missile_flash': 'flame',      # version B, chosen by the user in the game, 2026-12-26
        'lens_scale': 0.43,            # LENS is for vehicles of about 3.5 metres a unit
    },
    'mi24': {
        # the Mi-24V Hind-E (docs/mi-24v-hind-e-pipeline-plan.md, 2026-12-26):
        # mi24_hull.blend (Hull + wheels + the helicopter's parts + lamp lenses + empties),
        # made by helicopters/mi24/b1_*.py and b2_hull.py
        'hull_front_deg': 90,
        'hull_middle': (0.0501, 0.0),  # the hull's bounding box: x -0.8523..0.9524
        # 9.695 real metres a unit x 0.9025
        'metres_per_unit': 8.75,
        'rotor_blades': 5,
        'tail_rotor_repeat': 120,      # degrees: three blades
        'belly_flash': 'jets',
        'missile_flash': 'flame',
        'lens_scale': 0.40,            # LENS is for vehicles of about 3.5 metres a unit
    },
    'mh47': {
        # the MH-47E Chinook (docs/mh-47e-chinook-pipeline-plan.md, 2026-12-28):
        # mh47_hull.blend (Hull + wheels + two rotors + two guns + lamp lenses + empties),
        # made by helicopters/mh47/b1_*.py and b2_hull.py
        'hull_front_deg': 90,
        'hull_middle': (0.0042, 0.0),  # the hull's bounding box: x -0.6085..0.6168
        # 13.0 real metres a unit x 0.9025
        'metres_per_unit': 11.73,
        'rotor_blades': 3,
        # the rear pylon from the front rotor's height on: x and z above these (model units)
        'pylon_from': (0.30, 0.112),
        'belly_flash': 'flame',        # the Miniguns': forward only
        'lens_scale': 0.30,            # LENS is for vehicles of about 3.5 metres a unit
    },
    'mi26': {
        # the Mi-26 Halo (docs/mi-26-halo-pipeline-plan.md, 2026-12-29):
        # mi26_hull.blend (Hull + wheels + main and tail rotor + lamp lenses + empties),
        # made by helicopters/mi26/b1_*.py and b2_hull.py; render at 4200 pixels or more
        'hull_front_deg': 90,
        'hull_middle': (0.0294, 0.0),  # the hull's bounding box: x -0.7967..0.8555
        # 20.41 real metres a unit x 0.9025
        'metres_per_unit': 18.42,
        'rotor_blades': 8,
        'tail_rotor_repeat': 72,       # degrees: five blades
        'lens_scale': .3,
    },
    'su24': {
        # the Su-24M Fencer-D (docs/su-24m-fencer-pipeline-plan.md, 2026-12-30), an aeroplane:
        # su24_hull.blend (Hull + wheels + two turning wings with their pylons + weapons),
        # made by helicopters/su24/b1_*.py; render at 4200 pixels or more
        'hull_front_deg': 90,
        'hull_middle': (0.0005, 0.0),  # the hull's bounding box: x -0.9418..0.9428
        # 12.96 real metres a unit x 0.9025
        'metres_per_unit': 11.70,
        'lens_scale': .3,
        'jet_nozzle': (.027, .026),    # radius, how far inside the fire is (units; jet_flames.py)
    },
    'su24_weapon': {
        # one of its weapons in the air (stage B5: su24_kh29.blend, su24_kab1500.blend, made by
        # helicopters/su24/b5_weapon.py): the Hull is the weapon, its middle on the anchor
        'hull_front_deg': 90,
        'hull_middle': (0.0, 0.0),
        'hull_bottom': 0.0,
        'metres_per_unit': 11.70,
        'jet_nozzle': (.0085, .004),
    },
    'm109': {
        # the M109A6 Paladin (docs/m109a6-paladin-pipeline-plan.md, stage B2,
        # 2026-12-21): m109_hull.blend (Hull + lamp lenses + empties) and
        # m109_turret.blend (Turret > Mantlet, turning about the trunnion > Gun,
        # sliding along the bore), cut by
        # K:/JA2v1-14_Data/VEHICLES/artillery/m109a6/b2_split.py
        'hull_front_deg': 90,
        'hull_middle': (0.1485, 0.0),  # the hull's bounding box: x -0.486..0.783
        'hull_ring': (0.308, 0.0),     # the deck's hole x 0.0586..0.5562
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.308, 0.0),
        'turret_barrel_tip_x': -0.950, # in the travel position
        'gun_elevation': 7.825,        # degrees, as the model has it (--elevation)
        'lamp_place': (-0.462, 0.274, -0.174),
        'turret_to_hull': 1.0,
        # --gun: the trunnion and the muzzle (x, z), the muzzle as the model has it
        'gun_trunnion': (0.160, -0.001),
        'gun_muzzle': (-0.950, 0.1515),
        # --gun-recoil: the tube's stroke along the bore, 0.9 m at 4.46 real metres
        # a unit (H3), three times the tanks'
        'gun_recoil': 0.202,
        # --gun-fire: the user's choice of 0.7, 0.85 and 1 (2026-12-21)
        'flash_scale': 0.85,
        # --lock (b4/m109_lock_clean.blend: Hull > Lock > Clamp): per phase the
        # frame's fold (degrees about its hinge, to the rear), the clamp's opening
        # about its ear, and the gun held out in front of it (None: the hull alone,
        # drawn under the turret)
        'lock_clamp_ear': (-0.460, 0.040, 0.079),
        'lock_phases': ((0, 0, 8), (0, 60, 8), (0, 115, 8), (0, 115, 16),
                        (22, 115, 16), (48, 60, 16), (74, 0, 16), (93, 0, None)),
        # the commander's M2 (its front-most vertex)
        'mg_tip': (0.1071, 0.1502, 0.2322),
        # metres from the middle to the muzzle at 4.41 game metres a unit
        'muzzle_reach': 4.844,
    },
    '2s19': {
        # the 2S19 Msta-S (docs/2s19-msta-pipeline-plan.md, stage B2,
        # 2026-12-22): 2s19_hull.blend and 2s19_turret.blend, cut as the
        # Paladin's by K:/JA2v1-14_Data/VEHICLES/artillery/2s19/b2_split.py;
        # render with --resolution 1920, the long gun leaves the 1280 px frame
        'hull_front_deg': 90,
        'hull_middle': (0.2646, 0.0),  # the hull's bounding box: x -0.420..0.949
        'hull_ring': (0.226, 0.0),     # the round trench in the deck, r 0.218
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.226, 0.0),
        'turret_barrel_tip_x': -1.333, # lengthened to the real gun (N1)
        'gun_elevation': 0.0,          # degrees, as the model has it (--elevation)
        'lamp_place': (-0.303, 0.155, -0.127),
        'turret_to_hull': 1.0,
        'gun_trunnion': (0.155, 0.0672),
        'gun_muzzle': (-1.333, 0.0688),
        # 0.9 m at 5.22 real metres a unit, as the Paladin's
        'gun_recoil': 0.172,
        # the Paladin's 0.85 in game metres (4.41 / 4.71)
        'flash_scale': 0.80,
        # --lock (b4/2s19_lock_clean.blend): an open fork, nothing to open; the gun
        # rises out of it and it folds forward onto the splash board
        'lock_clamp_ear': (-0.110, 0.040, 0.030),
        'lock_phases': ((0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 8),
                        (-28, 0, 8), (-58, 0, 8), (-86, 0, 8), (-110, 0, None)),
        # the commander's NSVT (its front-most vertex)
        'mg_tip': (-0.0236, 0.1231, 0.2645),
        # metres from the middle to the muzzle at 4.71 game metres a unit
        'muzzle_reach': 7.525,
    },
    'realistic': {
        # tank_realistic.blend (2026-12-11) cut the same way
        # (E:/ToBeMerged/Animations/VEHICLES/tank_realistic/split_script_used.py):
        # the turret is above the deck (z 0.012) within 0.42 of its axis, in
        # front of x -0.2 only the gun
        'hull_front_deg': 90,
        'hull_middle': (0.2224, 0.0),  # the hull's bounding box: x -0.506..0.951
        'hull_ring': (0.172, 0.0),     # the rear arc of the deck's (egg-shaped) hole, r 0.278
        'hull_ring_top': None,
        'turret_front_deg': 90,
        'turret_axis': (0.172, 0.0),
        'turret_barrel_tip_x': -0.952,
        'turret_to_hull': 1.0,
        # the roof (anti-aircraft) machine gun's muzzle
        'mg_tip': (-0.0740, 0.1064, 0.2537),
        # --fire (docs/tank-muzzle-flashes-plan.md, stage 1): with
        # tank_realistic_turret_gun.blend, the gun cut out as a Gun child by
        # E:/ToBeMerged/Animations/VEHICLES/tank_realistic/flash/gun_split.py
        'gun_axis': (0.0, 0.0655),     # y, z of the bore
        'gun_recoil': 0.068,           # 0.3 m at 4.43 real metres a unit (6.45 m / 1.457)
        'flash': 'billow2',            # the T-90's former flash improved by the user's picture (F1) ...
        'flash_scale': 0.8,            # ... for the 100 mm D-10T, not the 125 mm (F2 A)
        # metres from the middle to the muzzle at 4.00 game metres a unit
        'muzzle_reach': 4.70,
    },
}


def args():
    argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
    p = argparse.ArgumentParser()
    p.add_argument('--turret', help='the turret .blend (not for a model without one: m923, ural, ah64)')
    p.add_argument('--out', required=True)
    p.add_argument('--model', choices=sorted(MODELS), default='parts',
                   help="the model's measured values (MODELS): parts = Tank_Hull/Tank_Turret, "
                        'entire = the halves of entire_tank.blend, realistic = of tank_realistic.blend, '
                        'm1a2 = m1a2_hull.blend / m1a2_turret.blend, t90 = t90_hull.blend / t90_turret.blend, '
                        'hummer = hummer_hull.blend / hummer_turret.blend, tigr = tigr_hull.blend / tigr_turret.blend, m923 = m923_hull.blend, ural = ural_hull.blend, ah64 = ah64_hull.blend, m109 = m109_hull.blend / m109_turret.blend')
    p.add_argument('--muzzle-reach', type=float,
                   help='metres from the vehicle middle to the muzzle, turret forward '
                        "(default: the model's own value, else 4.7 as the classic tank, TANK_MUZZLE_REACH 47)")
    p.add_argument('--only', choices=('hull', 'turret'))
    p.add_argument('--frames', help='only these frames, e.g. 0,8,16')
    p.add_argument('--samples', type=int, default=32, help='EEVEE render samples')
    p.add_argument('--shadow', action='store_true',
                   help='render the parts\' shadows (hull_shd_KK.png, turret_shd_KK.png) instead')
    p.add_argument('--resolution', type=int, default=RESOLUTION,
                   help='the square frame in px (default %(default)s); the scale and the anchor in the '
                        'middle stay, a bigger frame only has more room (--fire: 1920, a flash ahead of a '
                        'long barrel leaves 1280 at the sides)')
    p.add_argument('--flash-scale', type=float, help="with --fire: this flash size instead of the model's flash_scale")
    p.add_argument('--flash', choices=('billow', 'billow2', 'fireball', 'abrams', 'ball', 'flame', 'jets'),
                   help="with --fire: this flash instead of the model's (ball = make_flash); with --belly-fire "
                        "flame, jets or a cannon's; with --missile-fire flame or a cannon's")
    p.add_argument('--flash-frames', type=int,
                   help="with --fire: this many flash frames instead of the style's (8; 'abrams' 12), "
                        "its tables resampled (docs/tank-muzzle-flashes-plan.md, F9)")
    p.add_argument('--flash-ms', metavar='MS,MS,...',
                   help='with --fire: the flash frames\' times (ms), as many as the frames '
                        '(sets --flash-frames); default the style\'s')
    p.add_argument('--fire', action='store_true',
                   help='render the cannon shot instead (docs/m1a2-abrams-pipeline-plan.md, stage B4): '
                        'rcl_KK_FF.png (the turret, the gun recoiling) and fla_KK_FF.png (the muzzle flash, '
                        'the turret as holdout) + fire.json; the model needs a Gun child of its Turret')
    p.add_argument('--shtora', action='store_true',
                   help="render the Shtora's red glow alone: stg_KK.png, 32 turret directions, the turret as "
                        "holdout; the model needs shtora_place (docs/t90-pipeline-plan.md)")
    p.add_argument('--mg-fire', action='store_true',
                   help="render the roof machine gun's flash instead: mgf_KK_FF.png (the turret as holdout) + "
                        "mg.json; the model needs mg_tip")
    p.add_argument('--gear', type=int, metavar='PHASES',
                   help="render the hull without its running gear and the running gear's PHASES phases "
                        '(trk_KK_PP.png), the hull as holdout (stage G3)')
    p.add_argument('--steer', metavar='DEG,DEG,...',
                   help='with --gear: the wheels on kingpins alone at these steering angles, str_KK_AA_PP.png')
    p.add_argument('--steer-only', action='store_true', help='with --steer: only those, not the hull and trk')
    p.add_argument('--lights', action='store_true',
                   help="render the lamps' glow (lgt_KK.png), the hull as holdout (stage G4.2)")
    p.add_argument('--lamp-place', metavar='X,Y,Z',
                   help="with --lights: the head lamps' lenses at X, +-Y, Z (model units; default the model's "
                        "lamp_place, else where the file has them)")
    p.add_argument('--tail-place', metavar='X,Y,Z', help='with --lights: the tail lights\' lenses alike')
    p.add_argument('--flat-colour', metavar='R,G,B',
                   help='one paint over the whole vehicle (sRGB 0-255) in place of the base colour '
                        'textures (no camouflage); the normal, metallic and roughness maps stay')
    p.add_argument('--elevation', type=float, metavar='DEG',
                   help="the gun raised to this angle above the horizon (default as the model has it); the model "
                        "needs gun_elevation and a Mantlet object (its origin the trunnion) in its Turret")
    p.add_argument('--no-gun', action='store_true',
                   help='the turret without its Mantlet and Gun (a gun of its own layer)')
    p.add_argument('--gun', metavar='FROM,TO,STEP',
                   help="the gun alone (Mantlet and Gun) at these elevations, e.g. 0,72,4, the turret holding it "
                        'out: gun_KK_EE.png; with --shadow its shadow, gun_shd_KK_EE.png')
    p.add_argument('--gun-recoil', metavar='FROM,TO,STEP',
                   help='render the elevating gun recoiling along its bore: grc_KK_EE_FF.png, per direction and '
                        'elevation the GUN_RECOIL_STEPS; the mantlet stays')
    p.add_argument('--gun-fire', metavar='FROM,TO,STEP',
                   help="render the elevating gun's muzzle flash (the howitzer's long fire): fla_KK_EE_FF.png")
    p.add_argument('--lock', action='store_true',
                   help="the travel lock alone (the Hull's Lock > Clamp) in the model's lock_phases: lck_KK_PP.png")
    p.add_argument('--rotor', type=int, metavar='PHASES',
                   help="a helicopter's main rotor alone at PHASES of one blade pitch, its hub on the anchor: mro_PP.png")
    p.add_argument('--rotor-object', default='main_rotor', help='with --rotor: another one of the file (rear_rotor)')
    p.add_argument('--tail-rotor', type=int, metavar='PHASES',
                   help="its tail rotor alone at PHASES of its repeat, the hull as holdout: tro_KK_PP.png")
    p.add_argument('--pylon', action='store_true',
                   help="a tandem helicopter's rear pylon above the front rotor alone (hull_KK.png)")
    p.add_argument('--missiles', action='store_true',
                   help='its missiles by how many are left (SS + 1), the hull and wheels as holdouts: msl_KK_SS.png')
    p.add_argument('--belly-gun', metavar='DEG,DEG,...',
                   help='its gun alone at these angles below the horizon: gun_KK_EE.png; with --shadow gun_shd_KK_EE.png')
    p.add_argument('--belly-fire', metavar='DEG,DEG,...',
                   help="its gun's muzzle flash alone at these angles: fla_KK_EE_FF.png, the gun as holdout")
    p.add_argument('--gun-object', default='gun', help='with --belly-gun, --belly-fire: another object of the file')
    p.add_argument('--each', action='store_true',
                   help='with --missiles: each weapon alone (SS its number), then all together; with --shadow: '
                        "the hull's shadow without them (hull_shd_KK.png) and each one's own (msl_shd_KK_SS.png)")
    p.add_argument('--film', metavar='OBJECT.PROPERTY=FROM,TO[@FIRST:LAST];...',
                   help='an aeroplane\'s moving parts, --film-steps pictures a direction while these properties go from FROM to TO '
                        '(with @ softly between these two steps)')
    p.add_argument('--film-steps', type=int, metavar='N', help='with --film: how many pictures')
    p.add_argument('--film-only', metavar='STEP,STEP,...', help='with --film: only these of them (a test)')
    p.add_argument('--film-set', metavar='OBJECT.PROPERTY=VALUE;...', help='with --film: properties that stay as they are')
    p.add_argument('--film-parts', metavar='PREFIX,PREFIX,...', default='', help='with --film: the objects that move; without it the whole vehicle')
    p.add_argument('--film-apart', metavar='PREFIX,PREFIX,...', default='', help='with --film: objects left out, drawn over the film by the game')
    p.add_argument('--film-layers', default='base,part,weapons', help='with --film: which of them to render; jet: '
                   'only the flames (jet_flames.py), with --film "jet.power=0,1;jet.phase=0,1"')
    p.add_argument('--jet-style', default='lilac', help="with --film-layers jet: one of jet_flames.py's STYLES")
    p.add_argument('--missile-fly', metavar='DEG,DEG,...',
                   help='a missile in flight at these angles below the horizon: fly_KK_EE_FF.png')
    p.add_argument('--missile-fire', action='store_true',
                   help="the flash of a missile's launch from the left and the right wing: mfl_KK_S_FF.png")
    p.add_argument('--flat-shadow', action='store_true',
                   help='with --shadow: the parts flattened onto the ground instead of Cycles: the same outline, much faster')
    p.add_argument('--shadow-vector', default='-9,1', metavar='SX,SY',
                   help='screen pixels a shadow moves per metre of height (default -9,1: the mercs\' light)')
    return p.parse_args(argv)


def mesh_objects(scene):
    return [o for o in scene.objects if o.type == 'MESH']


def bounds_z(obj):
    zs = [(obj.matrix_world @ mathutils.Vector(c)).z for c in obj.bound_box]
    return min(zs), max(zs)


GEAR_PREFIXES = ('wheel_', 'sprocket_', 'idler_', 'track_')


# a helicopter's parts with layers of their own, children of its Hull
APART = ('main_rotor', 'rear_rotor', 'mast_top', 'tail_rotor', 'gun', 'missile_', 'flying_missile')


def descendants(obj):
    out = []
    for c in obj.children:
        out.append(c)
        out.extend(descendants(c))
    return out


def gear_objects(hull):
    """The running gear of stage B3: the Hull's mesh children by name."""
    return [o for o in descendants(hull) if o.type == 'MESH' and o.name.startswith(GEAR_PREFIXES)]


def set_gear_phase(scene, phase):
    ctrl = scene.objects.get('running_gear')
    if ctrl is None:
        raise SystemExit('--gear needs the empty running_gear (its property phase)')
    ctrl['phase'] = phase
    bpy.context.view_layer.update()
    scene.frame_set(scene.frame_current)   # evaluate the drivers


def render_gear(scene, a, hull, turret, pivot, frames, gear):
    """32 hull directions x a.gear phases of the running gear alone, the
    hull hiding it where the hull is in front (the skirts)."""
    r = scene.render
    turret.hide_render = True
    for c in turret.children:
        c.hide_render = True
    hull.hide_render = False
    hull.is_holdout = True
    for o in gear:
        o.hide_render = False
    # the deck's hole under the turret: a holdout cylinder in it (the turret covers
    # it in the game, the running gear must not show through it)
    ring = scene.objects.get('ring')
    if ring is not None:
        bpy.context.view_layer.update()
        bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=0.25, depth=0.16)
        disc = bpy.context.active_object
        disc.name = 'ring_holdout'
        disc.matrix_world = ring.matrix_world.copy()
        disc.is_holdout = True
    steered = [o for o in gear if o.parent.name.startswith('kingpin_')] if a.steer else []
    for o in steered:
        o.hide_render = True
    for k in () if a.steer_only else frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        if RESOLUTION > 3000:      # small wheels in a huge picture: only the part round them
            frame_border(scene, gear)
        for f in range(a.gear):
            set_gear_phase(scene, f / a.gear)
            r.filepath = os.path.join(a.out, f'trk_{k:02d}_{f:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('running gear frames of direction', k, flush=True)
    if a.steer:
        render_steered(scene, a, pivot, frames, gear, steered)
    r.use_border = False
    hull.is_holdout = False
    set_gear_phase(scene, 0.0)


def show_only(scene, seen, holdouts=()):
    """Of all meshes only these are rendered, and those cut away what is behind them."""
    for o in mesh_objects(scene):
        o.hide_render = o not in seen and o not in holdouts
        o.is_holdout = o in holdouts


def render_pylon(scene, a, m, hull, pivot, frames):
    """32 hull directions of a tandem helicopter's rear pylon alone: what of the hull is
    higher than the front rotor, which the game draws over that rotor. The rest of the
    hull cuts it away, so its pixels are those of the hull's own pictures."""
    show_only(scene, [hull])
    x, z = m['pylon_from']
    me = hull.data
    out = bpy.data.materials.new('not_the_pylon')
    out.use_nodes = True
    t = out.node_tree
    t.nodes.clear()
    t.links.new(t.nodes.new('ShaderNodeHoldout').outputs[0], t.nodes.new('ShaderNodeOutputMaterial').inputs['Surface'])
    me.materials.append(out)
    kept = 0
    for p in me.polygons:
        if p.center.x > x and p.center.z > z:
            kept += 1
        else:
            p.material_index = len(me.materials) - 1
    print('pylon:', kept, 'of', len(me.polygons), 'faces')
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        scene.render.filepath = os.path.join(a.out, f'hull_{k:02d}.png')
        bpy.ops.render.render(write_still=True)


def render_rotor(scene, a, m, pivot):
    """A helicopter's main rotor with the mast's top (which does not turn) at a.rotor
    phases of one blade pitch, the hub on the anchor."""
    rotor = scene.objects[a.rotor_object]
    top = scene.objects.get('mast_top') if a.rotor_object == 'main_rotor' else None
    show_only(scene, [rotor] + ([top] if top else []))
    pitch = 360 / m['rotor_blades']
    # the angle of its blades as the file has them, about the hub
    outer = [v.co for v in rotor.data.vertices]
    reach = max(math.hypot(c.x, c.y) for c in outer)
    turns = [cmath.exp(1j * m['rotor_blades'] * math.atan2(c.y, c.x)) for c in outer if math.hypot(c.x, c.y) > .6 * reach]
    has = math.degrees(cmath.phase(sum(turns))) / m['rotor_blades'] - m['hull_front_deg']   # as the hull stands at rotation 0
    pivot.rotation_euler = (0, 0, 0)
    rotor.rotation_mode = 'XYZ'
    bpy.context.view_layer.update()
    pivot.location = -rotor.matrix_world.translation
    for p in range(a.rotor):
        rotor.rotation_euler = (0, 0, math.radians(p * pitch / a.rotor - has))
        scene.render.filepath = os.path.join(a.out, f'mro_{p:02d}.png')
        bpy.ops.render.render(write_still=True)
    pivot.location = (0, 0, 0)
    rotor.rotation_euler = (0, 0, 0)
    print('main rotor', a.rotor, 'phases, its blades at', round(has % pitch, 2), flush=True)


def render_tail_rotor(scene, a, m, hull, pivot, frames):
    """32 hull directions x a.tail_rotor phases of the tail rotor alone, the hull
    hiding it where the hull is in front."""
    rotor = scene.objects['tail_rotor']
    show_only(scene, [rotor], [hull])
    rotor.rotation_mode = 'XYZ'
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        rotor.rotation_euler = (0, 0, 0)
        frame_border(scene, [rotor], margin=100)
        for p in range(a.tail_rotor):
            rotor.rotation_euler = (0, math.radians(p * m['tail_rotor_repeat'] / a.tail_rotor), 0)
            scene.render.filepath = os.path.join(a.out, f'tro_{k:02d}_{p:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('tail rotor of direction', k, flush=True)
    scene.render.use_border = False
    rotor.rotation_euler = (0, 0, 0)


def missiles_of(hull):
    """missile_1 ... missile_N, in the order they are fired."""
    return sorted((o for o in descendants(hull) if o.name.startswith('missile_')), key=lambda o: int(o.name[8:]))


def render_missiles(scene, a, hull, gear, pivot, frames):
    """32 hull directions x the missiles left on the pylons (1 ... all of them);
    with --each every one of them alone, then all together."""
    missiles = missiles_of(hull)
    shown = [missiles[-left:] for left in range(1, len(missiles) + 1)]
    if a.each:
        shown = [[o] for o in missiles] + [missiles]
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        frame_border(scene, missiles)
        for i, some in enumerate(shown):
            show_only(scene, some, [hull] + gear)
            scene.render.filepath = os.path.join(a.out, f'msl_{k:02d}_{i:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('missiles of direction', k, flush=True)
    scene.render.use_border = False


def set_controls(scene, values):
    """{'object.property': value} into the file's control objects, their drivers evaluated."""
    for key, value in values.items():
        name, _, prop = key.partition('.')
        o = scene.objects.get(name)
        if o is None or prop not in o:
            raise SystemExit(f'no property {prop} of an object {name}')
        o[prop] = float(value)
        o.update_tag()
    scene.frame_set(scene.frame_current)
    bpy.context.view_layer.update()


def render_cropped(scene, a, name, parts, corners):
    """Only the rectangle round the parts is rendered and written; its upper left corner in
    the whole picture is noted (a whole picture of 4200 pixels takes longer to write than to render)."""
    frame_border(scene, parts)
    r = scene.render
    size = r.resolution_x
    x0, x1 = math.floor(r.border_min_x * size), math.ceil(r.border_max_x * size)
    y0, y1 = math.floor(r.border_min_y * size), math.ceil(r.border_max_y * size)
    # a quarter of a pixel more, or rounding down makes it a pixel smaller now and then
    r.border_min_x, r.border_max_x, r.border_min_y, r.border_max_y = ((v + .25) / size for v in (x0, x1, y0, y1))
    r.use_crop_to_border = True
    r.filepath = os.path.join(a.out, name + '.png')
    bpy.ops.render.render(write_still=True)
    corners[name] = [x0, size - y1, x1 - x0, y1 - y0]
    r.use_border = r.use_crop_to_border = False


def between(scene, left, right):
    """The line in the picture that parts two weapons hanging side by side: a point on it and its
    direction (pixels, y down), the left one's side of it as the sign of the cross product."""
    size = scene.render.resolution_x

    def at(o, x):
        p = world_to_camera_view(scene, scene.camera, o.matrix_world @ mathutils.Vector((x, 0, 0)))
        return mathutils.Vector((p.x * size, (1 - p.y) * size))
    d = at(left, .1) - at(left, -.1)
    a, b = at(left, 0), at(right, 0)
    mid = (a + b) / 2
    q = a - mid
    return [mid.x, mid.y, d.x, d.y, 1 if d.x * q.y - d.y * q.x > 0 else -1]


def film_range(text):
    """FROM,TO or FROM,TO@FIRST:LAST -> (from, to, None or the steps between which it moves)"""
    values, _, window = text.partition('@')
    start, end = (float(x) for x in values.split(','))
    return start, end, tuple(int(x) for x in window.split(':')) if window else None


def film_value(value, step, n):
    """Evenly over all n steps; with a window only within it, beginning and ending softly."""
    start, end, window = value
    if window is None:
        return start + (end - start) * step / max(1, n - 1)
    t = min(1, max(0, (step - window[0]) / (window[1] - window[0])))
    return start + (end - start) * t * t * (3 - 2 * t)


def render_film(scene, a, m, hull, turret, pivot, frames, gear):
    """An aeroplane's sweeping wings, rising nose, folding wheels (docs/su-24m-fencer-pipeline-plan.md,
    stage B3): per direction the vehicle without its moving parts (base_KK), and per step the moving
    parts (part_KK_SSS) and the weapons, left and right of a kind in one picture (wpn_KK_SSS_P; between()
    tells which is which), what is in front of them cut away. With
    --shadow the same parts' shadows, with --lights the lamps' glow (lgt_KK_SSS)."""
    ranges = {k: film_range(v) for k, _, v in (q.partition('=') for q in a.film.split(';'))}
    set_controls(scene, {k: v for k, _, v in (q.partition('=') for q in (a.film_set or '').split(';') if q)})
    n = a.film_steps
    steps = [int(v) for v in a.film_only.split(',')] if a.film_only else range(n)
    weapons = missiles_of(hull)
    others = [o for o in [hull] + descendants(hull) if o.type == 'MESH' and o not in weapons]
    apart = tuple(q for q in a.film_apart.split(',') if q)
    if apart:
        others = [o for o in others if not o.name.startswith(apart)]
    prefixes = tuple(q for q in a.film_parts.split(',') if q)
    moving = [o for o in others if o.name.startswith(prefixes)] if prefixes else others
    still = [o for o in others if o not in moving]
    layers = a.film_layers.split(',')
    corners, cuts = {}, {}
    if 'jet' in layers:
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import jet_flames
        jet = jet_flames.JetFlames(hull, a.jet_style, *m['jet_nozzle'])
    if a.lights:
        render_lights(scene, a, m, hull, turret, pivot, [], gear)
        for o in others:
            o.is_holdout = True
        glows = [o for o in descendants(hull) if o.name.endswith(('_on', '_halo'))]
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for s in steps:
            set_controls(scene, {key: film_value(v, s, n) for key, v in ranges.items()})
            if 'jet' in layers:
                jet.update()
                flames = jet.objects()
                show_only(scene, flames, others + weapons)
                render_cropped(scene, a, f'jet_{k:02d}_{s:03d}', flames, corners)
                continue
            if a.lights:
                render_cropped(scene, a, f'lgt_{k:02d}_{s:03d}', glows, corners)
                continue
            if s == steps[0] and still and 'base' in layers:
                show_only(scene, still)
                render_cropped(scene, a, f'base_{k:02d}', still, corners)
            if 'part' in layers:
                show_only(scene, moving, () if a.shadow else still)
                render_cropped(scene, a, f'part_{k:02d}_{s:03d}', moving, corners)
            for i in range(0, len(weapons) if 'weapons' in layers else 0, 2):
                pair = weapons[i:i + 2]
                name = f'wpn_{k:02d}_{s:03d}_{i // 2}'
                show_only(scene, pair, () if a.shadow else others)
                render_cropped(scene, a, name, pair, corners)
                cuts[name] = between(scene, *pair)
        print('film of direction', k, flush=True)
    return {'steps': n, 'weapons': len(weapons), 'base': bool(still), 'corners': corners, 'cuts': cuts}


def render_belly_gun(scene, a, m, pivot, frames, metres):
    """32 directions x the angles below the horizon of a helicopter's gun alone, the
    ground under its trunnion on the anchor (as a turret's axis). Returns its muzzle in
    game pixels from the anchor, [direction][angle], and the trunnion [forward, right, up]
    in metres from the vehicle's middle."""
    gun = scene.objects[a.gun_object]
    ball = scene.objects.get(a.gun_object + '_ball')     # turns with the gun, does not nod
    show_only(scene, [gun, ball] if ball else [gun])
    angles = [float(v) for v in a.belly_gun.split(',')]
    tip, trunnion = belly_gun_points(gun, pivot)
    muzzles = []
    if a.shadow:
        flatten_to_shadow(scene, a, [pivot])
    for k in frames:
        z = turn_belly_gun(pivot, k, trunnion)
        row = []
        for e, deg in enumerate(angles):
            gun.rotation_euler = (0, math.radians(-deg), 0)
            scene.render.filepath = os.path.join(a.out, f"{'gun_shd' if a.shadow else 'gun'}_{k:02d}_{e:02d}.png")
            bpy.ops.render.render(write_still=True)
            local = mathutils.Matrix.Rotation(math.radians(-deg), 3, 'Y') @ tip * metres     # forward -X, right +Y
            v = mathutils.Matrix.Rotation(z, 3, 'Z') @ mathutils.Vector((local.y, -local.x, 0))
            row.append([round((v.x + v.y) * 20, 2), round((v.x - v.y) * 10 - (trunnion[2] + local.z) * PX_PER_M_GAME * math.cos(math.radians(90 - CAMERA_ROT[0])), 2)])
        muzzles.append(row)
    pivot.location = (0, 0, 0)
    gun.rotation_euler = (0, 0, 0)
    print('gun', a.gun_object, len(frames), 'directions, angles', angles, 'trunnion', trunnion, flush=True)
    return muzzles, trunnion


def belly_gun_points(gun, pivot):
    """The muzzle in the gun's own coordinates (its origin the trunnion) and the
    trunnion [forward, right, up] in metres from the vehicle's middle."""
    gun.rotation_mode = 'XYZ'
    tip = min(v.co.x for v in gun.data.vertices)
    end = [v.co for v in gun.data.vertices if v.co.x < tip + .01 * abs(tip)]
    tip = mathutils.Vector((tip, (min(c.y for c in end) + max(c.y for c in end)) / 2, (min(c.z for c in end) + max(c.z for c in end)) / 2))
    pivot.rotation_euler = (0, 0, 0)
    bpy.context.view_layer.update()
    at = gun.matrix_world.translation
    return tip, [round(at.y, 3), round(at.x, 3), round(at.z, 3)]      # the front along +Y at rotation 0


def turn_belly_gun(pivot, k, trunnion):
    """The vehicle in direction k with the ground under the gun's trunnion on the anchor."""
    z = math.radians(45 - k * 11.25)
    pivot.rotation_euler = (0, 0, z)
    pivot.location = -(mathutils.Matrix.Rotation(z, 3, 'Z') @ mathutils.Vector((trunnion[1], trunnion[0], 0)))
    return z


# The 30 mm chain gun's flash (docs/ah-64d-apache-pipeline-plan.md, stage B4): flames
# as the machine gun's, longer and yellower: (degrees from the bore to the side, metres
# behind the muzzle, length and radius in metres).
BELLY_JETS = {
    'flame': [(0, 0.0, 1.55, 0.19)],                                            # the machine gun's flame, larger
    'jets': [(0, 0.0, 1.45, 0.17), (66, 0.12, 0.80, 0.13), (-66, 0.12, 0.80, 0.13)],   # and one out of each side of the muzzle brake
}
BELLY_FLASH_MS = [25, 30, 30, 25]
BELLY_OUTER = (1.0, 0.68, 0.36)
BELLY_CORE = (1.0, 0.94, 0.78)
BELLY_HALO = (1.0, 0.48, 0.20)


def render_belly_fire(scene, a, m, pivot, frames, metres):
    """32 directions x the angles below the horizon x the flash's frames of a helicopter's
    gun, the gun as holdout. No roll about the bore: it grows and fades. Returns the
    frames' times (ms)."""
    gun = scene.objects[a.gun_object]
    ball = scene.objects.get(a.gun_object + '_ball')
    show_only(scene, [], [gun, ball] if ball else [gun])
    angles = [float(v) for v in a.belly_fire.split(',')]
    tip, trunnion = belly_gun_points(gun, pivot)
    style = a.flash or m.get('belly_flash', 'flame')
    size = a.flash_scale or m.get('belly_flash_scale', 1.0)
    if style in BELLY_JETS:
        ms = BELLY_FLASH_MS
        root = bpy.data.objects.new('belly_flash', None)
        scene.collection.objects.link(root)
        flames = []
        for f, (ls, ws, glow, fade, seed, _) in enumerate(MG_FLASH):
            parts = []
            for j, (side, back, length, radius) in enumerate(BELLY_JETS[style]):
                for kind, lf, rf, colour, g in (('halo', 1.08, 1.6, BELLY_HALO, glow * 0.45),
                                                ('outer', 1.0, 1.0, BELLY_OUTER, glow * 0.65),
                                                ('core', 0.72, 0.55, BELLY_CORE, glow * 1.4)):
                    o = make_mg_flame(f'fla_{f}_{j}_{kind}', root, length * ls * lf / metres, radius * ws * rf / metres,
                                      seed + 5 * j + {'halo': 20, 'outer': 0, 'core': 10}[kind], colour)
                    o.rotation_euler = (0, 0, math.radians(side))
                    o.location = (back / metres, 0, 0)
                    nt = o.data.materials[0].node_tree
                    nt.nodes['glow'].outputs[0].default_value = g
                    nt.nodes['fade'].outputs[0].default_value = fade * (0.55 if kind == 'halo' else 1.0)
                    nt.nodes['noise'].inputs['W'].default_value = seed * 0.61 + j * 1.7
                    parts.append(o)
            flames.append(parts)

        def show(f):
            for g, parts in enumerate(flames):
                for o in parts:
                    o.hide_render = g != f
            return flames[f]
    else:
        prof = flash_profile(style, len(BELLY_FLASH_MS), BELLY_FLASH_MS)
        ms = prof['ms']
        root, puffs, _ = make_billow_flash(scene, None, 0, 0, 0, style=style)
        size *= 4.43 / metres              # (the cannons' flashes are in the T-55's units)

        def show(f):
            update_billow_flash(root, puffs, f, prof)
            return puffs
    root.parent = gun
    root.location = tip
    root.scale = (size,) * 3
    # the fire only glows: no lamp, no shadows
    for o in scene.objects:
        if o.type == 'LIGHT':
            o.hide_render = True
        o.visible_shadow = False
    try:
        scene.eevee.use_shadows = False
    except AttributeError:
        pass
    for k in frames:
        turn_belly_gun(pivot, k, trunnion)
        for e, deg in enumerate(angles):
            gun.rotation_euler = (0, math.radians(-deg), 0)
            for f in range(len(ms)):
                frame_border(scene, show(f), 48)
                scene.render.filepath = os.path.join(a.out, f'fla_{k:02d}_{e:02d}_{f:02d}.png')
                bpy.ops.render.render(write_still=True)
        print('gun flash frames of direction', k, flush=True)
    scene.render.use_border = False
    pivot.location = (0, 0, 0)
    gun.rotation_euler = (0, 0, 0)
    return ms


# The helicopter's missiles (docs/ah-64d-apache-pipeline-plan.md, stage G6): the motor's
# flame of one in flight, three flickering frames of (length and radius in metres, seed,
# glow) of MISSILE_FLY_MS each, and the flash of its launch: --flash flame, the motor's
# flame blown back (length and width of MISSILE_FLAME_M, glow, fade, seed), or a cannon's.
MISSILE_FLY = [(1.15, 0.13, 3, 1.6), (0.95, 0.14, 8, 1.7), (1.30, 0.12, 5, 1.5)]
MISSILE_FLY_MS = 30
MISSILE_FLAME = [(0.7, 0.8, 1.7, 1.0, 1), (1.0, 1.0, 1.6, 1.0, 2), (1.05, 1.05, 1.5, 1.0, 3),
                 (0.95, 1.1, 1.3, 0.9, 4), (0.75, 1.0, 1.1, 0.7, 5), (0.5, 0.8, 0.9, 0.45, 6)]
MISSILE_FLAME_M = (2.5, 0.26)
MISSILE_FLASH_MS = [25, 30, 35, 40, 45, 50]
MISSILE_FLASH_SCALE = 0.85
MISSILE_OUTER = (1.0, 0.62, 0.30)
MISSILE_CORE = (1.0, 0.94, 0.80)
MISSILE_HALO = (1.0, 0.45, 0.16)


def missile_flame(name, root, length, radius, seed, glow, fade, metres):
    """A rocket motor's flame along the root's -X: a halo, the flame and its core."""
    parts = []
    for kind, lf, rf, colour, g in (('halo', 1.08, 1.6, MISSILE_HALO, glow * 0.45),
                                    ('outer', 1.0, 1.0, MISSILE_OUTER, glow * 0.65),
                                    ('core', 0.72, 0.55, MISSILE_CORE, glow * 1.4)):
        o = make_mg_flame(f'{name}_{kind}', root, length * lf / metres, radius * rf / metres,
                          seed + {'halo': 20, 'outer': 0, 'core': 10}[kind], colour)
        nt = o.data.materials[0].node_tree
        nt.nodes['glow'].outputs[0].default_value = g
        nt.nodes['fade'].outputs[0].default_value = fade * (0.55 if kind == 'halo' else 1.0)
        nt.nodes['noise'].inputs['W'].default_value = seed * 0.61
        o.visible_shadow = False
        parts.append(o)
    return parts


def missile_axis(o):
    """A missile on its rail (front -X, the rail has cut its top away): its middle, how much
    its axis leans to +Y and to +Z per unit of X, and its length, from the lower halves of
    18 slices."""
    v = [q.co for q in o.data.vertices]
    lo, hi = min(q.x for q in v), max(q.x for q in v)
    n = hi - lo
    radius = (max(q.y for q in v if lo + 0.05 * n <= q.x < lo + 0.45 * n) - min(q.y for q in v if lo + 0.05 * n <= q.x < lo + 0.45 * n)) / 2
    pts = []
    for i in range(1, 9):
        s = [q for q in v if lo + n * i / 20 <= q.x < lo + n * (i + 1) / 20]
        pts.append((lo + n * (i + 0.5) / 20, (min(q.y for q in s) + max(q.y for q in s)) / 2, min(q.z for q in s) + radius))
    mx, my, mz = (sum(p[i] for p in pts) / len(pts) for i in range(3))
    d = sum((p[0] - mx) ** 2 for p in pts)
    sy = sum((p[0] - mx) * (p[1] - my) for p in pts) / d
    sz = sum((p[0] - mx) * (p[2] - mz) for p in pts) / d
    x = (lo + hi) / 2
    return mathutils.Vector((x, my + sy * (x - mx), mz + sz * (x - mx))), sy, sz, n


def missile_place(o):
    """The middle of a missile ready to be fired and the place its flame leaves from: its own
    end or, of one in a launch tube, the tube's rear."""
    body = bpy.data.objects.get('flying_missile')
    if body is not None:
        return tuple(o.location + mathutils.Vector((body[p], 0, 0)) for p in ('tube_middle', 'tube_rear'))
    middle, sy, sz, n = missile_axis(o)
    return middle, middle + mathutils.Vector((n / 2, sy * n / 2, sz * n / 2))


def missile_points(hull, metres):
    """The middle of each missile on its rail, in the order they are fired: [forward,
    right, up] in metres from the vehicle's middle (vehicles.json "rocketPoints")."""
    out = []
    for o in missiles_of(hull):
        at = hull.location + missile_place(o)[0]
        out.append([round(-at.x * metres, 3), round(at.y * metres, 3), round(at.z * metres, 3)])
    return out


def flying_body(hull, fly):
    """The missile in flight as children of fly, its middle on fly's origin: its objects and
    its length."""
    collection = bpy.context.scene.collection
    whole = bpy.data.objects.get('flying_missile')
    if whole is not None:
        whole.parent = fly
        whole.matrix_parent_inverse.identity()
        whole.location = (0, 0, 0)
        return [whole], max(v.co.x for v in whole.data.vertices) - min(v.co.x for v in whole.data.vertices)
    src = missiles_of(hull)[0]
    middle, sy, sz, n = missile_axis(src)
    # straight on its own axis; the half the rail has cut is the lower one turned over
    level = (mathutils.Matrix.Rotation(-math.atan(sy), 4, 'Z') @ mathutils.Matrix.Rotation(math.atan(sz), 4, 'Y')
             @ mathutils.Matrix.Translation(-middle))
    lower = src.data.copy()
    lower.transform(level)
    bm = bmesh.new()
    bm.from_mesh(lower)
    bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=(0, 0, 0.002),
                           plane_no=(0, 0, 1), clear_outer=True)
    bm.to_mesh(lower)
    bm.free()
    upper = lower.copy()
    upper.transform(mathutils.Matrix.Rotation(math.pi, 4, 'X'))
    body = []
    for mesh in (lower, upper):
        o = src.copy()
        o.data = mesh
        collection.objects.link(o)
        o.parent = fly
        o.matrix_parent_inverse.identity()
        o.location = (0, 0, 0)
        body.append(o)
    return body, n


def render_missile_fly(scene, a, hull, pivot, frames, metres):
    """32 directions x the angles below the horizon x MISSILE_FLY's frames of one missile in
    flight, its middle on the anchor."""
    fly = bpy.data.objects.new('fly', None)
    scene.collection.objects.link(fly)
    fly.parent = hull.parent
    fly.rotation_mode = 'XYZ'
    body, n = flying_body(hull, fly)
    motor = bpy.data.objects.new('motor', None)
    scene.collection.objects.link(motor)
    motor.parent = fly
    motor.location = (n / 2 * 0.97, 0, 0)
    motor.rotation_euler = (0, 0, math.pi)
    flames = [missile_flame(f'fly_{i}', motor, *v, 1.0, metres) for i, v in enumerate(MISSILE_FLY)]
    angles = [float(v) for v in a.missile_fly.split(',')]
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for e, deg in enumerate(angles):
            fly.rotation_euler = (0, math.radians(-deg), 0)
            for f, flame in enumerate(flames):
                show_only(scene, body + flame)
                frame_border(scene, body + flame, 24)
                scene.render.filepath = os.path.join(a.out, f'fly_{k:02d}_{e:02d}_{f:02d}.png')
                bpy.ops.render.render(write_still=True)
        print('missile in flight, direction', k, flush=True)
    scene.render.use_border = False
    return angles


def render_missile_fire(scene, a, m, hull, gear, pivot, frames, metres):
    """32 directions x the left and the right wing x the frames of a launch's flash, the
    middle of the wing's missiles on the anchor (the game puts it on the one launched).
    Returns the frames' times (ms)."""
    style = a.flash or m.get('missile_flash', 'flame')
    ms = MISSILE_FLASH_MS
    root = bpy.data.objects.new('launch', None)
    scene.collection.objects.link(root)
    if style == 'flame':
        size = a.flash_scale or 1.0
        flames = [missile_flame(f'mfl_{i}', root, MISSILE_FLAME_M[0] * l, MISSILE_FLAME_M[1] * w, seed, glow, fade, metres)
                  for i, (l, w, glow, fade, seed) in enumerate(MISSILE_FLAME)]

        def show(f):
            return flames[f]
    else:
        prof = flash_profile(style, len(ms), ms)
        bpy.data.objects.remove(root)
        root, puffs, _ = make_billow_flash(scene, None, 0, 0, 0, style=style)
        size = (a.flash_scale or MISSILE_FLASH_SCALE) * 4.43 / metres   # (the cannons' flashes are in the T-55's units)
        for o in puffs:
            o.visible_shadow = False

        def show(f):
            update_billow_flash(root, puffs, f, prof)
            return puffs
    # backwards out of the missile (update_billow_flash() sets its root's own turn to 0)
    rear = bpy.data.objects.new('rear', None)
    scene.collection.objects.link(rear)
    rear.parent = hull
    rear.rotation_euler = (0, 0, math.pi)
    root.parent = rear
    root.matrix_parent_inverse.identity()
    root.location = (0, 0, 0)
    root.scale = (size,) * 3
    sides = []
    for side in (-1, 1):                   # the left wing is y < 0
        places = [v for v in (missile_place(o) for o in missiles_of(hull)) if v[0].y * side > 0]
        sides.append(tuple(sum((v[i] for v in places), mathutils.Vector()) / len(places) for i in (0, 1)))
    for k in frames:
        z = math.radians(45 - k * 11.25)
        pivot.rotation_euler = (0, 0, z)
        for side, (middle, tail) in enumerate(sides):
            at = (hull.location + middle) * metres          # forward -X, right +Y
            pivot.location = -(mathutils.Matrix.Rotation(z, 3, 'Z') @ mathutils.Vector((at.y, -at.x, at.z)))
            rear.location = tail
            for f in range(len(ms)):
                parts = show(f)
                show_only(scene, parts, [hull] + gear)
                frame_border(scene, parts, 48)
                scene.render.filepath = os.path.join(a.out, f'mfl_{k:02d}_{side}_{f:02d}.png')
                bpy.ops.render.render(write_still=True)
        print('launch flash frames of direction', k, flush=True)
    scene.render.use_border = False
    pivot.location = (0, 0, 0)
    return ms


def render_steered(scene, a, pivot, frames, gear, steered):
    """32 hull directions x the steering angles x a.gear phases of the wheels on
    kingpins alone, the hull and the other wheels in front of them cut away."""
    r = scene.render
    if not steered:
        raise SystemExit('--steer: no wheels on kingpins (children of kingpin_*)')
    ctrl = scene.objects['running_gear']
    if 'steer' not in ctrl:
        raise SystemExit("--steer needs running_gear's property steer")
    for o in gear:
        o.is_holdout = o not in steered
    for o in steered:
        o.hide_render = False
    angles = [float(v) for v in a.steer.split(',')]
    r.use_border, r.use_crop_to_border = True, False
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for i, angle in enumerate(angles):
            ctrl['steer'] = angle
            for f in range(a.gear):
                set_gear_phase(scene, f / a.gear)
                if f == 0:
                    # only the wheels' part of the picture, with room for the turning corners
                    # of their boxes and the light's edges
                    at = [world_to_camera_view(scene, scene.camera, o.matrix_world @ mathutils.Vector(c))
                          for o in steered for c in o.bound_box]
                    room = 0.05
                    r.border_min_x = max(0, min(v.x for v in at) - room)
                    r.border_max_x = min(1, max(v.x for v in at) + room)
                    r.border_min_y = max(0, min(v.y for v in at) - room)
                    r.border_max_y = min(1, max(v.y for v in at) + room)
                r.filepath = os.path.join(a.out, f'str_{k:02d}_{i:02d}_{f:02d}.png')
                bpy.ops.render.render(write_still=True)
        print('steered wheels of direction', k, flush=True)
    r.use_border = False
    ctrl['steer'] = 0.0
    for o in gear:
        o.is_holdout = False


# the lamps' glow by the lens's material: the lens's radius and strength, the
# halo's radius and strength (units of the model)
LENS = {'lamp_lens': (0.016, 12.0, 0.09, 4.0), 'tail_lens': (0.012, 8.0, 0.05, 3.0),
        'nav_lens': (0.012, 8.0, 0.06, 3.0)}


def glow_material(name, colour, glow, radius=None):
    """Emission seen from the front only (backface culling: a lamp facing
    away shows nothing); with a radius fading out from the middle (a
    spherical gradient, the halo), mixed with transparency."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    mat.use_backface_culling = True
    try:
        mat.surface_render_method = 'BLENDED'
    except AttributeError:
        mat.blend_method = 'BLEND'
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    em = nt.nodes.new('ShaderNodeEmission')
    em.inputs['Color'].default_value = colour
    em.inputs['Strength'].default_value = glow
    if radius is None:
        nt.links.new(em.outputs[0], out.inputs['Surface'])
        return mat
    mix = nt.nodes.new('ShaderNodeMixShader')
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    tc = nt.nodes.new('ShaderNodeTexCoord')
    mp = nt.nodes.new('ShaderNodeMapping')
    mp.inputs['Scale'].default_value = (1 / radius,) * 3
    grad = nt.nodes.new('ShaderNodeTexGradient')
    grad.gradient_type = 'SPHERICAL'
    sq = nt.nodes.new('ShaderNodeMath'); sq.operation = 'POWER'; sq.inputs[1].default_value = 1.5
    nt.links.new(tc.outputs['Object'], mp.inputs['Vector'])
    nt.links.new(mp.outputs['Vector'], grad.inputs['Vector'])
    nt.links.new(grad.outputs['Fac'], sq.inputs[0])
    nt.links.new(sq.outputs[0], mix.inputs['Fac'])
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(em.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    return mat


def glow_disc(name, lens, radius, material, ahead):
    """A disc at the lens, facing out of the hull (its front -X, its rear +X), or
    along the lens object's property 'facing' (x, y, z)."""
    bpy.ops.mesh.primitive_circle_add(vertices=32, radius=radius, fill_type='NGON')
    disc = bpy.context.active_object
    disc.name = name
    disc.parent = lens.parent
    disc.matrix_parent_inverse = lens.matrix_parent_inverse.copy()
    out = 1 if lens.location.x > 0 else -1
    disc.location = lens.location
    disc.location.x += ahead * out
    disc.rotation_euler = (0, math.radians(90 * out), 0)   # the circle's normal +Z turned to +-X
    if 'facing' in lens:
        facing = mathutils.Vector(lens['facing']).normalized()
        disc.location = lens.location + facing * ahead
        disc.rotation_euler = facing.to_track_quat('Z', 'Y').to_euler()
    disc.data.materials.append(material)
    return disc


# the Shtora's infra-red jammers' faint red glow: lens radius and strength,
# halo radius and strength (turret units), colour
SHTORA = (0.020, 5.0, 0.06, 1.6, (1.0, 0.07, 0.03, 1))


def render_shtora(scene, a, m, hull, turret, turret_pivot, frames):
    """32 turret directions of the Shtora's glow alone (stg_KK.png), the
    turret and its gun as holdouts, so a lens facing away is hidden."""
    r = scene.render
    if not m.get('shtora_place'):
        raise SystemExit('--shtora needs shtora_place in MODELS')
    hull.hide_render = True
    turret.hide_render = False
    turret.is_holdout = True
    for c in turret.children:
        if c.type == 'MESH':
            c.hide_render = False
            c.is_holdout = True
    lens_r, lens_glow, halo_r, halo_glow, colour = SHTORA
    x, y, z = m['shtora_place']
    for side, sy in (('L', -y), ('R', y)):
        lens = bpy.data.objects.new(f'shtora_{side}', None)
        scene.collection.objects.link(lens)
        lens.parent = turret
        lens.matrix_parent_inverse.identity()
        lens.location = (x, sy, z)
        glow_disc(lens.name + '_on', lens, lens_r, glow_material(lens.name + '_on', colour, lens_glow), 0.001)
        glow_disc(lens.name + '_halo', lens, halo_r, glow_material(lens.name + '_halo', colour, halo_glow, halo_r), 0.003)
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        r.filepath = os.path.join(a.out, f'stg_{k:02d}.png')
        bpy.ops.render.render(write_still=True)
        print('rendered', r.filepath, flush=True)


def render_lights(scene, a, m, hull, turret, pivot, frames, gear):
    """32 hull directions of the lamps' glow alone."""
    r = scene.render
    lenses = [o for o in descendants(hull) if o.type == 'MESH' and o.name.endswith('_lens')]
    if not lenses:
        raise SystemExit('--lights: the Hull has no lens objects (*_lens)')
    # the lenses moved (mirrored by their side)
    places = {'lamp_': a.lamp_place or m.get('lamp_place'), 'tail_': a.tail_place or m.get('tail_place')}
    for lens in lenses:
        for prefix, place in places.items():
            if place and lens.name.startswith(prefix):
                x, y, z = (float(v) for v in place.split(',')) if isinstance(place, str) else place
                lens.location = (x, y if lens.location.y > 0 else -y, z)
    turret.hide_render = True
    for c in turret.children:
        c.hide_render = True
    for o in [hull] + gear:
        o.hide_render = False
        o.is_holdout = True
    for lens in lenses:
        lens.hide_render = True   # replaced by a lens facing out, seen from the front only
        mat = lens.data.materials[0]
        emit = next(n for n in mat.node_tree.nodes if n.type == 'EMISSION')
        colour = tuple(emit.inputs['Color'].default_value)
        lens_r, lens_glow, halo_r, halo_glow = LENS.get(mat.name, LENS['nav_lens'] if mat.name.startswith('nav_') else LENS['lamp_lens'])
        lens_r, halo_r = lens_r * m.get('lens_scale', 1), halo_r * m.get('lens_scale', 1)
        glow_disc(lens.name + '_on', lens, lens_r, glow_material(lens.name + '_on', colour, lens_glow), 0.001)
        glow_disc(lens.name + '_halo', lens, halo_r, glow_material(lens.name + '_halo', colour, halo_glow, halo_r), 0.003)
    for k in frames:
        pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        r.filepath = os.path.join(a.out, f'lgt_{k:02d}.png')
        bpy.ops.render.render(write_still=True)
        print('rendered', r.filepath, flush=True)


def sun_towards(shadow_vector):
    """The direction to the sun (world, +Y north) from the shadow's screen
    move per metre of height: sx = 20 (X + Y), sy = 10 (X - Y) as the turret
    offsets below; a point at height 1 casts its shadow at (X, Y) on the ground,
    the sun lies the other way, 1 up."""
    sx, sy = (float(v) for v in shadow_vector.split(','))
    x = (sx / 20 + sy / 10) / 2
    y = (sx / 20 - sy / 10) / 2
    return mathutils.Vector((-x, -y, 1.0)).normalized()


# --- the cannon shot (--fire) ------------------------------------------------
# The gun's recoil: the share of the stroke per frame and how long each frame
# shows (ms): back at once, out again in about half a second.
RECOIL_STEPS = [1.0, 0.8, 0.55, 0.32, 0.15, 0.05]
RECOIL_MS = [50, 70, 90, 100, 110, 120]
# The howitzer's deep recoil (--gun-recoil): two frames back, one at the end,
# five returning, about 0.65 s
GUN_RECOIL_STEPS = [0.5, 0.88, 1.0, 0.85, 0.63, 0.40, 0.19, 0.06]
GUN_RECOIL_MS = [20, 25, 60, 90, 100, 110, 120, 125]
# The muzzle flash: length scale, brightness, opacity, colour (white -> orange
# -> dark red) per frame and the frames' times (ms), about 0.3 s.
FLASH_SCALE = [0.55, 1.0, 1.15, 1.2, 1.15, 1.05, 0.9, 0.75]
FLASH_GLOW = [1.5, 1.4, 1.3, 1.2, 1.1, 1.0, 0.9, 0.8]
FLASH_FADE = [1.0, 1.0, 0.95, 0.85, 0.7, 0.55, 0.4, 0.25]
FLASH_COLOUR = [(1.0, 0.85, 0.45), (1.0, 0.72, 0.3), (1.0, 0.6, 0.2), (1.0, 0.5, 0.14),
                (0.95, 0.4, 0.1), (0.85, 0.32, 0.08), (0.7, 0.25, 0.07), (0.55, 0.2, 0.06)]
FLASH_MS = [20, 25, 30, 35, 40, 45, 50, 55]


def flat_paint(scene, rgb):
    """--flat-colour: every Principled BSDF of the scene's meshes painted one
    colour (sRGB 0-255 to linear): its Base Color input unlinked from the
    texture and set; the other maps (normal, metallic, roughness) stay. The
    running gear (GEAR_PREFIXES: wheels, tracks) keeps its textures: a
    material it shares with the body is copied for it first."""
    lin = [((c / 255 + 0.055) / 1.055) ** 2.4 if c / 255 > 0.04045 else c / 255 / 12.92 for c in rgb]
    gear = [ob for ob in scene.objects if ob.type == 'MESH' and ob.name.startswith(GEAR_PREFIXES)]
    copies = {}
    for ob in gear:
        for slot in ob.material_slots:
            if slot.material:
                if slot.material.name not in copies:
                    copies[slot.material.name] = slot.material.copy()
                slot.material = copies[slot.material.name]
    seen = set(m.name for m in copies.values())
    for ob in scene.objects:
        if ob.type != 'MESH' or ob in gear:
            continue
        for slot in ob.material_slots:
            m = slot.material
            if not m or m.name in seen or not m.use_nodes:
                continue
            seen.add(m.name)
            for n in m.node_tree.nodes:
                if n.type == 'BSDF_PRINCIPLED':
                    inp = n.inputs['Base Color']
                    for l in list(inp.links):
                        m.node_tree.links.remove(l)
                    inp.default_value = (*lin, 1)
    print('flat colour', rgb, 'on', len(seen), 'materials')


def flash_material(name, colour_node_value):
    """Emission mixed with transparency by a noise (ragged edges); its colour,
    strength and fade are the nodes 'colour', 'glow', 'fade' set per frame."""
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    try:
        mat.surface_render_method = 'BLENDED'
    except AttributeError:
        mat.blend_method = 'BLEND'
    nt = mat.node_tree
    for n in list(nt.nodes):
        nt.nodes.remove(n)
    out = nt.nodes.new('ShaderNodeOutputMaterial')
    mix = nt.nodes.new('ShaderNodeMixShader')
    tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    em = nt.nodes.new('ShaderNodeEmission')
    col = nt.nodes.new('ShaderNodeRGB'); col.name = 'colour'
    col.outputs[0].default_value = colour_node_value
    glow = nt.nodes.new('ShaderNodeValue'); glow.name = 'glow'
    fade = nt.nodes.new('ShaderNodeValue'); fade.name = 'fade'
    tc = nt.nodes.new('ShaderNodeTexCoord')
    noise = nt.nodes.new('ShaderNodeTexNoise'); noise.name = 'noise'
    noise.noise_dimensions = '4D'   # W changes the pattern per frame
    noise.inputs['Scale'].default_value = 6.0
    noise.inputs['Detail'].default_value = 6.0
    # opacity = (noise - (1 - fade)) x 4, clamped
    sub = nt.nodes.new('ShaderNodeMath'); sub.operation = 'SUBTRACT'
    one_minus = nt.nodes.new('ShaderNodeMath'); one_minus.operation = 'SUBTRACT'
    one_minus.inputs[0].default_value = 1.0
    mul = nt.nodes.new('ShaderNodeMath'); mul.operation = 'MULTIPLY'; mul.use_clamp = True
    mul.inputs[1].default_value = 2.5
    # soft rim: the opacity falls off where the surface turns away from the view
    lw = nt.nodes.new('ShaderNodeLayerWeight'); lw.inputs['Blend'].default_value = 0.5
    rim = nt.nodes.new('ShaderNodeMath'); rim.operation = 'SUBTRACT'; rim.inputs[0].default_value = 1.0
    soft = nt.nodes.new('ShaderNodeMath'); soft.operation = 'MULTIPLY'; soft.use_clamp = True
    nt.links.new(tc.outputs['Object'], noise.inputs['Vector'])
    nt.links.new(fade.outputs[0], one_minus.inputs[1])
    nt.links.new(noise.outputs['Fac'], sub.inputs[0])
    nt.links.new(one_minus.outputs[0], sub.inputs[1])
    nt.links.new(sub.outputs[0], mul.inputs[0])
    nt.links.new(col.outputs[0], em.inputs['Color'])
    nt.links.new(glow.outputs[0], em.inputs['Strength'])
    nt.links.new(lw.outputs['Facing'], rim.inputs[1])
    nt.links.new(mul.outputs[0], soft.inputs[0])
    nt.links.new(rim.outputs[0], soft.inputs[1])
    nt.links.new(soft.outputs[0], mix.inputs['Fac'])
    nt.links.new(tr.outputs[0], mix.inputs[1])
    nt.links.new(em.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])
    return mat


def make_flash(scene, turret, tip_x, axis_y, axis_z):
    """The flash at the muzzle in the turret's own coordinates (barrel along
    -X): a bright core and an outer fireball, both ragged by a displacement."""
    root = bpy.data.objects.new('flash', None)
    scene.collection.objects.link(root)
    root.parent = turret
    root.location = (tip_x, axis_y, axis_z)
    tex = bpy.data.textures.new('flash_clouds', 'CLOUDS')
    tex.noise_scale = 0.03
    parts = []
    # the M256 has no muzzle brake: one fireball ahead of the muzzle, ~2 m
    for name, length, radius, ahead, colour in (('flash_outer', 0.42, 0.10, 0.20, (1.0, 0.6, 0.25, 1)),
                                                ('flash_core', 0.20, 0.045, 0.10, (1.0, 0.95, 0.8, 1))):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1.0)
        o = bpy.context.active_object
        o.name = name
        o.parent = root
        o.matrix_parent_inverse.identity()
        o.location = (-ahead, 0, 0)
        o.scale = (length / 2, radius, radius)
        d = o.modifiers.new('ragged', 'DISPLACE')
        d.texture = tex
        d.strength = 0.25
        d.texture_coords = 'OBJECT'
        o.data.materials.append(flash_material(name + '_mat', colour))
        o['base_scale'] = (length / 2, radius, radius)
        o['ahead'] = ahead
        parts.append(o)
    return root, parts, tex


# The T-90's flash (docs/t90-pipeline-plan.md, stage B4, the user's picture
# 2026-12-14): not one smooth fireball but two billowing lobes of ragged puffs
# ahead of the muzzle, the second farther and a little off the axis, yellow
# cores, orange edges and a few dark smoke puffs at the rims. Puffs: (ahead,
# side, up, radius, kind) in turret units at the muzzle, the T-90's 4.5 m a
# unit; kind 0 core, 1 fire, 2 smoke. Fixed (no random) so renders repeat.
BILLOW_PUFFS = [
    # the first lobe, close to the muzzle
    (0.10, 0.000, 0.000, 0.055, 0), (0.13, 0.030, 0.020, 0.060, 1), (0.12, -0.035, -0.010, 0.058, 1),
    (0.16, 0.010, 0.045, 0.055, 1), (0.17, -0.015, -0.040, 0.052, 1), (0.08, 0.040, -0.025, 0.045, 1),
    (0.20, 0.035, -0.015, 0.050, 1), (0.07, -0.050, 0.030, 0.040, 2), (0.06, 0.025, 0.055, 0.038, 2),
    (0.14, 0.000, 0.010, 0.040, 0),
    # the second lobe, farther and a little up and to one side
    (0.36, 0.015, 0.030, 0.065, 0), (0.39, 0.050, 0.055, 0.070, 1), (0.40, -0.025, 0.010, 0.068, 1),
    (0.44, 0.020, 0.080, 0.060, 1), (0.45, 0.030, -0.020, 0.058, 1), (0.33, -0.030, 0.065, 0.050, 1),
    (0.49, 0.000, 0.040, 0.052, 1), (0.31, 0.060, -0.010, 0.045, 1), (0.42, 0.065, 0.095, 0.042, 2),
    (0.38, 0.015, 0.035, 0.045, 0),
    # the neck between the lobes and wisps
    (0.26, 0.010, 0.015, 0.040, 1), (0.28, -0.020, 0.035, 0.035, 1), (0.03, 0.000, 0.000, 0.030, 0),
]
BILLOW_SMOKE = [(0.35, 0.32, 0.28), (0.30, 0.27, 0.24), (0.26, 0.23, 0.21), (0.22, 0.20, 0.18),
                (0.20, 0.18, 0.16), (0.18, 0.16, 0.15), (0.16, 0.15, 0.14), (0.15, 0.14, 0.13)]
BILLOW_SMOKE_FADE = [0.25, 0.45, 0.6, 0.65, 0.6, 0.45, 0.25, 0.0]


# The improved billow (docs/tank-muzzle-flashes-plan.md, the user's picture
# 2026-12-15, the same two lobes): many small puffs on each lobe's surface (the
# cauliflower look) round a few big inner ones, a strong contrast inside every
# puff (yellow-white patches next to dark red ones), small tongues out of the
# surface (ragged edges) and dark grey smoke only trailing back at the muzzle
# (smoke at the lobes' sides showed as grey discs over the fire from some
# directions). A fixed seed, so renders repeat; (ahead, side, up, radius,
# kind) as BILLOW_PUFFS.
def billow2_puffs():
    import random
    rnd = random.Random(1955)
    puffs = []
    # the lobes: middle (ahead, side, up), size
    for (ca, cs, cu), size, n in (((0.13, 0.0, 0.0), 0.070, 30), ((0.40, 0.020, 0.030), 0.085, 36)):
        for _ in range(4):   # the inner fire
            puffs.append((ca + rnd.uniform(-0.3, 0.3) * size, cs + rnd.uniform(-0.3, 0.3) * size,
                          cu + rnd.uniform(-0.3, 0.3) * size, size * rnd.uniform(0.5, 0.65), 0))
        for i in range(n):   # the surface puffs, a sphere's points by a golden spiral
            zz = 1 - 2 * (i + 0.5) / n
            r = (1 - zz * zz) ** 0.5
            t = i * 2.39996 + rnd.uniform(-0.2, 0.2)
            d = size * rnd.uniform(0.75, 1.0)
            v = (zz, r * math.cos(t), r * math.sin(t))   # ahead, side, up
            kind = 0 if rnd.random() < 0.2 else 1
            puffs.append((ca + v[0] * d * 1.2, cs + v[1] * d, cu + v[2] * d, size * rnd.uniform(0.32, 0.5), kind))
        for i in range(14):  # ragged edges: small tongues sticking out of the surface
            zz = 1 - 2 * (i + 0.5) / 14
            r = (1 - zz * zz) ** 0.5
            t = i * 2.39996 + 1.1
            d = size * rnd.uniform(1.15, 1.4)
            puffs.append((ca + zz * d * 1.15, cs + r * math.cos(t) * d, cu + r * math.sin(t) * d,
                          size * rnd.uniform(0.14, 0.22), 1))
    for i in range(6):   # the neck between the lobes: fire
        a = 0.22 + 0.03 * i
        puffs.append((a, rnd.uniform(-0.02, 0.03), rnd.uniform(-0.01, 0.03), rnd.uniform(0.03, 0.042), 1))
    for i in range(5):   # smoke trailing back past the muzzle
        puffs.append((0.04 - 0.035 * i, rnd.uniform(-0.04, 0.02), rnd.uniform(-0.01, 0.025), 0.028 + 0.004 * i, 2))
    return puffs


# The big fireball (docs/tank-muzzle-flashes-plan.md stage 3, the user's photo
# 2026-12-15 for the T-90): one huge, nearly white cloud ahead of the muzzle,
# taller and wider than the tank's height, ragged orange-yellow billows on its
# rim, flame licking the ground below it, no dark smoke. Made in metres at the
# T-90's 4.5 real metres a unit (flash_scale for others), a fixed seed.
FIREBALL_UNIT_M = 4.5
FIREBALL_FIRE = [(1.0, 0.9, 0.66), (1.0, 0.8, 0.48), (1.0, 0.7, 0.36), (1.0, 0.6, 0.26),
                 (0.98, 0.5, 0.18), (0.92, 0.42, 0.13), (0.82, 0.34, 0.1), (0.68, 0.27, 0.08)]


def fireball_puffs():
    import random
    rnd = random.Random(1990)
    u = 1.0 / FIREBALL_UNIT_M
    puffs = []
    ca, cu = 2.6, 0.5                      # the cloud's middle: metres ahead, up
    ea, es, eu = 2.4, 1.9, 1.9             # its half sizes along, across, up
    for _ in range(10):                    # the white-hot inside
        puffs.append(((ca + rnd.uniform(-0.45, 0.45) * ea) * u, rnd.uniform(-0.4, 0.4) * es * u,
                      (cu + rnd.uniform(-0.4, 0.45) * eu) * u, rnd.uniform(0.9, 1.2) * u, 0))
    n = 70
    for i in range(n):                     # the billows of its surface
        zz = 1 - 2 * (i + 0.5) / n
        r = (1 - zz * zz) ** 0.5
        t = i * 2.39996 + rnd.uniform(-0.2, 0.2)
        d = rnd.uniform(0.78, 0.98)
        up = cu + r * math.sin(t) * eu * d
        up = max(up, -1.5)                 # not under the ground
        puffs.append(((ca + zz * ea * d) * u, r * math.cos(t) * es * d * u, up * u,
                      rnd.uniform(0.45, 0.75) * u, 0 if rnd.random() < 0.15 else 1))
    for i in range(26):                    # ragged tongues out of the rim
        zz = 1 - 2 * (i + 0.5) / 26
        r = (1 - zz * zz) ** 0.5
        t = i * 2.39996 + 0.7
        d = rnd.uniform(1.08, 1.3)
        up = max(cu + r * math.sin(t) * eu * d, -1.6)
        puffs.append(((ca + zz * ea * d) * u, r * math.cos(t) * es * d * u, up * u,
                      rnd.uniform(0.22, 0.38) * u, 1))
    for i in range(10):                    # flame along the ground below it
        puffs.append((rnd.uniform(1.0, 4.6) * u, rnd.uniform(-1.9, 1.9) * u, rnd.uniform(-1.75, -1.5) * u,
                      rnd.uniform(0.35, 0.55) * u, 1))
    for i in range(4):                     # the neck at the muzzle
        puffs.append(((0.2 + 0.25 * i) * u, 0.0, 0.05 * i * u, (0.3 + 0.06 * i) * u, 0))
    return puffs


# The M1A2's white fireball (docs/tank-muzzle-flashes-plan.md stage 4, the
# user's photo 2026-12-16): one round, nearly white ball, its middle about 2 m
# ahead of the muzzle and 0.6 m above it, 5.3 m wide and 4.7 m high (it
# reaches back past the muzzle and down to the ground), a cauliflower surface
# with yellow-orange only at the rim, a thin bright flame line along the
# ground; no smoke. 12 frames (F9 A): the bright ball 8 x 25 ms, the fade
# 30 / 35 / 45 / 50 ms (360 ms). Made in metres at the M1A2's 4.97 real
# metres a unit, a fixed seed.
ABRAMS_UNIT_M = 4.97
ABRAMS_MS = [25, 25, 25, 25, 25, 25, 25, 25, 30, 35, 45, 50]
ABRAMS_SCALE = [0.5, 0.82, 0.97, 1.05, 1.1, 1.13, 1.15, 1.16, 1.17, 1.17, 1.16, 1.14]
ABRAMS_GLOW = [1.5, 1.5, 1.45, 1.4, 1.35, 1.28, 1.2, 1.1, 1.0, 0.9, 0.78, 0.65]
ABRAMS_FADE = [1.0, 1.0, 1.0, 1.0, 0.98, 0.95, 0.9, 0.82, 0.7, 0.55, 0.38, 0.2]
ABRAMS_FIRE = [(1.0, 0.92, 0.62), (1.0, 0.88, 0.52), (1.0, 0.83, 0.44), (1.0, 0.77, 0.36),
               (1.0, 0.7, 0.29), (1.0, 0.63, 0.23), (1.0, 0.56, 0.18), (0.98, 0.5, 0.14),
               (0.95, 0.44, 0.11), (0.9, 0.38, 0.09), (0.82, 0.32, 0.07), (0.7, 0.26, 0.06)]


def abrams_puffs():
    import random
    rnd = random.Random(2003)
    u = 1.0 / ABRAMS_UNIT_M
    puffs = []
    ca, cu = 1.7, 0.6                      # the ball's middle: metres ahead, up
    ea, es, eu = 2.65, 2.65, 2.35          # its half sizes along, across, up
    ground = -1.8                          # the ground below the muzzle
    for _ in range(12):                    # the white-hot inside
        puffs.append(((ca + rnd.uniform(-0.45, 0.45) * ea) * u, rnd.uniform(-0.45, 0.45) * es * u,
                      (cu + rnd.uniform(-0.4, 0.45) * eu) * u, rnd.uniform(1.1, 1.4) * u, 0))
    n = 48
    for i in range(n):                     # the cauliflower billows of its surface
        zz = 1 - 2 * (i + 0.5) / n
        r = (1 - zz * zz) ** 0.5
        t = i * 2.39996 + rnd.uniform(-0.2, 0.2)
        d = rnd.uniform(0.74, 0.88)
        up = max(cu + r * math.sin(t) * eu * d, ground + 0.5)
        puffs.append(((ca + zz * ea * d) * u, r * math.cos(t) * es * d * u, up * u,
                      rnd.uniform(0.7, 1.0) * u, 0 if rnd.random() < 0.3 else 1))
    for i in range(14):                    # a few small tongues out of the round rim
        zz = 1 - 2 * (i + 0.5) / 14
        r = (1 - zz * zz) ** 0.5
        t = i * 2.39996 + 0.4
        d = rnd.uniform(0.98, 1.08)
        up = max(cu + r * math.sin(t) * eu * d, ground + 0.3)
        puffs.append(((ca + zz * ea * d) * u, r * math.cos(t) * es * d * u, up * u,
                      rnd.uniform(0.3, 0.45) * u, 1))
    for i in range(40):                    # the thin orange flame line along the ground
        a = -1.8 + 7.0 * i / 39
        puffs.append((a * u, rnd.uniform(-0.15, 0.15) * u, (ground + 0.08) * u, rnd.uniform(0.13, 0.18) * u, 3))
    for i in range(3):                     # the neck at the muzzle
        puffs.append(((0.15 + 0.3 * i) * u, 0.0, 0.08 * i * u, (0.35 + 0.1 * i) * u, 0))
    return puffs


# The howitzer's long fire (docs/m109a6-paladin-pipeline-plan.md, B5, the
# user's photos of a battleship's broadside 2026-12-21): not a ball but a long
# block along the bore, about twice as long as wide, nearly as wide at both
# ends as in the middle (HOWITZER_WIDTH: the photos' measured share along the
# length), brown smoke and dark orange at the muzzle, white hot from the
# middle to the far end. Every puff has its own heat, life and growth, so the
# block swells, changes its shape and breaks up; nothing turns.
HOWITZER_UNIT_M = 4.46
# (between the puffs' middles; their radii come on top: about 9 x 4 m at its full size)
HOWITZER_LENGTH_M, HOWITZER_WIDTH_M, HOWITZER_HEIGHT_M = 7.2, 2.5, 2.2
HOWITZER_WIDTH = [0.45, 0.72, 0.95, 0.97, 0.9, 0.9, 0.97, 0.93, 0.8, 0.5]
HOWITZER_MS = [25, 25, 25, 25, 25, 25, 30, 30, 35, 35, 40, 40]
# along the bore the fire shoots out at once, across it swells more slowly
HOWITZER_LONG = [0.38, 0.66, 0.83, 0.92, 0.97, 1.0, 1.03, 1.05, 1.07, 1.08, 1.09, 1.1]
HOWITZER_ACROSS = [0.36, 0.56, 0.73, 0.85, 0.94, 1.0, 1.04, 1.07, 1.1, 1.13, 1.16, 1.18]
# heat -> the emitted colour (linear), 0 smoke ... 1 white hot
HOWITZER_HEAT = [(0.09, 0.045, 0.025), (0.30, 0.075, 0.016), (0.85, 0.27, 0.035),
                 (1.05, 0.55, 0.09), (1.15, 0.92, 0.36), (1.3, 1.22, 0.9)]


def howitzer_puffs():
    """(ahead, side, up, radius, kind, heat, life, growth, drift): life = the
    share of the time after which the puff is gone."""
    import random
    rnd = random.Random(155)
    u = 1.0 / HOWITZER_UNIT_M
    length, hw, hh = HOWITZER_LENGTH_M, HOWITZER_WIDTH_M / 2, HOWITZER_HEIGHT_M / 2
    puffs = []

    def width(t):
        return resample(HOWITZER_WIDTH, 101)[int(round(t * 100))]

    # the outline irregular: the block's middle sways and bulges along its length
    sway = [(rnd.uniform(-0.45, 0.45), rnd.uniform(-0.35, 0.45), rnd.uniform(0.75, 1.3)) for _ in range(6)]

    def add(t, side, up, radius, kind, heat, life):
        ds, du, bulge = resample(sway, 101)[min(100, int(round(t * 100)))]
        out = min(1.0, t / 0.2)            # (not at the muzzle)
        side = side * (1 + (bulge - 1) * out) + ds * out
        up = up * (1 + (bulge - 1) * out) + du * out
        puffs.append(((0.25 + t * length) * u, side * u, up * u, radius * u, kind, heat, life,
                      rnd.uniform(-0.25, 0.35), rnd.uniform(0.9, 1.25)))
    for i in range(16):                    # the white-hot inside
        t = 0.14 + 0.76 * i / 15
        w = width(t)
        add(t, rnd.uniform(-0.4, 0.4) * hw * w, rnd.uniform(-0.35, 0.35) * hh * w, rnd.uniform(0.6, 0.8) * (0.5 + 0.5 * w), 0,
            0.6 + 0.5 * min(1, t / 0.55), 0.66 + 0.2 * t)
    rings = 11
    for i in range(rings):                 # the billows of the surface, a squarish section
        for j in range(9):
            t = min(0.99, max(0.03, (i + 0.5 + rnd.uniform(-0.7, 0.7)) / rings))
            an = (j + (i % 2) * 0.5 + rnd.uniform(-0.25, 0.25)) * math.tau / 9
            c, sn = math.cos(an), math.sin(an)
            sq = (abs(c) ** 4 + abs(sn) ** 4) ** -0.25
            d = rnd.uniform(0.5, 1.0) * width(t)
            hot = 0.2 + 0.5 * min(1, t / 0.65) + rnd.uniform(-0.2, 0.2)
            add(t, c * sq * hw * d, sn * sq * hh * d, rnd.choice((0.36, 0.45, 0.55, 0.7, 0.9)) * rnd.uniform(0.9, 1.1), 1, hot, rnd.uniform(0.66, 0.92) + 0.15 * t)
    for i in range(22):                    # small tongues out of the outline
        t = rnd.uniform(0.1, 1.0)
        an = i * 2.39996
        d = rnd.uniform(0.95, 1.1) * width(t)
        add(t, math.cos(an) * hw * d, math.sin(an) * hh * d, rnd.uniform(0.2, 0.36), 1,
            rnd.uniform(0.3, 0.6), rnd.uniform(0.45, 0.8))
    for i in range(20):                    # brown smoke round the muzzle's end
        t = rnd.uniform(0.0, 0.32)
        an = i * 2.39996 + 1.0
        d = rnd.uniform(0.6, 1.05) * width(t)
        add(t, math.cos(an) * hw * d, math.sin(an) * hh * d, rnd.uniform(0.3, 0.5), 2, 0.1, rnd.uniform(0.85, 1.15))
    return puffs


def update_howitzer_flash(root, parts, f, prof, elevation):
    """Frame f of the howitzer's fire; it rises a little against the ground,
    whatever the gun's elevation."""
    n = prof['n']
    T = f / max(1, n - 1)
    e = math.radians(elevation)
    rise = 0.35 / HOWITZER_UNIT_M * T * T
    up = mathutils.Vector((-math.sin(e), 0, math.cos(e))) * rise
    for o in parts:
        ahead, side, high, radius, kind, i = o['puff']
        heat, life, growth, drift = o['extra']
        across = prof['across'][f] * (1 + (drift - 1) * T)
        o.location = mathutils.Vector((-ahead * prof['long'][f], side * across, high * across)) + up
        r = radius * (0.25 + 0.75 * prof['across'][f]) * (1 + growth * (T - 0.35))
        o.scale = (r, r, r)
        h = heat if kind == 2 else max(0.05, heat + 0.12 - 0.62 * T)
        x = min(max(h, 0.0), 1.0) * (len(HOWITZER_HEAT) - 1)
        k = min(int(x), len(HOWITZER_HEAT) - 2)
        c = [p + (q - p) * (x - k) for p, q in zip(HOWITZER_HEAT[k], HOWITZER_HEAT[k + 1])]
        gone = min(1.0, max(0.0, (T - (life - 0.4)) / 0.4))
        nt = o.data.materials[0].node_tree
        nt.nodes['colour'].outputs[0].default_value = (*c, 1)
        nt.nodes['glow'].outputs[0].default_value = 1.0
        # the edge frays a little, the rest goes as a veil (not a cloud of specks)
        nt.nodes['fade'].outputs[0].default_value = (0.85 if kind == 2 else 1.0) - 0.3 * gone
        nt.nodes['veil'].outputs[0].default_value = (0.75 if kind == 2 else 1.0) * (1 - gone) ** 1.3
        nt.nodes['noise'].inputs['W'].default_value = T * 0.42 + i * 0.11


def resample(table, n):
    """A per-frame table stretched or shrunk to n frames (linear; the same
    table for its own length)."""
    if n == len(table):
        return list(table)
    out = []
    for f in range(n):
        x = f * (len(table) - 1) / max(1, n - 1)
        i = min(int(x), len(table) - 2)
        t = x - i
        a, b = table[i], table[i + 1]
        if isinstance(a, tuple):
            out.append(tuple(p + (q - p) * t for p, q in zip(a, b)))
        else:
            out.append(a + (b - a) * t)
    return out


def flash_profile(style, frames=None, ms=None):
    """The flash's per-frame tables for a style: ms, scale, glow, fade and
    fire colours, n frames (the style's own count unless --flash-frames /
    --flash-ms ask for another)."""
    if style == 'howitzer':
        base = dict(ms=HOWITZER_MS, long=HOWITZER_LONG, across=HOWITZER_ACROSS)
    elif style == 'abrams':
        base = dict(ms=ABRAMS_MS, scale=ABRAMS_SCALE, glow=ABRAMS_GLOW, fade=ABRAMS_FADE, fire=ABRAMS_FIRE)
    else:
        base = dict(ms=FLASH_MS, scale=FLASH_SCALE, glow=FLASH_GLOW, fade=FLASH_FADE,
                    fire=FIREBALL_FIRE if style == 'fireball' else FLASH_COLOUR)
    if ms:
        frames = len(ms)
    n = frames or len(base['ms'])
    prof = {k: resample(v, n) for k, v in base.items()}
    prof['ms'] = list(ms) if ms else [int(round(v)) for v in prof['ms']]
    prof['n'] = n
    if style == 'howitzer':
        return prof
    prof['smoke'] = resample(BILLOW2_SMOKE if style == 'billow2' else BILLOW_SMOKE, n)
    prof['smoke_fade'] = resample(BILLOW2_SMOKE_FADE if style == 'billow2' else BILLOW_SMOKE_FADE, n)
    prof['n'] = n
    return prof


BILLOW2_SMOKE = [(0.20, 0.18, 0.16), (0.17, 0.155, 0.14), (0.15, 0.135, 0.12), (0.13, 0.12, 0.11),
                 (0.12, 0.11, 0.10), (0.11, 0.10, 0.095), (0.10, 0.095, 0.09), (0.095, 0.09, 0.085)]
BILLOW2_SMOKE_FADE = [0.45, 0.6, 0.7, 0.72, 0.7, 0.6, 0.5, 0.3]


def make_billow_flash(scene, turret, tip_x, axis_y, axis_z, style='billow'):
    """The T-90's flash: BILLOW_PUFFS as ragged spheres (a stronger, finer
    displacement than make_flash's), one material per puff; style 'billow2':
    billow2_puffs() with a stronger contrast inside the puffs."""
    ab = style == 'abrams'
    hz = style == 'howitzer'
    fb = style in ('fireball', 'abrams', 'howitzer')
    v2 = style in ('billow2', 'fireball', 'abrams', 'howitzer')
    puffs = howitzer_puffs() if hz else abrams_puffs() if ab else fireball_puffs() if fb else billow2_puffs() if v2 else BILLOW_PUFFS
    root = bpy.data.objects.new('flash', None)
    scene.collection.objects.link(root)
    root.parent = turret
    root.location = (tip_x, axis_y, axis_z)
    tex = bpy.data.textures.new('billow_clouds', 'CLOUDS')
    tex.noise_scale = 0.25 if v2 else 0.35
    tex.noise_depth = 4 if v2 else 3
    parts = []
    root['style'] = style
    for i, (ahead, side, up, radius, kind, *extra) in enumerate(puffs):
        bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4, radius=1.0)
        o = bpy.context.active_object
        o.name = f'billow_{i:02d}'
        o.parent = root
        o.matrix_parent_inverse.identity()
        o.location = (-ahead, side, up)
        o.scale = (radius, radius, radius)
        o.rotation_euler = (i * 0.9, i * 1.7, i * 2.3)   # each puff its own lumps
        d = o.modifiers.new('ragged', 'DISPLACE')
        d.texture = tex
        d.strength = 0.7 if v2 else 0.45
        d.mid_level = 0.5
        d.texture_coords = 'OBJECT'
        mat = flash_material(o.name + '_mat', (1, 0.6, 0.2, 1))
        # brighter and darker patches inside a puff (the photo's cauliflower
        # look): the strength x (0.3 + 1.4 x a second, coarser noise)
        nt = mat.node_tree
        em = next(n for n in nt.nodes if n.type == 'EMISSION')
        pat = nt.nodes.new('ShaderNodeTexNoise'); pat.name = 'patches'
        pat.noise_dimensions = '4D'
        pat.inputs['Scale'].default_value = 2.5
        pat.inputs['Detail'].default_value = 3.0
        pat.inputs['W'].default_value = i * 0.53
        nt.links.new(next(n for n in nt.nodes if n.type == 'TEX_COORD').outputs['Object'], pat.inputs['Vector'])
        k1 = nt.nodes.new('ShaderNodeMath'); k1.operation = 'MULTIPLY_ADD'
        k1.inputs[1].default_value = 1.0 if fb else 2.2 if v2 else 1.4
        k1.inputs[2].default_value = 0.65 if fb else 0.1 if v2 else 0.3
        nt.links.new(pat.outputs['Fac'], k1.inputs[0])
        if v2:
            # the dark patches also redder: the colour x (dark red) where the
            # patch noise is low, a sharp edge between
            pat.inputs['Scale'].default_value = 1.6
            pat.inputs['Detail'].default_value = 2.0
            mr = nt.nodes.new('ShaderNodeMapRange')
            mr.inputs['From Min'].default_value = 0.38; mr.inputs['From Max'].default_value = 0.6
            mr.inputs['To Min'].default_value = 1.0; mr.inputs['To Max'].default_value = 0.0
            nt.links.new(pat.outputs['Fac'], mr.inputs['Value'])
            shade = nt.nodes.new('ShaderNodeMixRGB'); shade.blend_type = 'MULTIPLY'
            # the fireball: milder, its billows orange, not dark red
            # (the M1A2's white ball milder still: a soft cauliflower shading)
            shade.inputs['Color2'].default_value = ((0.95, 0.75, 0.45, 1) if hz and kind == 0 else (0.5, 0.2, 0.06, 1) if hz
                                                    else (0.92, 0.68, 0.42, 1) if ab else (0.85, 0.45, 0.2, 1) if fb
                                                    else (0.42, 0.14, 0.06, 1))
            nt.links.new(mr.outputs['Result'], shade.inputs['Fac'])
            nt.links.new(nt.nodes['colour'].outputs[0], shade.inputs['Color1'])
            nt.links.new(shade.outputs['Color'], em.inputs['Color'])
        k2 = nt.nodes.new('ShaderNodeMath'); k2.operation = 'MULTIPLY'
        nt.links.new(nt.nodes['glow'].outputs[0], k2.inputs[0])
        nt.links.new(k1.outputs[0], k2.inputs[1])
        nt.links.new(k2.outputs[0], em.inputs['Strength'])
        if v2 and kind != 2:
            # a harder, more ragged edge of the fire (the opacity's slope)
            next(m for m in nt.nodes if m.type == 'MATH' and m.operation == 'MULTIPLY'
                 and m.use_clamp and abs(m.inputs[1].default_value - 2.5) < 1e-6).inputs[1].default_value = 4.5
        if v2 and kind == 2:
            # smoke: no bright patches, a flat dark grey
            nt.links.new(nt.nodes['colour'].outputs[0], em.inputs['Color'])
        if hz:
            # the veil: an even opacity; the rim deep orange whatever the heat
            soft = next(l.from_node for l in nt.links if l.to_node.type == 'MIX_SHADER' and l.to_socket.name in ('Fac', 'Factor'))
            veil = nt.nodes.new('ShaderNodeValue'); veil.name = 'veil'
            thin = nt.nodes.new('ShaderNodeMath'); thin.operation = 'MULTIPLY'
            nt.links.new(soft.outputs[0], thin.inputs[0]); nt.links.new(veil.outputs[0], thin.inputs[1])
            nt.links.new(thin.outputs[0], next(n for n in nt.nodes if n.type == 'MIX_SHADER').inputs[0])
            if kind != 2:
                edge = nt.nodes.new('ShaderNodeMapRange')
                edge.inputs['From Min'].default_value = 0.15; edge.inputs['From Max'].default_value = 0.6
                edge.inputs['To Min'].default_value = 1.0; edge.inputs['To Max'].default_value = 0.0
                facing = next(n for n in nt.nodes if n.type == 'MATH' and n.operation == 'SUBTRACT'
                              and n.inputs[1].is_linked and n.inputs[1].links[0].from_node.type == 'LAYER_WEIGHT')
                nt.links.new(facing.outputs[0], edge.inputs['Value'])
                tint = nt.nodes.new('ShaderNodeMixRGB'); tint.blend_type = 'MULTIPLY'
                tint.inputs['Color2'].default_value = (0.75, 0.3, 0.08, 1)
                before = em.inputs['Color'].links[0].from_socket
                nt.links.new(edge.outputs['Result'], tint.inputs['Fac'])
                nt.links.new(before, tint.inputs['Color1'])
                nt.links.new(tint.outputs['Color'], em.inputs['Color'])
        o.data.materials.append(mat)
        o['puff'] = (ahead, side, up, radius, kind, i)
        if extra:
            o['extra'] = extra
        parts.append(o)
    return root, parts, tex


def update_billow_flash(root, parts, f, prof):
    """Frame f of the billow flash (prof: flash_profile's tables): the first
    lobe at once, the second from frame 1; the puffs swell and drift outwards,
    the fire cools from yellow to dark red, the smoke darkens, all fade."""
    n = prof['n']
    step = round(n / 8)                # one frame of the 8-frame tables
    t7 = f * 7 / max(1, n - 1)         # the frame on the 8-frame time line
    style = root.get('style')
    g = prof['scale'][f]
    for o in parts:
        ahead, side, up, radius, kind, i = o['puff']
        far = ahead > {'fireball': 0.75, 'abrams': 0.6}.get(style, 0.30)
        grow = g if not far else (0.35 if f == 0 else g)
        spread = 0.6 + 0.4 * grow
        o.location = (-ahead * (0.75 + 0.25 * grow), side * spread * (1.0 + 0.15 * t7 / 7),
                      up * spread + 0.004 * t7)
        r = radius * (0.55 + 0.45 * grow)   # no random pulse (stage 3a)
        o.scale = (r, r, r)
        nt = o.data.materials[0].node_tree
        if kind == 2:
            c, glow, fade = prof['smoke'][f], 0.7 if style == 'billow2' else 0.8, prof['smoke_fade'][f]
        elif kind == 3:                # the ground's flame line: orange, dimmer
            c = prof['fire'][min(n - 1, f + 4 * step)]
            glow, fade = prof['glow'][f] * 0.8, prof['fade'][f] * 0.85
        elif style in ('fireball', 'abrams'):
            # (the M1A2's rim two steps more orange than its core)
            c = prof['fire'][min(n - 1, f + (0 if kind == 0 else (2 if style == 'abrams' else 1) * step))]
            if kind == 0:
                c = (1.0, min(1.0, c[1] + 0.05), min(1.0, c[2] + 0.12))
            glow = prof['glow'][f] * ((1.25 if style == 'abrams' else 1.5) if kind == 0 else 1.0)
            fade = prof['fade'][f]
        else:
            c = prof['fire'][min(n - 1, f + (1 if kind == 0 else 2) * step)]
            if kind == 0:
                c = (1.0, min(1.0, c[1] + 0.15), min(1.0, c[2] + 0.15))
            glow = prof['glow'][f] * (1.1 if kind == 0 else 0.85)
            fade = prof['fade'][f]
        nt.nodes['colour'].outputs[0].default_value = (*c, 1)
        nt.nodes['glow'].outputs[0].default_value = glow
        nt.nodes['fade'].outputs[0].default_value = fade
        # the texture evolves slowly in place (stage 3a: was f * 0.37, read as swirling)
        nt.nodes['noise'].inputs['W'].default_value = t7 * 0.06 + i * 0.11
    root.rotation_euler = (0, 0, 0)   # no roll about the gun's axis (stage 3a)


# The roof machine gun's flash (the user's picture 2026-12-14: a long flame
# pointed at both ends, a white core and peach edges, wavy and ragged): per
# frame (length share, width share, glow, fade, seed, ms); about 0.11 s, each
# shot of a burst starts it again, the frames differ so a burst flickers.
MG_FLASH_LENGTH_M = 1.0
MG_FLASH_RADIUS_M = 0.11
MG_FLASH = [(0.65, 0.8, 1.7, 1.0, 1, 25), (1.0, 1.0, 1.5, 1.0, 2, 30),
            (0.9, 1.05, 1.3, 0.9, 3, 30), (0.6, 0.9, 1.0, 0.6, 4, 25)]
MG_FLASH_OUTER = (1.0, 0.72, 0.5)
MG_FLASH_CORE = (1.0, 0.95, 0.85)
MG_FLASH_HALO = (1.0, 0.55, 0.3)


def mg_flame_profile(t):
    """The flame's radius share along it, t 0 at the muzzle, 1 at the far tip:
    quickly wide, then a long taper to a point."""
    if t < 0.28:
        return math.sin(t / 0.28 * math.pi / 2) ** 0.8
    return max(0.0, 1.0 - (t - 0.28) / 0.72) ** 0.75


def make_mg_flame(name, root, length, radius, seed, colour):
    """A spindle along -X from the root (the muzzle), its radius by
    mg_flame_profile, made wavy and ragged by a fixed noise (seed)."""
    bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=32, radius=1.0)
    o = bpy.context.active_object
    o.name = name
    o.parent = root
    o.matrix_parent_inverse.identity()
    o.location = (0, 0, 0)          # made at the 3D cursor, wherever the file left it
    o.rotation_euler = (0, 0, 0)
    off = mathutils.Vector((seed * 7.31, seed * 3.17, seed * 5.53))
    for v in o.data.vertices:
        x, y, z = v.co
        t = (1.0 - z) / 2.0                       # z 1 -> the muzzle
        rho = math.hypot(x, y)
        ux, uy = (x / rho, y / rho) if rho > 1e-6 else (0.0, 0.0)
        # bulges along the flame and small tongues round it
        wave = 1.0 + 0.18 * mathutils.noise.noise(mathutils.Vector((t * 5.0, 0.0, 0.0)) + off)
        rag = 1.0 + 0.28 * mathutils.noise.noise(mathutils.Vector((t * 14.0, ux * 1.6, uy * 1.6)) + off * 2.0)
        r = radius * mg_flame_profile(t) * wave * rag
        v.co = (-t * length, ux * r, uy * r)
    o.data.update()
    mat = flash_material(name + '_mat', (*colour, 1))
    mat.node_tree.nodes['noise'].inputs['Scale'].default_value = 3.0 / max(length, 1e-6)
    o.data.materials.append(mat)
    return o


def render_mg_fire(scene, a, m, hull, turret, turret_pivot, frames, s):
    """32 turret directions x the roof machine gun's flash frames
    (mgf_KK_FF.png), the turret as holdout; mg.json the frames' times."""
    r = scene.render
    if not m.get('mg_tip'):
        raise SystemExit('--mg-fire needs mg_tip in MODELS')
    hull.hide_render = True
    turret.hide_render = False
    turret.is_holdout = True
    # (--no-gun: an elevating gun, a layer of its own, holds nothing out)
    gone = gun_parts(turret)[1] if a.no_gun else []
    for c in descendants(turret):
        if c.type == 'MESH' and c not in gone:
            c.hide_render = False
            c.is_holdout = True
    root = bpy.data.objects.new('mg_flash', None)
    scene.collection.objects.link(root)
    root.parent = turret
    root.location = m['mg_tip']
    length, radius = MG_FLASH_LENGTH_M / s, MG_FLASH_RADIUS_M / s
    flames = []
    for f, (ls, ws, glow, fade, seed, _) in enumerate(MG_FLASH):
        pair = []
        for kind, lf, rf, colour, g in (('halo', 1.08, 1.6, MG_FLASH_HALO, glow * 0.45),
                                        ('outer', 1.0, 1.0, MG_FLASH_OUTER, glow * 0.6),
                                        ('core', 0.72, 0.55, MG_FLASH_CORE, glow * 1.4)):
            o = make_mg_flame(f'mgf_{f}_{kind}', root, length * ls * lf, radius * ws * rf, seed + {'halo': 20, 'outer': 0, 'core': 10}[kind], colour)
            nt = o.data.materials[0].node_tree
            nt.nodes['glow'].outputs[0].default_value = g
            # the halo thin and soft, a glow round the flame
            nt.nodes['fade'].outputs[0].default_value = fade * (0.55 if kind == 'halo' else 1.0)
            nt.nodes['noise'].inputs['W'].default_value = seed * 0.61
            o.hide_render = True
            pair.append(o)
        flames.append(pair)
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for f, pair in enumerate(flames):
            for g, other in enumerate(flames):
                for o in other:
                    o.hide_render = g != f
            r.filepath = os.path.join(a.out, f'mgf_{k:02d}_{f:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('mg flash frames of direction', k, flush=True)
    with open(os.path.join(a.out, 'mg.json'), 'w') as fj:
        json.dump({'mg_flash_ms': [v[5] for v in MG_FLASH], 'length_m': MG_FLASH_LENGTH_M}, fj, indent=1)


def render_fire(scene, a, m, hull, turret, turret_pivot, frames):
    """32 turret directions x the gun's recoil frames and the flash frames."""
    r = scene.render
    gun = next((c for c in turret.children if c.type == 'MESH'), None)
    if gun is None or 'gun_axis' not in m:
        raise SystemExit('--fire needs a Gun child of the Turret and gun_axis in MODELS')
    hull.hide_render = True
    turret.hide_render = False
    gun.hide_render = False
    base = gun.location.copy()
    if a.flash:
        m = dict(m, flash=None if a.flash == 'ball' else a.flash)
    if a.flash_scale:
        m = dict(m, flash_scale=a.flash_scale)
    # (the hull is no holdout: in the game it may face any way under the turret)
    billow = m.get('flash') in ('billow', 'billow2', 'fireball', 'abrams')
    prof = flash_profile(m.get('flash'), a.flash_frames,
                         [int(v) for v in a.flash_ms.split(',')] if a.flash_ms else None)
    if not billow and prof['n'] != len(FLASH_SCALE):
        raise SystemExit('--flash-frames / --flash-ms need a billow style flash')
    if billow:
        root, parts, tex = make_billow_flash(scene, turret, m['turret_barrel_tip_x'], *m['gun_axis'],
                                             style=m['flash'])
    else:
        root, parts, tex = make_flash(scene, turret, m['turret_barrel_tip_x'], *m['gun_axis'])
    # the whole flash smaller or bigger for another gun (docs/tank-muzzle-flashes-plan.md, F2)
    fs = m.get('flash_scale', 1.0)
    root.scale = (fs, fs, fs)
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        # the gun recoiling: the turret as it is, the flash hidden
        turret.is_holdout = gun.is_holdout = False
        for o in parts:
            o.hide_render = True
        for f, share in enumerate(RECOIL_STEPS):
            gun.location = base + mathutils.Vector((m['gun_recoil'] * share, 0, 0))
            r.filepath = os.path.join(a.out, f'rcl_{k:02d}_{f:02d}.png')
            bpy.ops.render.render(write_still=True)
        gun.location = base
        # the flash: the turret and the gun hide it where they are in front
        turret.is_holdout = gun.is_holdout = True
        for o in parts:
            o.hide_render = False
        for f in range(prof['n']):
            if billow:
                update_billow_flash(root, parts, f, prof)
                r.filepath = os.path.join(a.out, f'fla_{k:02d}_{f:02d}.png')
                bpy.ops.render.render(write_still=True)
                continue
            for o in parts:
                bs = o['base_scale']
                o.scale = (bs[0] * FLASH_SCALE[f], bs[1] * (0.8 + 0.2 * FLASH_SCALE[f]), bs[2] * (0.8 + 0.2 * FLASH_SCALE[f]))
                o.location = (-o['ahead'] * FLASH_SCALE[f], 0, 0)
                nt = o.data.materials[0].node_tree
                c = FLASH_COLOUR[f] if o.name == 'flash_outer' else (1.0, min(1.0, FLASH_COLOUR[f][1] + 0.2), min(1.0, FLASH_COLOUR[f][2] + 0.3))
                nt.nodes['colour'].outputs[0].default_value = (*c, 1)
                nt.nodes['glow'].outputs[0].default_value = FLASH_GLOW[f] * (1.0 if o.name == 'flash_outer' else 1.25)
                nt.nodes['fade'].outputs[0].default_value = FLASH_FADE[f]
                nt.nodes['noise'].inputs['W'].default_value = f * 0.37
            root.rotation_euler = (math.radians(f * 23.0), 0, 0)   # the ragged shape turns about the axis
            r.filepath = os.path.join(a.out, f'fla_{k:02d}_{f:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('fire frames of direction', k, flush=True)
    with open(os.path.join(a.out, 'fire.json'), 'w') as fj:
        json.dump({'recoil_steps': RECOIL_STEPS, 'recoil_ms': RECOIL_MS,
                   'flash_ms': prof['ms'], 'gun_recoil_units': m['gun_recoil']}, fj, indent=1)


def setup_shadow_pass(scene, a, parts):
    """Cycles, a shadow catcher on the ground, the parts invisible to the
    camera but casting shadows, a hard sun (S7)."""
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 8
    scene.cycles.use_denoising = False
    plane = bpy.data.objects.new('shadow_ground', bpy.data.meshes.new('shadow_ground'))
    size = 40.0
    plane.data.from_pydata([(-size, -size, 0), (size, -size, 0), (size, size, 0), (-size, size, 0)],
                           [], [(0, 1, 2, 3)])
    scene.collection.objects.link(plane)
    plane.is_shadow_catcher = True
    for o in parts:
        o.visible_camera = False
        o.visible_diffuse = o.visible_glossy = o.visible_transmission = False
        o.visible_volume_scatter = False
        o.visible_shadow = True
    for o in list(scene.objects):
        if o.type == 'LIGHT':
            o.hide_render = True
    # no light from the world: it would catch soft shadows under the parts
    bg = scene.world.node_tree.nodes.get('Background') if scene.world else None
    if bg:
        bg.inputs[1].default_value = 0.0
    sun = bpy.data.objects.new('shadow_sun', bpy.data.lights.new('shadow_sun', 'SUN'))
    scene.collection.objects.link(sun)
    sun.data.energy = 4.0
    sun.data.angle = 0.0
    sun.rotation_euler = sun_towards(a.shadow_vector).to_track_quat('Z', 'Y').to_euler()


def flatten_to_shadow(scene, a, pivots):
    """The parts flattened onto the ground along the light: the same outline as
    setup_shadow_pass's (Cycles), many times faster."""
    t = sun_towards(a.shadow_vector)
    flat = bpy.data.objects.new('flat', None)
    scene.collection.objects.link(flat)
    for pivot in pivots:
        pivot.parent = flat
        pivot.matrix_parent_inverse = mathutils.Matrix((
            (1, 0, -t.x / t.z, 0), (0, 1, -t.y / t.z, 0), (0, 0, 1e-4, 0), (0, 0, 0, 1)))


def gun_parts(turret):
    """The Mantlet with the Gun, and the rest of the turret."""
    parts = [turret] + [c for c in descendants(turret) if c.type == 'MESH']
    mantlet = next((c for c in parts if c.name == 'Mantlet'), None)
    if mantlet is None:
        raise SystemExit('--gun, --lock: the Turret has no Mantlet')
    gun = [mantlet] + [c for c in descendants(mantlet) if c.type == 'MESH']
    return mantlet, gun, [c for c in parts if c not in gun]


def raise_gun(m, mantlet, deg):
    mantlet.rotation_mode = 'XYZ'
    mantlet.rotation_euler = (0, math.radians(deg - m['gun_elevation']), 0)


def render_gun(scene, a, m, hull, turret, turret_pivot, frames, elevations):
    """32 turret directions x the elevations of the gun alone (its own layer
    over a turret packed with --no-gun, docs/m109a6-paladin-pipeline-plan.md, B4)."""
    mantlet, gun, rest = gun_parts(turret)
    for o in [hull] + [c for c in descendants(hull) if c.type == 'MESH']:
        o.hide_render = True
    for o in rest:
        o.hide_render = a.shadow   # the shadow of the gun alone
        o.is_holdout = not a.shadow
    for o in gun:
        o.hide_render = False
    part = 'gun_shd' if a.shadow else 'gun'
    if a.shadow:
        flatten_to_shadow(scene, a, [turret_pivot])
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for e, deg in enumerate(elevations):
            raise_gun(m, mantlet, deg)
            scene.render.filepath = os.path.join(a.out, f'{part}_{k:02d}_{e:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('gun frames of direction', k, flush=True)


def frame_border(scene, parts, margin=16):
    """Render only the rectangle round these parts (the picture keeps its size)."""
    bpy.context.view_layer.update()
    pts = [world_to_camera_view(scene, scene.camera, o.matrix_world @ mathutils.Vector(c)) for o in parts for c in o.bound_box]
    e = margin / scene.render.resolution_x
    r = scene.render
    r.use_border, r.use_crop_to_border = True, False
    r.border_min_x, r.border_max_x = max(0, min(p.x for p in pts) - e), min(1, max(p.x for p in pts) + e)
    r.border_min_y, r.border_max_y = max(0, min(p.y for p in pts) - e), min(1, max(p.y for p in pts) + e)


def render_gun_recoil(scene, a, m, hull, turret, turret_pivot, frames, elevations):
    """32 turret directions x the elevations x the recoil's frames: the gun's
    layer as render_gun's, the tube slid back along the bore (B5)."""
    mantlet, gun, rest = gun_parts(turret)
    tube = next(c for c in gun if c.name == 'Gun')
    for o in [hull] + [c for c in descendants(hull) if c.type == 'MESH']:
        o.hide_render = True
    for o in rest:
        o.hide_render = False
        o.is_holdout = True
    for o in gun:
        o.hide_render = False
    d = math.radians(m['gun_elevation'])
    back = mathutils.Vector((math.cos(d), 0, -math.sin(d))) * m['gun_recoil']
    base = tube.location.copy()
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for e, deg in enumerate(elevations):
            raise_gun(m, mantlet, deg)
            for f, share in enumerate(GUN_RECOIL_STEPS):
                scene.render.filepath = os.path.join(a.out, f'grc_{k:02d}_{e:02d}_{f:02d}.png')
                if os.path.exists(scene.render.filepath):   # a broken off render goes on
                    continue
                tube.location = base + back * share
                frame_border(scene, gun)
                bpy.ops.render.render(write_still=True)
        print('gun recoil frames of direction', k, flush=True)


GUN_FLASH_COARSER = 2     # --gun-fire renders 2 instead of 4 times the game's size


def render_gun_fire(scene, a, m, hull, turret, turret_pivot, frames, elevations):
    """32 turret directions x the elevations x the flash's frames of an
    elevating gun (fla_KK_EE_FF.png): the turret and the gun hold it out."""
    mantlet, gun, rest = gun_parts(turret)
    for o in [hull] + [c for c in descendants(hull) if c.type == 'MESH']:
        o.hide_render = True
    for o in gun + rest:
        o.hide_render = False
        o.is_holdout = True
    prof = flash_profile('howitzer', a.flash_frames, [int(v) for v in a.flash_ms.split(',')] if a.flash_ms else None)
    root, parts, tex = make_billow_flash(scene, mantlet, 0, 0, 0, style='howitzer')
    (tx, tz), (mx, mz) = m['gun_trunnion'], m['gun_muzzle']
    root.location = (mx - tx, 0, mz - tz)
    root.rotation_euler = (0, math.radians(m['gun_elevation']), 0)
    root.scale = (a.flash_scale or m.get('flash_scale', 1.0),) * 3
    # some 150 puffs over each other: only their near sides, half the picture's
    # size and less noise detail, or a frame takes minutes (and a small card
    # breaks down: Vulkan DEVICE_LOST, empty frames)
    scene.render.resolution_percentage = 100 // GUN_FLASH_COARSER
    # the fire only glows: no lamp, no shadows
    for o in scene.objects:
        if o.type == 'LIGHT':
            o.hide_render = True
        o.visible_shadow = False
    try:
        scene.eevee.use_shadows = False
    except AttributeError:
        pass
    for o in parts:
        o.data.materials[0].use_backface_culling = True
        o.data.materials[0].node_tree.nodes['noise'].inputs['Detail'].default_value = 3.0
        o.data.materials[0].node_tree.nodes['patches'].inputs['Detail'].default_value = 1.0
    for k in frames:
        turret_pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
        for e, deg in enumerate(elevations):
            raise_gun(m, mantlet, deg)
            for f in range(prof['n']):
                scene.render.filepath = os.path.join(a.out, f'fla_{k:02d}_{e:02d}_{f:02d}.png')
                if os.path.exists(scene.render.filepath):   # a broken off render goes on
                    continue
                update_howitzer_flash(root, parts, f, prof, deg)
                frame_border(scene, parts, 48)
                bpy.ops.render.render(write_still=True)
        print('gun flash frames of direction', k, flush=True)
    return prof['ms']


def render_lock(scene, a, m, hull, turret, turret_pivot, pivot, ring, frames):
    """32 hull directions x the lock's phases: hull, turret (forward) and gun
    hold it out."""
    lock, clamp = scene.objects.get('Lock'), scene.objects.get('Clamp')
    if lock is None or clamp is None or 'lock_phases' not in m:
        raise SystemExit("--lock: no Lock > Clamp in the hull's file or no lock_phases in the model")
    mantlet, gun, rest = gun_parts(turret)
    moving = (lock, clamp)
    for o in [hull] + [c for c in descendants(hull) if c.type == 'MESH' and c not in moving]:
        o.is_holdout = True
    for o in moving:
        o.hide_render = False
        o.rotation_mode = 'XYZ'
    for o in gun + rest:
        o.is_holdout = True
    turret_pivot.parent = pivot
    turret_pivot.location = (ring[0], ring[1], turret_pivot.location.z)
    # the clamp turns about its ear; its origin is the lock's hinge
    hinge = mathutils.Vector(lock.location)
    ear = mathutils.Vector(m['lock_clamp_ear']) - hinge
    for p, (fold, opened, gun_deg) in enumerate(m['lock_phases']):
        lock.rotation_euler = (0, math.radians(fold), 0)
        turn = mathutils.Euler((math.radians(-opened), 0, 0))
        clamp.rotation_euler = turn
        clamp.location = hinge + ear - turn.to_matrix() @ ear
        for o in gun + rest:
            o.hide_render = gun_deg is None
        if gun_deg is not None:
            raise_gun(m, mantlet, gun_deg)
        for k in frames:
            pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
            scene.render.filepath = os.path.join(a.out, f'lck_{k:02d}_{p:02d}.png')
            bpy.ops.render.render(write_still=True)
        print('lock phase', p, flush=True)


def gun_muzzle_points(m, s, tz, turret_height, elevations):
    """The muzzle in game pixels from the turret's anchor, [direction][elevation]."""
    tx, tz0 = m['gun_trunnion']
    mx, mz = m['gun_muzzle']
    up = PX_PER_M_GAME * math.cos(math.radians(90 - CAMERA_ROT[0]))
    a1 = math.radians(-m['turret_front_deg'])
    out = []
    for k in range(32):
        z = math.radians(45 - k * 11.25)
        row = []
        for deg in elevations:
            d = math.radians(deg - m['gun_elevation'])   # about +Y: up at the front (-X)
            x = tx + (mx - tx) * math.cos(d) + (mz - tz0) * math.sin(d)
            h = tz0 - (mx - tx) * math.sin(d) + (mz - tz0) * math.cos(d)
            px, pz = (x - m['turret_axis'][0]) * s, (h - tz) * s + turret_height
            vx, vy = px * math.cos(a1), px * math.sin(a1)
            X, Y = vx * math.cos(z) - vy * math.sin(z), vx * math.sin(z) + vy * math.cos(z)
            row.append([round((X + Y) * 20, 2), round((X - Y) * 10 - pz * up, 2)])
        out.append(row)
    return out


def main():
    global RESOLUTION
    a = args()
    RESOLUTION = a.resolution
    os.makedirs(a.out, exist_ok=True)
    scene = bpy.context.scene
    m = MODELS[a.model]
    mid_x, mid_y = m['hull_middle']

    # metres per unit: the muzzle at --muzzle-reach from the middle, turret forward
    if a.muzzle_reach is None:
        a.muzzle_reach = m.get('muzzle_reach', 4.7)
    has_turret = 'turret_axis' in m
    if has_turret != bool(a.turret):
        raise SystemExit(f"--model {a.model} " + ('needs --turret' if has_turret else 'has no turret'))
    if not has_turret:
        if a.only == 'turret' or a.gun or a.gun_recoil or a.gun_fire or a.lock or a.fire or a.mg_fire or a.shtora:
            raise SystemExit('a model without a turret has only its hull, shadow, --gear and --lights')
        # the turret's place stays empty, on the hull's middle
        m = dict(m, turret_axis=(0.0, 0.0), turret_to_hull=1.0, turret_front_deg=90, hull_ring=m['hull_middle'], hull_ring_top=None)
        metres = m['metres_per_unit']
    else:
        barrel = (m['turret_axis'][0] - m['turret_barrel_tip_x']) * m['turret_to_hull']
        ring_back = m['hull_ring'][0] - mid_x  # the ring lies this far behind the middle (front -X)
        metres = a.muzzle_reach / (barrel - ring_back)

    # the hull: its middle on the origin, standing on z = 0, front along +Y;
    # the object named Hull if there is one (the M1A2's file also
    # holds the lamp lenses), else the first mesh
    hull = scene.objects.get('Hull') or mesh_objects(scene)[0]
    apart = [o for o in descendants(hull) if o.type == 'MESH' and o.name.startswith(APART)]
    for o in apart:   # a helicopter's parts have layers of their own; its shadow holds the missiles
        o.hide_render = not (a.shadow and o.name.startswith('missile_')) or a.each
    layers = a.rotor or a.tail_rotor or a.pylon or a.missiles or a.belly_gun or a.belly_fire or a.missile_fly or a.missile_fire or a.film
    if layers and not apart and not a.film:
        raise SystemExit("--rotor, --tail-rotor, --pylon, --missiles, --belly-gun, --belly-fire, --missile-fly, --missile-fire: "
                         "the Hull has no such parts (a helicopter's)")
    # standing on its lowest point, its running gear's included (stage B3's
    # wheels and tracks are the Hull's children)
    hull_zmin = min(bounds_z(o)[0] for o in [hull] + [c for c in descendants(hull) if c.type == 'MESH'
                                                        and not c.hide_render])
    hull_zmin = m.get('hull_bottom', hull_zmin)     # what flies is placed by its middle
    gear = gear_objects(hull)
    if a.gear and not gear:
        raise SystemExit('--gear: the Hull has no running gear (wheel_*, sprocket_*, idler_*, track_*)')
    if (a.steer and not a.gear) or (a.steer_only and not a.steer):
        raise SystemExit('--steer needs --gear, --steer-only needs --steer')
    pivot = bpy.data.objects.new('vehicle', None)
    scene.collection.objects.link(pivot)
    hull_root = bpy.data.objects.new('hull_root', None)
    scene.collection.objects.link(hull_root)
    hull_root.parent = pivot
    hull_root.rotation_euler = (0, 0, math.radians(-m['hull_front_deg']))
    hull_root.scale = (metres,) * 3
    hull.parent = hull_root
    hull.location = (-mid_x, -mid_y, -hull_zmin)

    # the turret, appended from its file: axis on the origin, on the ring's top
    loaded = []
    if has_turret:
        with bpy.data.libraries.load(a.turret, link=False) as (src, dst):
            dst.objects = list(src.objects)
        for o in dst.objects:
            if o is not None and o.type == 'MESH':
                scene.collection.objects.link(o)
                loaded.append(o)
    else:   # an empty mesh, never rendered
        loaded.append(bpy.data.objects.new('Turret', bpy.data.meshes.new('no_turret')))
        scene.collection.objects.link(loaded[0])
    # the object named Turret if there is one (the M1A2's Gun is its child), else the last mesh
    turret = next((o for o in loaded if o.name == 'Turret'), loaded[-1] if loaded else None)
    if turret is None:
        raise SystemExit('no mesh in ' + a.turret)
    tz, _ = bounds_z(turret)
    turret_pivot = bpy.data.objects.new('turret_pivot', None)
    scene.collection.objects.link(turret_pivot)
    turret_root = bpy.data.objects.new('turret_root', None)
    scene.collection.objects.link(turret_root)
    turret_root.parent = turret_pivot
    turret_root.rotation_euler = (0, 0, math.radians(-m['turret_front_deg']))
    s = metres * m['turret_to_hull']
    turret_root.scale = (s,) * 3
    turret.parent = turret_root
    turret.location = (-m['turret_axis'][0], -m['turret_axis'][1], -tz)
    ring_top = tz if m['hull_ring_top'] is None else m['hull_ring_top']
    turret_height = (ring_top - hull_zmin) * metres
    turret_pivot.location = (0, 0, turret_height)

    # the gun of a turret with a Mantlet (the M109A6): raised or left out
    turret_parts = [c for c in descendants(turret) if c.type == 'MESH']
    if a.elevation is not None or a.no_gun:
        mantlet = next((c for c in turret_parts if c.name == 'Mantlet'), None)
        if mantlet is None or 'gun_elevation' not in m:
            raise SystemExit('--elevation, --no-gun: the Turret has no Mantlet or the model no gun_elevation')
        if a.elevation is not None:
            mantlet.rotation_mode = 'XYZ'
            mantlet.rotation_euler = (0, math.radians(a.elevation - m['gun_elevation']), 0)
        if a.no_gun:
            gone = [mantlet] + [c for c in descendants(mantlet) if c.type == 'MESH']
            turret_parts = [c for c in turret_parts if c not in gone]
            for o in gone:
                o.hide_render = True

    # camera: orthographic, 30 degrees above the ground, turned 45
    cam = bpy.data.objects.new('game_camera', bpy.data.cameras.new('game_camera'))
    scene.collection.objects.link(cam)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = RESOLUTION / PX_PER_M
    cam.data.clip_start, cam.data.clip_end = 0.1, 100
    rot = [math.radians(v) for v in CAMERA_ROT]
    cam.rotation_euler = rot
    view = mathutils.Euler(rot).to_matrix() @ mathutils.Vector((0, 0, 1))
    cam.location = view * CAMERA_DIST
    scene.camera = cam

    # light of the world (the game's light from the upper left: from the west)
    for o in list(scene.objects):
        if o.type == 'LIGHT':
            o.hide_render = True
    sun = bpy.data.objects.new('game_sun', bpy.data.lights.new('game_sun', 'SUN'))
    scene.collection.objects.link(sun)
    sun.data.energy = 4.0
    sun.data.angle = math.radians(5)
    sun.rotation_euler = (math.radians(40), 0, math.radians(-90))  # shines east: from the west, 50 above
    world = scene.world or bpy.data.worlds.new('World')
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get('Background')
    if bg:
        bg.inputs[0].default_value = (0.35, 0.35, 0.35, 1)
        bg.inputs[1].default_value = 1.0

    # render output
    r = scene.render
    r.engine = 'BLENDER_EEVEE'
    try:
        scene.eevee.taa_render_samples = a.samples
    except AttributeError:
        pass
    r.resolution_x = r.resolution_y = RESOLUTION
    r.resolution_percentage = 100
    r.film_transparent = True
    r.use_motion_blur = False
    r.image_settings.file_format = 'PNG'
    r.image_settings.color_mode = 'RGBA'
    r.image_settings.color_depth = '8'
    scene.view_settings.view_transform = 'Standard'
    scene.view_settings.look = 'None'
    scene.view_settings.exposure = 0
    scene.view_settings.gamma = 1

    if a.flat_colour:
        flat_paint(scene, [float(c) for c in a.flat_colour.split(',')])
    if a.shadow and a.flat_shadow and not a.gun and not a.belly_gun:
        flatten_to_shadow(scene, a, [pivot, turret_pivot])
    elif a.shadow and not a.gun and not a.belly_gun:
        setup_shadow_pass(scene, a, [hull, turret] + turret_parts)
    frames = range(32) if not a.frames else [int(f) for f in a.frames.split(',')]
    if a.gear:
        set_gear_phase(scene, 0.0)
        for o in gear:   # the hull frames without the running gear
            o.hide_render = True
    for part in (() if a.gun or a.gun_recoil or a.gun_fire or a.lock or a.fire or a.mg_fire or a.shtora or a.lights or a.steer_only or (layers and not a.gear) else ('hull',) if a.gear or not has_turret else ('hull', 'turret')):
        if a.only and a.only != part:
            continue
        hull.hide_render = part != 'hull'
        turret.hide_render = part != 'turret'
        for child in turret_parts:  # the M1A2's Gun, the M109A6's Mantlet and its Gun
            child.hide_render = turret.hide_render
        for k in frames:
            z = math.radians(45 - k * 11.25)
            (pivot if part == 'hull' else turret_pivot).rotation_euler = (0, 0, z)
            name = f'{part}_shd_{k:02d}.png' if a.shadow else f'{part}_{k:02d}.png'
            r.filepath = os.path.join(a.out, name)
            bpy.ops.render.render(write_still=True)
            print('rendered', r.filepath, flush=True)
    if a.shadow and a.each and not a.film:      # each weapon's own shadow: the game's picture has any set of them
        for i, o in enumerate(missiles_of(hull)):
            show_only(scene, [o])
            for k in frames:
                pivot.rotation_euler = (0, 0, math.radians(45 - k * 11.25))
                frame_border(scene, [o])
                r.filepath = os.path.join(a.out, f'msl_shd_{k:02d}_{i:02d}.png')
                bpy.ops.render.render(write_still=True)
            print('shadow of', o.name, flush=True)
        r.use_border = False

    elevations = []
    if a.gun:
        lo, hi, step = (float(v) for v in a.gun.split(','))
        elevations = [lo + step * i for i in range(int(round((hi - lo) / step)) + 1)]
        render_gun(scene, a, m, hull, turret, turret_pivot, frames, elevations)
    if a.gun_recoil:
        lo, hi, step = (float(v) for v in a.gun_recoil.split(','))
        elevations = [lo + step * i for i in range(int(round((hi - lo) / step)) + 1)]
        render_gun_recoil(scene, a, m, hull, turret, turret_pivot, frames, elevations)
    if a.gun_fire:
        lo, hi, step = (float(v) for v in a.gun_fire.split(','))
        elevations = [lo + step * i for i in range(int(round((hi - lo) / step)) + 1)]
        gun_flash_ms = render_gun_fire(scene, a, m, hull, turret, turret_pivot, frames, elevations)
    if a.lock:
        rx, ry = m['hull_ring'][0] - mid_x, m['hull_ring'][1] - mid_y
        fd = math.radians(-m['hull_front_deg'])
        render_lock(scene, a, m, hull, turret, turret_pivot, pivot,
                    ((rx * math.cos(fd) - ry * math.sin(fd)) * metres, (rx * math.sin(fd) + ry * math.cos(fd)) * metres), frames)
    if a.shtora:
        render_shtora(scene, a, m, hull, turret, turret_pivot, frames)
    if a.mg_fire:
        render_mg_fire(scene, a, m, hull, turret, turret_pivot, frames, s)
    if a.fire:
        render_fire(scene, a, m, hull, turret, turret_pivot, frames)
    if a.gear:
        render_gear(scene, a, hull, turret, pivot, frames, gear)
    if a.missiles:
        render_missiles(scene, a, hull, gear, pivot, frames)
    if a.pylon:
        render_pylon(scene, a, m, hull, pivot, frames)
    if a.rotor:
        render_rotor(scene, a, m, pivot)
    if a.tail_rotor:
        render_tail_rotor(scene, a, m, hull, pivot, frames)
    if a.belly_gun:
        muzzles, trunnion = render_belly_gun(scene, a, m, pivot, frames, metres)
    if a.belly_fire:
        belly_ms = render_belly_fire(scene, a, m, pivot, frames, metres)
    if a.missile_fly:
        fly_angles = render_missile_fly(scene, a, hull, pivot, frames, metres)
    if a.missile_fire:
        launch_ms = render_missile_fire(scene, a, m, hull, gear, pivot, frames, metres)
    if a.film:
        film = render_film(scene, a, m, hull, turret, pivot, frames, gear)
    elif a.lights:
        for o in gear:
            o.hide_render = False
        render_lights(scene, a, m, hull, turret, pivot, frames, gear)

    # the turret's place per hull frame, in game pixels: the ring's middle
    # (in front-+Y vehicle coordinates) turned with the hull
    fx, fy = m['hull_ring'][0] - mid_x, m['hull_ring'][1] - mid_y
    a0 = math.radians(-m['hull_front_deg'])
    vx = (fx * math.cos(a0) - fy * math.sin(a0)) * metres
    vy = (fx * math.sin(a0) + fy * math.cos(a0)) * metres
    offsets = []
    for k in range(32):
        z = math.radians(45 - k * 11.25)
        X = vx * math.cos(z) - vy * math.sin(z)
        Y = vx * math.sin(z) + vy * math.cos(z)
        # game x = 10 X (east), game y = -10 Y (10 units a metre, a tile):
        # sx = 2 (x - y) = 20 (X + Y), sy = x + y = 10 (X - Y)
        sx = (X + Y) * 20
        sy = (X - Y) * 10
        offsets.append([round(sx), round(sy)])
    # the roof machine gun's muzzle per turret frame, in game pixels from the
    # anchor (for turret_flashes.py --mg-points): as the turret is rendered
    mg = []
    if m.get('mg_tip'):
        tx, ty, tz_tip = m['mg_tip']
        a1 = math.radians(-m['turret_front_deg'])
        px = (tx - m['turret_axis'][0]) * s
        py = (ty - m['turret_axis'][1]) * s
        pz = (tz_tip - tz) * s + turret_height
        px, py = px * math.cos(a1) - py * math.sin(a1), px * math.sin(a1) + py * math.cos(a1)
        height_px = PX_PER_M_GAME * math.cos(math.radians(90 - CAMERA_ROT[0]))  # 24.49 px a metre up
        for k in range(32):
            z = math.radians(45 - k * 11.25)
            X = px * math.cos(z) - py * math.sin(z)
            Y = px * math.sin(z) + py * math.cos(z)
            mg.append([round((X + Y) * 20), round((X - Y) * 10 - pz * height_px)])
    info = {
        'metres_per_unit': metres,
        'turret_scale': s,
        'turret_height_m': turret_height,
        'px_per_m_game': PX_PER_M_GAME,
        'supersample': SUPERSAMPLE,
        'resolution': RESOLUTION,
        'anchor': [RESOLUTION // 2, RESOLUTION // 2],
        'turret_offsets': offsets,
        'mg_muzzle': mg,
        'muzzle_reach_m': a.muzzle_reach,
    }
    if not has_turret:
        for key in ('turret_scale', 'turret_height_m', 'turret_offsets', 'mg_muzzle', 'muzzle_reach_m'):
            del info[key]
    if a.gear:
        info['gear_phases'] = a.gear
    if a.film:
        info['film'] = film
    if a.missiles:
        info['missiles'] = len(missiles_of(hull))
        info['each'] = a.each
    if a.rotor:
        at = hull.matrix_basis.translation + scene.objects[a.rotor_object].location
        info['rotor'] = {'phases': a.rotor, 'blades': m['rotor_blades'],
                         'hub': [round(-at.x * metres, 3), round(at.y * metres, 3), round(at.z * metres, 3)]}
    if a.tail_rotor:
        info['tail_rotor'] = {'phases': a.tail_rotor, 'repeat': m['tail_rotor_repeat']}
    if a.belly_gun:
        info['gun_angles'] = [float(v) for v in a.belly_gun.split(',')]
        info['gun_muzzle'] = muzzles
        info['gun_trunnion'] = trunnion
        info['turret_offsets'] = [[round((x + y) * 20, 2), round((x - y) * 10, 2)] for k in range(32) for x, y, _ in
                                  (mathutils.Matrix.Rotation(math.radians(45 - k * 11.25), 3, 'Z') @ mathutils.Vector((trunnion[1], trunnion[0], 0)),)]
    if a.belly_fire:
        info['flash_angles'] = [float(v) for v in a.belly_fire.split(',')]
        info['flash_ms'] = belly_ms
    if a.missile_fly or a.missile_fire:
        info['missile_points'] = missile_points(hull, metres)
    if a.missile_fly:
        info['fly_angles'] = fly_angles
        info['fly_ms'] = [MISSILE_FLY_MS] * len(MISSILE_FLY)
    if a.missile_fire:
        info['launch_ms'] = launch_ms
    if a.steer:
        info['steer_angles'] = [float(v) for v in a.steer.split(',')]
    if a.gun:
        info['gun_elevations'] = elevations
        info['gun_muzzle'] = gun_muzzle_points(m, s, tz, turret_height, elevations)
    if a.gun_recoil:
        info['gun_elevations'] = elevations
        info['gun_recoil_ms'] = GUN_RECOIL_MS
    if a.gun_fire:
        info['gun_elevations'] = elevations
        info['gun_flash_ms'] = gun_flash_ms
        info['supersample'] = SUPERSAMPLE / GUN_FLASH_COARSER
        info['resolution'] = RESOLUTION // GUN_FLASH_COARSER
        info['anchor'] = [RESOLUTION // GUN_FLASH_COARSER // 2] * 2
    if a.lock:
        info['lock_phases'] = len(m['lock_phases'])
    if a.shadow:
        info['shadow_vector'] = [float(v) for v in a.shadow_vector.split(',')]
    with open(os.path.join(a.out, 'render.json'), 'w') as f:
        json.dump(info, f, indent=1)
    print('metres per unit', metres, 'turret height', turret_height)


main()
