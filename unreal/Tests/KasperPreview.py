"""Blender preview for the independent UE P35H portrait. Run from unreal/."""
from pathlib import Path
import argparse
import json
import os
import sys
from tempfile import TemporaryDirectory
import shutil

import bpy
from mathutils import Vector, Matrix
sys.path.insert(0, str(Path('Tests').resolve()))
from PortraitPreview import digest, obj, aim, STUDIO, hero_preview

CENTRE = (.078, 0., 1.59)
VIEWS = {
    'front': ((1.186, .004, 1.637), CENTRE, 82, 640, 740),
    'angle': ((.949, .733, 1.624), CENTRE, 82, 640, 740),
    'side': ((.084, -1.15, 1.60), CENTRE, 82, 640, 740),
    'full': ((3.20, .87, .995), (.065, 0, .896), 57, 640, 880),
    'glasses': ((1.018, -.48, 1.468), CENTRE, 74, 640, 740),
    'closed': ((.583, .059, 1.673), (.145, .0, 1.641), 78, 680, 420),
    'wear': ((1.54, .095, 1.702), (.104, 0, 1.30), 49, 704, 854),
}


def _stage(source, dest):
    # Blender reads these files without writing to them.
    try:
        os.link(source.resolve(), dest)
    except OSError:
        shutil.copyfile(source, dest)


def run(args, lighting=None):
    src, out = args.data, args.out
    out.mkdir(parents=True, exist_ok=True)
    rig = src/'runtime/kasper.rig'
    report = dict(rig=digest(rig), maps={p.name: digest(p) for p in sorted((src/'kasper').glob('*.png'))},
                  samples=args.samples, seed=151, studio=STUDIO, blender=bpy.app.version_string, views={})
    # The existing mesh reader names its data source 'hero'. Feed it only
    # Kasper's files in a transient directory. The CAR1 flag enables the
    # glasses section, with its presentation offset removed below.
    with TemporaryDirectory(dir=out) as tmp:
        tmp = Path(tmp)
        for name in ('hero', 'runtime'):
            (tmp/name).mkdir()
        _stage(rig, tmp/'runtime/hero.rig')
        for p in (src/'kasper').glob('*.png'):
            _stage(p, tmp/'hero'/p.name)
        glasses = getattr(args, 'glasses_views', ('glasses',))
        for mode in ('neutral', 'closed', 'glasses'):
            views = [k for k in args.views if ('glasses' if k in glasses else
                                               'closed' if k == 'closed' else 'neutral') == mode]
            if not views:
                continue
            path = args.poses/('closed.bin' if mode == 'closed' else 'neutral.bin')
            pose = tmp/'pose.bin'
            data = path.read_bytes()
            if data[:4] != b'WALK':
                raise ValueError('Unrecognised pose')
            specs = mode == 'glasses'
            pose.write_bytes((b'CAR1' if specs else b'WALK')+data[4:])
            bpy.ops.wm.read_factory_settings(use_empty=True)
            scene = bpy.context.scene
            scene.render.engine = 'CYCLES'
            scene.cycles.samples = args.samples
            scene.cycles.use_denoising = False
            scene.cycles.seed = 151
            scene.render.resolution_percentage = 100
            scene.world = bpy.data.worlds.new('Studio')
            scene.world.color = (.105, .128, .16)
            pivot = Vector((.24, -.36, -.245) if specs else (0, 0, 0))
            hero_preview.place(tmp, pose, pivot, Matrix.Identity(3), (0, 0, 0, 0), obj)
            if getattr(args, 'tear_film', False):
                graph = bpy.data.objects['Eye'].data.materials[0].node_tree
                bsdf = graph.nodes['Principled BSDF']
                bsdf.inputs['IOR'].default_value = 1.336
                report['eye_ior'] = bsdf.inputs['IOR'].default_value
            for name in ('Glasses', 'Teeth'):
                part = bpy.data.objects.get(name)
                if part is None:
                    continue
                graph = part.data.materials[0].node_tree
                coords = graph.nodes.new('ShaderNodeTexCoord')
                split = graph.nodes.new('ShaderNodeSeparateXYZ')
                flip = graph.nodes.new('ShaderNodeMath')
                flip.operation = 'MULTIPLY'
                flip.inputs[1].default_value = -1.
                flip.use_clamp = True
                graph.links.new(coords.outputs['UV'], split.inputs[0])
                graph.links.new(split.outputs['X'], flip.inputs[0])
                graph.links.new(flip.outputs[0], graph.nodes.get('Principled BSDF').inputs['Metallic'])
            lamps = []
            for xyz, power, col, size in STUDIO:
                lamp = obj('Area', bpy.data.lights.new('lamp', type='AREA'))
                lamp.data.energy, lamp.data.size, lamp.data.color = power, size, col
                aim(lamp, Vector(CENTRE)+Vector(xyz), CENTRE)
                lamps.append(lamp)
            cam = obj('Camera', bpy.data.cameras.new('Camera'))
            scene.camera = cam
            for k in views:
                if lighting is not None:
                    ambient, areas = lighting[k]
                    scene.world.color = ambient
                    for lamp, (offset, watts, tint, size) in zip(lamps, areas, strict=True):
                        lamp.data.energy, lamp.data.color, lamp.data.size = watts, tint, size
                        aim(lamp, Vector(CENTRE)+Vector(offset), CENTRE)
                eye, at, lens, w, h = VIEWS[k]
                aim(cam, eye, at)
                cam.data.lens = lens
                scene.render.resolution_x, scene.render.resolution_y = w, h
                dest = out/(k+'.png')
                scene.render.filepath = str(dest.resolve())
                bpy.ops.render.render(write_still=True)
                report['views'][k] = dict(camera=VIEWS[k], pose_sha=digest(path), glasses=specs, image_sha=digest(dest))
    if lighting is not None:
        for k, entry in report['views'].items():
            entry['lighting'] = lighting[k]
    (out/'cameras.json').write_text(json.dumps(report, indent=2)+'\n')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=VIEWS, nargs='+', default=list(VIEWS))
    cli.add_argument('--samples', type=int, default=32)
    cli.add_argument('--tear-film', action='store_true', help='Use the current Kasper M_Eye finish')
    run(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
