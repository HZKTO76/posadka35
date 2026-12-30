"""Walk-up plate framing study. Run in unreal/ with bpy 4.3 and project exports.

c++ -std=c++20 -O2 Tests/ReunionLookFrame.cpp -o OUT/ReunionLookFrame
python Tests/StoryFrameView.py render OUT --data Content/PosadkaData --car BAKED/3
python Tests/StoryFrameView.py sheet OUT

The overview uses C++ WALK exports at rest, before Beat 0 starts moving.
The two eye shots use the same Walker pivot and horizontal FOV. No game HUD.
"""
import argparse
import json
from math import atan2, cos, degrees, hypot, radians, sin
from pathlib import Path
import subprocess
import sys

# Vehicle-local UE centimetres. Actor locations are capsule centres.
LEAD = (-545., -45., 89.)
DRIVER = (-264., 98., 89.)
TARGET = (-194., 0., 70.)
EYE = (*LEAD[:2], LEAD[2] + 76.)
YAW = atan2(TARGET[1]-EYE[1], TARGET[0]-EYE[0])
PITCH = atan2(TARGET[2]-EYE[2], hypot(TARGET[0]-EYE[0], TARGET[1]-EYE[1]))
WIDTH, HEIGHT, GAP, WIDE = 832, 468, 16, 700
VIEWS = ('overview', 'high', 'aligned')


def render(args):
    import bpy
    from bpy_extras.object_utils import world_to_camera_view
    from mathutils import Vector
    from DuoPoseView import Source, studio
    from RoofSlideView import Reader, laminate, point, setup

    src, car, out = args.data.resolve(), args.car.resolve(), args.out.resolve()
    info = json.loads((car/'lineup.json').read_text(encoding='utf8'))
    if info['variant'] != 3 or info['source'] != 3 or len(info['hubs']) != 4:
        raise ValueError('Expected stock torp export')
    scene = setup(args.samples, 1)
    scene.render.threads = args.threads
    scene.render.resolution_percentage = args.percent
    for obj in scene.objects:
        if obj.type == 'LIGHT':
            obj.location.x -= 1.5
            if obj.location.z < 1.:
                obj.data.energy *= .23
            elif obj.location.z < 1.5:
                obj.location.z += 1.4
            obj.rotation_euler = (Vector((-2., 0., .86))-obj.location).to_track_quat('-Z','Y').to_euler()

    # Extend the review floor into an unbroken studio backdrop.
    floor = next(obj for obj in scene.objects if obj.type == 'MESH')
    curve = [(-20., 0.)]
    for i in range(33):
        a = radians(90.*i/32.)
        curve.append((5.+3.*sin(a), 3.-3.*cos(a)))
    curve.append((8., 12.))
    mesh = bpy.data.meshes.new('Sweep')
    mesh.from_pydata([(x,y,z) for x,z in curve for y in (-24.,24.)], [],
                     [(i,i+2,i+3,i+1) for i in range(0, 2*len(curve)-2, 2)])
    for face in mesh.polygons:
        face.use_smooth = True
    mesh.materials.append(floor.data.materials[0])
    floor.data = mesh

    reader = Reader(src)
    for i in range(15):
        reader.place(str(car/f'torp_{i}'), (0., 0., 0.))
    for tag, centre in zip(('fl', 'fr', 'rl', 'rr'), info['hubs']):
        reader.place('torp_wheel_'+tag, point(centre))
    if 2 in reader.materials and reader.rows[2]['type'] == 'Glass':
        laminate(reader.materials[2], reader.rows[2]['opacity'])

    # Skinning, eye matrices and ground alignment all come from the game C++.
    for idx, (name, centre, angle) in enumerate((('hero', LEAD, YAW), ('utug', DRIVER, radians(-32)))):
        pose = out/(name+'.bin')
        run = [args.pose or out/'ReunionLookFrame', src, src, pose, str(idx), '0', '1', '0']
        subprocess.run(run, check=True)
        studio.actor(Source(src, name), pose, name)
        for obj in scene.objects:
            if obj.name.startswith(name+'_'):
                obj.location = point((*centre[:2], centre[2]-89.))
                obj.rotation_euler.z = -angle

    cam = scene.camera
    cam.data.sensor_fit = 'HORIZONTAL'
    report = dict(source='P35M, P35H, C++ WALK, Cycles', blender=bpy.app.version_string,
                  samples=args.samples, target_cm=TARGET, hero_cm=LEAD, utug_cm=DRIVER,
                  hero_yaw_deg=degrees(YAW), utug_yaw_deg=-32., views={})
    for key in VIEWS:
        wide = key == 'overview'
        scene.render.resolution_x = WIDTH*2+GAP if wide else WIDTH
        scene.render.resolution_y = WIDE if wide else HEIGHT
        if wide:
            origin = (-798., -740., 479.)
            aim = (-217., 0., 35.)
            fov = 52.
        else:
            origin = EYE
            pitch = PITCH + radians(12 if key == 'high' else 0)
            aim = tuple(v+350.*d for v, d in zip(origin, (cos(pitch)*cos(YAW),
                                                           cos(pitch)*sin(YAW), sin(pitch))))
            fov = 86.
        # Walker hides the lead mesh at eye level. The driver stays visible.
        for obj in scene.objects:
            if obj.name.startswith('hero_'):
                obj.hide_render = not wide
                obj.hide_viewport = not wide
        studio.aim(cam, point(origin), point(aim))
        cam.data.angle = radians(fov)
        bpy.context.view_layer.update()
        p = world_to_camera_view(scene, cam, point(TARGET))
        if key == 'aligned' and (abs(p.x-.5) > 1.e-5 or abs(p.y-.5) > 1.e-5):
            raise ValueError('Plate centre drifted')
        if not wide:
            graph = bpy.context.evaluated_depsgraph_get()
            for y,z in ((0,70),(-23,66),(-23,74),(23,66),(23,74)):
                sample = point((TARGET[0],y,z))
                hit = scene.ray_cast(graph, cam.location, (sample-cam.location).normalized())
                if not hit[0] or (hit[1]-sample).length > .01:
                    raise ValueError(f'Plate occluded in {key}, first hit {hit[1]} {hit[4]}')
        report['views'][key] = dict(origin_cm=origin, aim_cm=aim, h_fov=fov,
                                    target_uv=[p.x,1.-p.y])
        if not wide:
            report['views'][key].update(pitch_deg=degrees(pitch), visible_plate_rays=5)
        scene.render.filepath = str(out/(key+'.png'))
        bpy.ops.render.render(write_still=True)
    (out/'StoryFrame.json').write_text(json.dumps(report, indent=2)+'\n', encoding='utf8')


