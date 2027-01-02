# The vehicle's effect points from its Blender empties for vehicles.json
# "effects" (docs/vehicle-particles-plan.md, stage 2):
#   blender -b HULL.blend -P vehicle_points.py -- --render-json RENDER/render.json
#           --middle X,Y --front-deg DEG --scale 3/2 [--exhaust turbine] [--wheels]
#           [--also main_rotor,gun,missile_]
# Reads the empties named exhaust*, track_*_rear, track_*_front, lamp* (children of
# the hull or not) and prints the "effects" block: each point as
# [forward, right, up] in the game's metres (the model's units x render.json
# metres_per_unit) from the hull's middle (--middle, as render_tank_32.py's
# hull_middle) on the ground (the hull's lowest vertex; with --wheels the
# lowest one of its wheels, the objects wheel_*, for a hull that ends above
# its tyres), with the model's
# front at --front-deg (as hull_front_deg: 90 = front along -X, 0 = along
# +Y) and unitsPerMetre = 10 x --scale (the pictures' pack_frames.py
# --scale: one metre is one tile, 10 world units, at scale 1).
# --also prints the origins of the objects whose names begin so (a rotor's hub,
# a gun's trunnion, the rockets; docs/ah-64d-apache-pipeline-plan.md) the same way.
import argparse
import json
import math
import sys

import bpy


def args():
    p = argparse.ArgumentParser()
    p.add_argument('--render-json', required=True)
    p.add_argument('--middle', required=True, help='X,Y: the hull middle in model units')
    p.add_argument('--front-deg', type=float, required=True)
    p.add_argument('--scale', default='1')
    p.add_argument('--exhaust', default='diesel', choices=('diesel', 'turbine', 'none'))
    p.add_argument('--wheels', action='store_true', help='the ground under the wheels (objects wheel_*), not under the hull')
    p.add_argument('--also', default='', help='NAME,...: print the origins of these objects too')
    return p.parse_args(sys.argv[sys.argv.index('--') + 1:])


def main():
    a = args()
    with open(a.render_json) as f:
        metres = json.load(f)['metres_per_unit']
    num, _, den = a.scale.partition('/')
    scale = float(num) / float(den or 1)
    mx, my = (float(v) for v in a.middle.split(','))
    sc = bpy.context.scene
    hull = sc.objects.get('Hull') or next(o for o in sc.objects if o.type == 'MESH')
    feet = [hull]
    if a.wheels:
        feet = [o for o in sc.objects if o.type == 'MESH' and o.name.startswith('wheel_')]
        if not feet:
            raise SystemExit('vehicle_points.py: no wheel_* objects')
    ground = min((o.matrix_world @ v.co).z for o in feet for v in o.data.vertices)
    # the model's forward and right on its ground plane
    t = math.radians(a.front_deg)
    fwd = (-math.sin(t), math.cos(t))            # 90 -> -X, 0 -> +Y
    right = (fwd[1], -fwd[0])                     # forward x up

    def point(o):
        p = o.matrix_world.translation
        dx, dy = p.x - mx, p.y - my
        return [round((dx * fwd[0] + dy * fwd[1]) * metres, 2) + 0.0,
                round((dx * right[0] + dy * right[1]) * metres, 2) + 0.0,
                round((p.z - ground) * metres, 2) + 0.0]

    empties = sorted((o for o in sc.objects if o.type == 'EMPTY'), key=lambda o: o.name)
    exhaust = [point(o) for o in empties if o.name.lower().startswith('exhaust')]
    tracks = [point(o) for o in empties if o.name.lower().startswith('track_') and o.name.lower().endswith('_rear')]
    fronts = [point(o) for o in empties if o.name.lower().startswith('track_') and o.name.lower().endswith('_front')]
    lamps = [point(o) for o in empties if o.name.lower().startswith('lamp')]
    block = {'exhaust': a.exhaust, 'unitsPerMetre': round(10 * scale, 3),
             'exhaustPoints': exhaust, 'trackPoints': tracks, 'trackFrontPoints': fronts}
    if lamps:
        block['lampPoints'] = lamps
    print('EFFECTS "effects": ' + json.dumps(block))
    names = tuple(n for n in a.also.split(',') if n)
    for o in sorted(sc.objects, key=lambda o: o.name):
        if names and o.name.startswith(names):
            print(f'POINT {o.name}: {json.dumps(point(o))}')


main()
