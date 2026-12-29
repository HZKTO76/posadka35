"""From unreal/ with Blender 4.3 or bpy. Render the world-space C++ pair.
blender -b -P Tests/CarryView.py -- Saved/Data Saved/Poses Saved/Frames
"""
import argparse
import json
import math
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from KasperPreview import _stage
from PortraitPreview import aim, digest, hero_preview, obj

# Blender metres. hero_preview converts UE (X,Y,Z) to (X,-Y,Z) once.
# Both characters are already in world space in the pose files.
VIEWS = {
    'front': ((5.10, -.19, 1.47), (.14, -.19, .88), 76, 1024, 1024),
    'angle': ((4.30, -3.15, 2.24), (.14, -.125, .85), 77, 1024, 1024),
    'cinema': ((2.70, -2.46, 2.54), (.31, .11, 1.29), 48, 1434, 600),
    'faces': ((2.26, -1.55, 2.32), (.265, .255, 1.52), 76, 1434, 600),
}
LIGHTS = [
    ((2.15, 1.55, 3.40), 167, (1., .86, .73), 1.90),
    ((2.75, -2.35, 1.78), 82, (.76, .86, 1.), 2.60),
    ((-1.52, -.90, 2.85), 135, (1., .86, .67), 1.40),
]
ASSETS = ('body', 'body_n', 'face', 'face_n', 'face_r')
ACTORS = ('utug', 'kasper')


def studio():
    scene = bpy.context.scene
    scene.world = bpy.data.worlds.new('Studio')
    scene.world.color = (.10, .125, .17)
    for xyz, power, tint, size in LIGHTS:
        lamp = obj('Softbox', bpy.data.lights.new('area', type='AREA'))
        lamp.data.energy, lamp.data.color, lamp.data.size = power, tint, size
        aim(lamp, xyz, (.10, -.10, 1.23))

    # Continuous sweep for an unbroken background and foot contact shadows.
    profile = [(9, 0)]
    for i in range(33):
        theta = math.pi*i/64
        profile.append((-1.5-1.25*math.sin(theta), 1.25*(1-math.cos(theta))))
    profile.append((-2.75, 7))
    mesh = bpy.data.meshes.new('Sweep')
    mesh.from_pydata([(x, y, z) for x, z in profile for y in (-10, 10)], [],
                     [(i, i+1, i+3, i+2) for i in range(0, 2*len(profile)-2, 2)])
    for face in mesh.polygons:
        face.use_smooth = True
    mat = bpy.data.materials.new('Slate')
    mat.diffuse_color = (.185, .236, .295, 1.)
    mat.roughness = .90
    mesh.materials.append(mat)
    obj('Backdrop', mesh)
    scene.camera = obj('Camera', bpy.data.cameras.new('Camera'))


def actor(folder, pose, name):
    with pose.open('rb') as f:
        if f.read(4) != b'WALK':
            raise ValueError('Expected world-space P35H stream in '+str(pose))

    def part(layer, mesh):
        if name == 'kasper':
            # Match Tests/KasperPreview.py for the tear film and chain.
            graph = mesh.materials[0].node_tree
            bsdf = graph.nodes['Principled BSDF']
            if layer == 'Eye':
                bsdf.inputs['IOR'].default_value = 1.336
            if layer == 'Teeth':
                coords = graph.nodes.new('ShaderNodeTexCoord')
                split = graph.nodes.new('ShaderNodeSeparateXYZ')
                flip = graph.nodes.new('ShaderNodeMath')
                flip.operation = 'MULTIPLY'
                flip.inputs[1].default_value = -1.
                flip.use_clamp = True
                graph.links.new(coords.outputs['UV'], split.inputs[0])
                graph.links.new(split.outputs['X'], flip.inputs[0])
                graph.links.new(flip.outputs[0], bsdf.inputs['Metallic'])
        return obj(name+'_'+layer, mesh)

    hero_preview.place(folder, pose, Vector((0, 0, 0)), Matrix.Identity(3), (0, 0, 0, 0), part)


