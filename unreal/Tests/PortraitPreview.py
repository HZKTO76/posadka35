"""Blender 4.3 Cycles. Actual P35H vertices, pose and normals from Hero.cpp.
Run from unreal/, see Docs/Handoff/Portrait.md. No photographs are read.
"""
import argparse
import hashlib
import json
from pathlib import Path
import sys

import bpy
from mathutils import Matrix,Vector

sys.path.insert(0,str(Path('../tools/unreal').resolve()))
import hero_preview

# Rig axes are (X,Y,Z) in metres. hero_preview converts to (Z,X,Y).
HEAD=(.092,.006,1.595)
VIEWS={
    'front':('idle',(.88,.006,1.614),HEAD,85,576,704),
    'angle':('idle',(.696,.513,1.614),HEAD,85,576,704),
    'side':('idle',(.092,-.782,1.614),HEAD,85,576,704),
    'full':('idle',(3.59,1.18,.996),(.03,.01,.865),60,576,704),
    'driver':('car',(.33,.14,1.18),(-.24,.36,1.16),35.327,896,504),
    'fold':('idle',(.327,.234,1.609),(.172,.023,1.598),113,684,490),
    'other':('idle',(.365,-.208,1.61),(.174,-.007,1.599),112,684,490),
    'open':('idle',(.381,-.034,1.63),(.16,-.02,1.643),117,684,412),
    'closed':('blink',(.35,.051,1.61),(.142,.058,1.65),118,684,412),
    'temple':('idle',(.305,.384,1.652),(.097,.08,1.671),117,684,490),
    'fringe':('idle',(.594,-.177,1.797),(.123,0,1.71),100,684,490),
}
STUDIO=[((1.1,-.81,1.),33,(1.,.86,.73),1.05),((1.1,.98,.24),14,(.73,.84,1.),1.3),
        ((-.77,.47,.68),32,(1.,.84,.67),.76)]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def obj(name,data):
    o=bpy.data.objects.new(name,data)
    bpy.context.scene.collection.objects.link(o)
    return o


def aim(o,location,at):
    o.location=location
    o.rotation_euler=(Vector(at)-o.location).to_track_quat('-Z','Y').to_euler()


def render(opt):
    opt.out.mkdir(parents=True,exist_ok=True)
    data=dict(blender=bpy.app.version_string,engine='CYCLES',samples=opt.samples,seed=160,
              studio=STUDIO,views={},rig=digest(opt.data/'runtime/hero.rig'),
              gait=digest(opt.data/'runtime/hero.gait'),
              maps={p.name:digest(p) for p in sorted((opt.data/'hero').glob('*.png'))})
    for pose in dict.fromkeys(VIEWS[k][0] for k in opt.views):
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene=bpy.context.scene
        scene.render.engine='CYCLES'
        scene.cycles.samples=opt.samples
        scene.cycles.use_denoising=opt.two_keys
        if opt.two_keys:
            scene.render.threads_mode='FIXED'
            scene.render.threads=2
        scene.cycles.seed=160
        scene.render.resolution_percentage=100
        scene.world=bpy.data.worlds.new('Studio')
        scene.world.color=(.105,.128,.16)
        file=opt.poses/(pose+'.bin')
        hero_preview.place(opt.data,file,Vector((0,0,0)),Matrix.Identity(3),(0,0,0,0),obj)
        if opt.two_keys and opt.data.name=='Utyug':
            body=bpy.data.objects['Body'].data
            tint=body.color_attributes['Tint']
            import numpy as np
            rgba=np.empty((len(body.vertices),4),dtype='f4')
            tint.data.foreach_get('color',rgba.ravel())
            mask=rgba[:,1]==1.
            print("G=255 body vertices",mask.sum(),flush=True)
            assert mask.any()
            rgba[mask,0]=174/255.
            rgba[:,1]=mask
            tint.data.foreach_set('color',rgba.ravel())
            mat=body.materials[0]
            nodes=mat.node_tree.nodes
            link=mat.node_tree.links.new
            bsdf=nodes.get('Principled BSDF')
            color=bsdf.inputs['Base Color']
            tex=color.links[0].from_socket
            hue=nodes.new('ShaderNodeMixRGB')
            hue.blend_type='MULTIPLY'
            channels=next(n for n in nodes if n.bl_idname=='ShaderNodeSeparateColor')
            link(channels.outputs[1],hue.inputs[0])
            link(tex,hue.inputs[1])
            hue.inputs[2].default_value=(.40,2.65,4.60,1)
            link(hue.outputs[0],color)
        if opt.two_keys:
            assert 'Glasses' not in bpy.data.objects
        target=HEAD if pose!='car' else (-.24,.36,1.16)
        for xyz,pwr,col,size in STUDIO:
            a=obj('Softbox',bpy.data.lights.new('area',type='AREA'))
            a.data.energy=pwr
            a.data.size=size
            a.data.color=col
            aim(a,Vector(target)+Vector(xyz),target)
        cam=obj('Camera',bpy.data.cameras.new('Camera'))
        scene.camera=cam
        for name in opt.views:
            key,eye,at,lens,w,h=VIEWS[name]
            if key!=pose:continue
            aim(cam,eye,at)
            cam.data.lens=lens
            scene.render.resolution_x,scene.render.resolution_y=w,h
            dest=opt.out/(name+'.png')
            scene.render.filepath=str(dest.resolve())
            bpy.ops.render.render(write_still=True)
            data['views'][name]=dict(pose=pose,eye=eye,target=at,lens=lens,width=w,height=h,
                                     pose_sha=digest(file),image_sha=digest(dest))
    (opt.out/'cameras.json').write_text(json.dumps(data,indent=2)+'\n')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for k in ('data','poses','out'):cli.add_argument(k,type=Path)
    cli.add_argument('--views',nargs='+',choices=VIEWS,default=['fold','other','open','closed','angle'])
    cli.add_argument('--two-keys',action='store_true')
    cli.add_argument('--samples',type=int,default=48)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
