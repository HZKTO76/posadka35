"""Cycles macro of the actual P35M tyre after TYRE_CONTACT. Input from ReliefPose.py."""
import argparse
from pathlib import Path
import bpy
import numpy as np
from mathutils import Vector
from ArchView import build, finish


def shot(folder,tick,state,samples,section):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.render.engine='CYCLES'
    scene.cycles.samples=samples
    scene.cycles.seed=16
    scene.cycles.use_denoising=True
    scene.cycles.max_bounces=4
    scene.render.threads_mode='FIXED'
    scene.render.threads=2
    scene.render.resolution_percentage=100
    scene.render.resolution_x=720
    scene.render.resolution_y=420
    scene.view_settings.view_transform='AgX'
    scene.view_settings.look='AgX - Medium High Contrast'
    scene.world=bpy.data.worlds.new('Studio')
    scene.world.color=(.19,.22,.27)
    data=np.load(folder/f'{tick}-{state}.npz')
    rubber=finish('Rubber',(.028,.030,.035),.52,0.,2600.)
    bump=next(n for n in rubber.node_tree.nodes if n.type=='BUMP')
    bump.inputs['Distance'].default_value=.00006
    lip=finish('Edge',(.046,.043,.039),.8)
    cord=finish('Cord',(.275,.223,.158),.71)
    faces=data['faces']
    tag=data['tags'][faces].min(axis=1)
    materials=(tag==251).astype(int)+2*(tag==250)
    if section:
        mask = data['rings']
        # Isolate actual bead faces. No displacement or thickness modifier.
        ramp = [finish('Bevel',(.12,.37,.52),.51),finish('Turn',(.9,.035,.012),.5)]
        build('Bevels',data['points'],faces[mask],ramp,data['turn'][mask])
        for face in bpy.data.objects['Bevels'].data.polygons:
            face.use_smooth=False
        scene.world.color=(.024,.033,.043)
    else:
        build('R13',data['points'],faces,[rubber,lip,cord],materials)
    focus=Vector(data['target']*[.01,-.01,.01])
    cam=bpy.data.cameras.new('Macro')
    eye=bpy.data.objects.new('Macro',cam)
    scene.collection.objects.link(eye)
    scene.camera=eye
    cam.type='ORTHO'
    cam.ortho_scale=.022 if section else .048
    cam.clip_start=.001
    eye.location=focus+Vector((-.21,-.09,.10) if section else (.064,-.240,.018))
    eye.rotation_euler=(focus-eye.location).to_track_quat('-Z','Y').to_euler()
    if section:
        eye.rotation_euler.rotate_axis('Z',1.)
    for delta,watt,span,color in (
            ((-.22,-.048,.135),5.,.082,(.77,.88,1.)),
            ((.14,-.16,.27),4.,.16,(1.,.89,.72)),
            ((.03,-.035,-.18),2.5,.10,(.68,.79,1.))):
        block=bpy.data.lights.new('Softbox','AREA')
        block.energy,block.size,block.color=watt*(.09 if section else 1.),span,color
        lamp=bpy.data.objects.new('Softbox',block)
        scene.collection.objects.link(lamp)
        lamp.location=focus+Vector(delta)
        lamp.rotation_euler=(focus-lamp.location).to_track_quat('-Z','Y').to_euler()
    suffix='-section' if section else ''
    scene.render.filepath=str((folder/f'{tick}-{state}{suffix}.png').resolve())
    bpy.ops.render.render(write_still=True)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('samples', type=int)
    parser.add_argument('ticks', type=int, nargs='*', default=[60,22])
    parser.add_argument('--section',action='store_true')
    args=parser.parse_args()
    for tick in args.ticks:
        for state in ('before','after'):
            shot(args.folder,tick,state,args.samples,args.section)