def frame_bounds(scene, key):
    # Project the rendered layers only. The close-up frames the heads.
    bpy.context.view_layer.update()
    cam = scene.camera
    w, h = scene.render.resolution_x, scene.render.resolution_y
    projection = cam.calc_matrix_camera(bpy.context.evaluated_depsgraph_get(), x=w, y=h)
    result = {}
    for name in ACTORS:
        lo, hi = np.full(2, np.inf), np.full(2, -np.inf)
        for part in scene.objects:
            if not part.name.startswith(name+'_') or (key == 'faces' and part.name.endswith('_Body')):
                continue
            matrix = np.asarray(projection @ cam.matrix_world.inverted() @ part.matrix_world)
            xyz = np.empty(len(part.data.vertices)*3, dtype=np.float32)
            part.data.vertices.foreach_get('co', xyz)
            clip = xyz.reshape(-1, 3) @ matrix[:, :3].T + matrix[:, 3]
            if np.any(clip[:, 3] <= 0.) or not np.isfinite(clip).all():
                raise ValueError('Invalid camera projection for '+part.name)
            uv = .5 + clip[:, :2]/clip[:, 3:] * [.5, -.5]
            lo = np.minimum(lo, uv.min(axis=0))
            hi = np.maximum(hi, uv.max(axis=0))
        # The cinematic cut intentionally crops both characters below the waist.
        if (np.any(lo < .02) or hi[0] > .98 or np.any(hi <= lo)
                or (key != 'cinema' and hi[1] > .98)):
            raise ValueError(f'Check framing of {name} at {lo} .. {hi}')
        result[name] = [*lo, *hi]
    return result


def stage_camera(key):
    eye, at, lens, w, h = VIEWS[key]

    def ue(v):
        return [round(d*scale, 4) for d, scale in zip(v, (100, -100, 100))]

    return dict(eye_cm=ue(eye), aim_cm=ue(at), aspect=w/h,
                horizontal_fov_deg=math.degrees(2*math.atan(18/lens)))


def render(args):
    args.out.mkdir(parents=True, exist_ok=True)
    report = dict(blender=bpy.app.version_string, engine='CYCLES', samples=args.samples,
                  seed=151, lights=LIGHTS, views={key: VIEWS[key] for key in args.views},
                  stage={key: stage_camera(key) for key in args.views},
                  scale=args.scale, rigs={}, maps={}, poses={}, frames={}, bounds_uv={})
    with TemporaryDirectory(dir=args.out) as temp:
        for name in ACTORS:
            folder = Path(temp)/name
            (folder/'runtime').mkdir(parents=True)
            (folder/'hero').mkdir()
            rig = args.data/'runtime'/(name+'.rig')
            _stage(rig, folder/'runtime/hero.rig')
            report['rigs'][name] = digest(rig)
            for atlas in ASSETS:
                path = args.data/name/(atlas+'.png')
                _stage(path, folder/'hero'/path.name)
                report['maps'][name+'/'+path.name] = digest(path)
        for state in args.states:
            # Kasper stands outside the close-up before the lift.
            views = [k for k in args.views if k != 'faces' or state == 'after']
            if not views:
                continue
            bpy.ops.wm.read_factory_settings(use_empty=True)
            scene = bpy.context.scene
            scene.render.engine = 'CYCLES'
            scene.cycles.samples = args.samples
            scene.cycles.use_denoising = True
            scene.cycles.seed = report['seed']
            scene.render.resolution_percentage = args.scale
            scene.render.image_settings.file_format = 'PNG'
            scene.render.image_settings.color_mode = 'RGB'
            studio()
            for name in ACTORS:
                pose = args.poses/(state+'-'+name+'.bin')
                actor(Path(temp)/name, pose, name)
                report['poses'][pose.name] = digest(pose)
            for key in views:
                eye, at, lens, width, height = VIEWS[key]
                aim(scene.camera, eye, at)
                scene.camera.data.lens = lens
                scene.render.resolution_x, scene.render.resolution_y = width, height
                dest = args.out/(state+'-'+key+'.png')
                report['bounds_uv'][dest.name] = frame_bounds(scene, key)
                scene.render.filepath = str(dest.resolve())
                bpy.ops.render.render(write_still=True)
                report['frames'][dest.name] = digest(dest)
    if not report['frames']:
        raise ValueError('The close-up is only available after the lift')
    (args.out/'cameras.json').write_text(json.dumps(report, indent=2)+'\n')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=VIEWS, nargs='+', default=list(VIEWS))
    cli.add_argument('--states', choices=('before', 'after'), nargs='+', default=['before', 'after'])
    cli.add_argument('--samples', type=int, default=16)
    cli.add_argument('--scale', type=int, default=100)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