def sheet(out):
    from PIL import Image, ImageDraw, ImageFont

    # Registration ticks are printed only on the sheet. The original PNGs
    # have no overlays. Both bottom views are shown at their native size.
    pad, top, caption = 24, 104, 56
    w, h = 2*WIDTH+GAP, WIDE+HEIGHT+2*caption+top+pad
    page = Image.new('RGB', (2*pad+w, h), '#101821')
    draw = ImageDraw.Draw(page)
    white, soft, green = '#eff7ff', '#bacad8', '#8de4c9'

    def label(x, y, text, size, color=white, bold=False, anchor='lm'):
        path = 'DejaVuSans'+('-Bold' if bold else '')+'.ttf'
        draw.text((x, y), text, font=ImageFont.truetype(path,size), fill=color, anchor=anchor)

    label(pad, 33, 'Два ключа   /   Номер Читырки', 36, bold=True)
    label(pad+w, 34, 'BLENDER 4.3 CYCLES    /    ВНЕ UE', 21, green, True, 'rm')
    label(pad, 76, 'Постановка по геометрии P35M и позам P35H из C++     •     Царёв снимает, Утюг стоит у правого фонаря', 22, soft)
    for i, key in enumerate(VIEWS):
        source = Image.open(out/(key+'.png')).convert('RGB')
        if source.size != ((w,WIDE) if i == 0 else (WIDTH,HEIGHT)):
            raise ValueError('Render all views at 100% before making the sheet')
        x = pad + (WIDTH+GAP if i == 2 else 0)
        y = top if i == 0 else top+WIDE+caption
        page.paste(source, (x,y))
        if i:
            cx, cy = x+WIDTH//2, y+HEIGHT//2
            for dx, dy in ((1,0),(-1,0),(0,1),(0,-1)):
                line = (cx+dx*6, cy+dy*6, cx+dx*15, cy+dy*15)
                draw.line(line, fill='#102333', width=5)
                draw.line(line, fill=green, width=2)
    label(pad, top+WIDE+27, 'На 12° выше номера', 25, bold=True)
    label(pad+WIDTH+GAP, top+WIDE+27, 'Центр номера', 25, green, True)
    label(pad, h-pad-caption/2+8, 'Одна точка съёмки     /     Высота глаз 1,65 м     /     Угол обзора 86°     /     Крестик отмечает центр кадра только на этом листе', 20, soft)
    page.save(out/'StoryFrame.jpg', quality=95, subsampling=0)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('action', choices=('render','sheet'))
    cli.add_argument('out', type=Path)
    cli.add_argument('--data', type=Path, default=Path('Content/PosadkaData'))
    cli.add_argument('--car', type=Path)
    cli.add_argument('--pose', type=Path)
    cli.add_argument('--threads', type=int, default=3)
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--percent', type=int, default=100)
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if options.action == 'render':
        if not options.car:
            cli.error('render requires --car BAKED/3')
        options.out.mkdir(parents=True, exist_ok=True)
        render(options)
    else:
        sheet(options.out)
