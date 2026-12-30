"""Render UE P35M inputs on a studio floor. Cycles 4.3, not an engine capture.

From unreal/ with ../tools/unreal on PYTHONPATH, after Stranded OUT
python3 -B Tests/RiverView.py Content/PosadkaData OUT/Bus.jpg OUT/bus.p35 OUT/hazards.p35
"""
import argparse
from math import pi, cos, sin
from pathlib import Path
import sys

import bpy

from preview import Reader, op, point


def render(data, output, meshes, eye=(970, 1080, 348), target=(0, 0, 136),
           lens=55., floor=0., samples=16, threads=4):
    """All dimensions in cm in the Unreal coordinate system, focal length in mm."""
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = 960, 540
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = 'JPEG'
    scene.render.image_settings.quality = 92
    scene.render.image_settings.color_mode = 'RGB'
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = threads
    scene.cycles.seed = 35
    scene.cycles.samples, scene.cycles.max_bounces = samples, 4
    scene.cycles.use_denoising = True
    scene.cycles.sample_clamp_indirect = 4.
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    scene.view_settings.exposure = -.45
    scene.world = bpy.data.worlds.new('Backdrop')
    scene.world.color = (.18, .215, .32)
    scene.camera = op('Camera', bpy.data.cameras.new('River'))
    scene.camera.data.sensor_fit = 'HORIZONTAL'
    scene.camera.data.clip_start = .01
    scene.camera.data.lens = lens

    def aim(obj, location):
        obj.location = location
        obj.rotation_euler = (point(target)-location).to_track_quat('-Z', 'Y').to_euler()

    aim(scene.camera, point(eye))
    reader = Reader(Path(data))
    objects = [reader.place(str(Path(f).resolve().with_suffix('')), (0., 0., 0.)) for f in meshes]

    # Curved floor behind the object, facing the camera at any elevation.
    along = point(target)-point(eye)
    along.z = 0.
    if along.length < .001:
        along.x = 1.
    along.normalize()
    side = along.copy()
    side.x, side.y = along.y, -along.x
    pivot = point((target[0], target[1], floor))
    scale = (point(eye)-point(target)).length/15.
    profile = [(-24., 0.)]
    for i in range(33):
        a = i*pi/64
        profile.append((8.+6.*sin(a), 6.-6.*cos(a)))
    profile.append((14., 25.))
    vertices, faces = [], []
    for i, (depth, height) in enumerate(profile):
        for width in (-32., 32.):
            p = pivot+(along*depth+side*width)*scale
            p.z += height*scale
            vertices.append(p)
        if i:
            j = i*2
            faces.append((j-2, j-1, j+1, j))
    floor_mesh = bpy.data.meshes.new('Sweep')
    floor_mesh.from_pydata(vertices, [], faces)
    for face in floor_mesh.polygons:
        face.use_smooth = True
    backdrop = op('Backdrop', floor_mesh)
    surface = bpy.data.materials.new('Studio floor')
    surface.use_nodes = True
    bsdf = surface.node_tree.nodes.get('Principled BSDF')
    bsdf.inputs['Base Color'].default_value = (.074, .089, .11, 1.)
    bsdf.inputs['Roughness'].default_value = .65
    backdrop.data.materials.append(surface)

    for xyz, w, h, power, color in [
            ((630, 50, 730), 530, 320, 2350, (1., .84, .66)),
            ((-470, 550, 270), 410, 300, 1400, (.64, .79, 1.)),
            ((-460, -530, 560), 740, 120, 3450, (.84, .91, 1.))]:
        light = bpy.data.lights.new('Softbox', 'AREA')
        light.shape = 'RECTANGLE'
        light.size, light.size_y = w*.01*scale, h*.01*scale
        light.color, light.energy = color, power*scale**2
        aim(op(light.name, light), point(target)+point(xyz)*scale)
    if output is None:
        return objects
    scene.render.filepath = str(Path(output).resolve())
    bpy.ops.render.render(write_still=True)


def sequence(data, output, frames, props, threads=4, samples=4):
    """Отдельные планы предметов из RiverFrames, 60 Гц в 12 кадров/с."""
    import csv
    from mathutils import Matrix
    from math import radians
    table = list(csv.DictReader(frames.open()))
    output.mkdir(parents=True, exist_ok=True)
    index = 0
    for page, names in [(16, ['locker', 'closed', 'bag']), (17, ['rail', 'ramp'])]:
        rows = [r for r in table if int(r['hz']) == 60 and int(r['page']) == page]
        assert len(rows) == (285 if page == 16 else 225)

        def view(row, key):
            return tuple(float(row[key+'_'+a]) for a in 'xyz')

        objects = render(data, None, [props/(n+'.p35') for n in names], eye=view(rows[0], 'eye'),
                         target=view(rows[0], 'aim'), samples=samples, threads=threads)
        scene = bpy.context.scene
        scene.render.resolution_x, scene.render.resolution_y = 576, 240
        scene.render.use_persistent_data = True
        camera = scene.camera

        def rotate(p, axis, angle):
            center = Matrix.Translation(point(p))
            return center @ Matrix.Rotation(radians(-angle), 4, axis) @ center.inverted()

        for row in rows[::5]:
            camera.location = point(view(row, 'eye'))
            camera.rotation_euler = (point(view(row, 'aim'))-camera.location).to_track_quat('-Z', 'Y').to_euler()
            camera.data.angle = radians(float(row['fov']))
            if page == 16:
                objects[1].matrix_world = rotate((31.6, -22.7, 91), 'Z', float(row['door']))
                objects[2].location = point((float(row['bag_x']), 0, float(row['bag_z'])))
                objects[2].hide_render = row['visible'] != '1'
            else:
                objects[1].matrix_world = rotate((0, 0, 96), 'Y', float(row['tilt']))
            scene.render.filepath = str((output/f'{index:04}.jpg').resolve())
            bpy.ops.render.render(write_still=True)
            index += 1
    assert index == 102


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('data', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('meshes', nargs='*', type=Path)
    parser.add_argument('--frames', type=Path)
    parser.add_argument('--props', type=Path)
    parser.add_argument('--eye', type=float, nargs=3, default=(970, 1080, 348))
    parser.add_argument('--target', type=float, nargs=3, default=(0, 0, 136))
    parser.add_argument('--lens', type=float, default=55.)
    parser.add_argument('--floor', type=float, default=0.)
    parser.add_argument('--samples', type=int, default=16)
    parser.add_argument('--threads', type=int, default=4)
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:])
    if args.frames:
        if not args.props:
            parser.error('--frames requires --props')
        sequence(args.data, args.output, args.frames, args.props, args.threads, args.samples)
    else:
        if not args.meshes:
            parser.error('P35M input required')
        del args.props, args.frames
        render(**vars(args))
