"""MI61 spruce bark on P35M geometry in Blender Cycles, no UE.
From unreal/ after exporting the inputs for CanopyPreview.py --edge and the revised Near meshes:
blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/Spruce/Edge.txt --porches Saved/North/Porches/After --spruce-meshes Saved/Spruce/Near --spruce-bark Saved/SpruceBark/Near --width 720 --samples 32 --instances 165 --ev .45 --out Saved/SpruceBark/Views
python3 -B Tests/SpruceBarkViews.py Saved/SpruceBark/Views
Board assembly requires Pillow and DejaVu Sans. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import hashlib
import json
import math
from pathlib import Path


def remap(scene,source,old,new,manifest):
    """Verify shape identity, then change only the actual Limb UV and alpha channels."""
    import numpy as np
    manifest['bark_after']={}
    for name in ('nature_8','nature_9','nature_10'):
        path=new/(name+'.p35')
        sections=list(source(old/path.name))
        after=list(source(path))
        if len(sections)!=2 or len(after)!=2:raise ValueError(name)
        for mi,before,later in zip((61,62),sections,after):
            if before[1]!=mi or later[1]!=mi:raise ValueError('changed MI')
            for k in range(2,7):
                a,b=before[k],later[k]
                if mi==61 and k==4:a,b=a[:,1],b[:,1]
                if mi==61 and k==5:a,b=a[:,:3],b[:,:3]
                if not np.array_equal(a,b):raise ValueError('unexpected geometry change')
        _,_,_,_,uv,rgba,_=after[0]
        count=0
        for obj in scene.objects:
            if obj.type!='MESH' or obj.data.name.split('.')[0]!=name+'_0':continue
            mesh=obj.data
            n,extra=divmod(len(mesh.vertices),len(uv))
            if not n or extra:raise ValueError(name)
            count+=n
            idx=np.empty(len(mesh.loops),np.int32)
            mesh.loops.foreach_get('vertex_index',idx)
            points=uv[idx%len(uv)].copy()
            points[:,1]=1.-points[:,1]
            mesh.uv_layers['UV0'].data.foreach_set('uv',points.ravel())
            attr=mesh.color_attributes['Source'].data
            attr.foreach_set('color',np.tile(rgba.astype('f')/255.,(n,1)).ravel())
            mesh.update()
        if count!=manifest['meshes'][name]['instances']:raise ValueError('incomplete bark')
        manifest['bark_after'][name]=hashlib.sha256(path.read_bytes()).hexdigest()


def bark(material,origin):
    """Mirror SPRUCE_BARK using Blender UVs and OpenGL tangent normals from PNG."""
    tree=material.node_tree
    add,link=tree.nodes.new,tree.links.new
    bs=tree.nodes.get('Principled BSDF')
    def wire(dst,value):
        if isinstance(value,(int,float,tuple)):dst.default_value=value
        else:link(value,dst)
    def op(kind,mode,args,pin=0):
        node=add(kind)
        if mode:node.operation=mode
        for dst,x in zip(node.inputs,args):wire(dst,x)
        return node.outputs[pin]
    def scalar(mode,*args):return op('ShaderNodeMath',mode,args)
    def mul(a,b):return scalar('MULTIPLY',a,b)
    def mad(a,b,c):return scalar('MULTIPLY_ADD',a,b,c)
    def smooth(x,a=0.,b=1.):
        node=add('ShaderNodeMapRange')
        node.interpolation_type='SMOOTHSTEP'
        for dst,y in zip(node.inputs,(x,a,b,0.,1.)):wire(dst,y)
        return node.outputs[0]
    def dot(a,b):return op('ShaderNodeVectorMath','DOT_PRODUCT',(a,b),'Value')
    def vec(x,y,z=0.):return op('ShaderNodeCombineXYZ',None,(x,y,z))
    def channels(value):
        node=add('ShaderNodeSeparateXYZ')
        wire(node.inputs[0],value)
        return node.outputs[0],node.outputs[1]
    def mix(a,b,w=1.,mode='MIX'):
        node=add('ShaderNodeMixRGB')
        node.blend_type=mode
        for dst,y in zip(node.inputs,(w,a,b)):wire(dst,y)
        return node.outputs[0]
    def product(a,b):return mix(a,b,1.,'MULTIPLY')
    pos=add('ShaderNodeNewGeometry').outputs['Position']
    def ridge(x,y,z):
        offset=sum(i*j for i,j in zip(origin,(x,y,z)))
        p=scalar('FRACT',scalar('ADD',dot(pos,(-x,y,z)),offset))
        return smooth(mul(p,mad(p,-4.,4.)))
    # UE WorldCM to Blender metres with mirrored X. Work in source UV until sampling.
    rx,ry=ridge(.67,.91,.31),ridge(-1.3,.42,1.6)
    du,dv=mad(rx,.055,-.0275),mad(ry,.028,-.014)
    vc=add('ShaderNodeVertexColor')
    vc.layer_name='Source'
    width=vc.outputs['Alpha']
    stem=scalar('GREATER_THAN',width,.9)
    t,y=channels(add('ShaderNodeTexCoord').outputs['UV'])
    v=mad(y,-1.,1.)
    def uv(branch,trunk):
        u,vv=channels(mix(branch,trunk,stem))
        return vec(u,mad(vv,-1.,1.))
    first=uv(vec(mad(t,width,.16),v),vec(mad(t,1.5,du),scalar('ADD',v,dv)))
    second=uv(vec(mad(t,width,scalar('SUBTRACT',.16,width)),v),
              vec(mad(t,3.5,scalar('SUBTRACT',.37,du)),mad(v,2.67,scalar('SUBTRACT',.61,dv))))
    images={n.image.colorspace_settings.name:n.image for n in tree.nodes if n.type=='TEX_IMAGE'}
    def sample(key,coord):
        node=add('ShaderNodeTexImage')
        node.image=images[key]
        wire(node.inputs['Vector'],coord)
        return node.outputs['Color']
    a,b=sample('sRGB',first),sample('sRGB',second)
    n,m=sample('Non-Color',first),sample('Non-Color',second)
    join=smooth(t,.18,.82)
    detail=product(a,mix(b,(.79,.79,.79,1.),1.,'ADD'))
    color=mix(mix(a,b,join),detail,stem)
    light=dot(color,(.2126,.7152,.0722))
    groove=mad(smooth(light,.025,.18),-1.,1.)
    field=mad(rx,.61,mul(ry,.39))
    patch=smooth(mad(light,-.42,mad(groove,.24,field)),.39,.98)
    moss=mul(mul(stem,smooth(v,.10,.97)),patch)
    wetness=add('ShaderNodeValue').outputs[0]
    wet=mul(wetness,mad(groove,.14,mad(field,.17,.69)))
    shade=mix((.90,.88,.89,1.),(1.08,1.03,.94,1.),field)
    green=mix((1.,1.,1.,1.),(.61,.88,.44,1.),moss)
    gain=mul(mad(groove,-.11,1.),mad(wet,-.29,1.))
    base=product(product(color,vc.outputs['Color']),product(shade,green))
    wire(bs.inputs['Base Color'],product(base,gain))
    rough=bs.inputs['Roughness'].default_value-.10
    wire(bs.inputs['Roughness'],mad(wet,-.28,mad(moss,.06,mad(groove,.08,rough))))
    # Do not flip the green channel again. The PNG is OpenGL and V is flipped on import.
    scale=mad(wet,-.10,1.)
    def slope(r,s):
        x,y=mad(r,2.,-1.),mad(s,2.,-1.)
        branch=mad(join,scalar('SUBTRACT',y,x),x)
        delta=scalar('SUBTRACT',mad(y,.48,x),branch)
        return mul(scale,mad(stem,delta,branch))
    x,y=(slope(i,j) for i,j in zip(channels(n),channels(m)))
    nz=scalar('SQRT',scalar('MAXIMUM',.08,scalar('SUBTRACT',1.,mad(x,x,mul(y,y)))))
    normal=op('ShaderNodeVectorMath','NORMALIZE',(vec(x,y,nz),))
    encoded=mix(product(normal,(.5,.5,.5,1.)),(.5,.5,.5,1.),1.,'ADD')
    relief=add('ShaderNodeNormalMap')
    wire(relief.inputs['Color'],encoded)
    wire(bs.inputs['Normal'],relief.outputs[0])
    return wetness


def inspection(scene):
    import bpy
    lamp=bpy.data.lights.new('Inspection','AREA')
    lamp.energy=16.
    lamp.shape='DISK'
    lamp.size=.59
    fill=bpy.data.objects.new(lamp.name,lamp)
    scene.collection.objects.link(fill)
    return fill


def render(manifest,out,scene,obj,mats,source,old,new):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    foliage(mats[62],manifest['origin_m']).default_value=0.
    material=mats[61]
    for node in material.node_tree.nodes:
        if node.type=='NORMAL_MAP':node.inputs['Strength'].default_value=1.
    manifest['mi61']=dict(images={node.image.name:hashlib.sha256(Path(node.image.filepath).read_bytes()).hexdigest()
                                  for node in material.node_tree.nodes if node.type=='TEX_IMAGE'},
                          notes='Cycles approximation, original PNGs. MI62 dry. No UE, BC compression or wind.')
    fill=inspection(scene)
    cameras={
        'foot':([30.4032,-13.6768,1.35],[30.33,-12.84,1.18],26.),
        'limbs':([30.4032,-13.6768,1.86],[30.33,-12.84,2.12],28.),
        'join':([29.5333,-13.3,1.3],[30.43,-12.97,1.52],61.),
    }
    manifest['inspection']=dict(size_m=fill.data.size,watts=fill.data.energy)
    manifest['fixed'].update({k:v['after'] for k,v in manifest.pop('trees').items()})
    manifest['states']={'Before':None,'Dry':0.,'Wet':1.}
    for state,w in manifest['states'].items():
        if state=='Dry':
            remap(scene,source,old,new,manifest)
            wetness=bark(mats[61],manifest['origin_m'])
        if w is not None:wetness.default_value=w
        for name,(eye,target,lens) in cameras.items():
            obj.location=eye
            obj.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
            obj.data.lens=lens
            fill.location=Vector(eye)+obj.rotation_euler.to_quaternion()@Vector((.36,.15,0.))
            fill.rotation_euler=(Vector(target)-fill.location).to_track_quat('-Z','Y').to_euler()
            manifest['views'][name]=dict(eye=eye,target=target,lens_mm=lens,fill=list(fill.location))
            scene.render.filepath=str(out/(state+'_'+name+'.jpg'))
            bpy.ops.render.render(write_still=True)


def board(folder):
    from SpruceLight import draw_board
    data=json.loads((folder/'manifest.json').read_bytes())
    captions={
        'foot':'01    Комель    /    Углубления коры у земли',
        'limbs':'02    Нижние ветви    /    Под кроной',
        'join':'03    Основание сучка    /    Стык со стволом',
    }
    titles={'Before':'ДО     /     Исходная кора',
            'Dry':'ПОСЛЕ     /     Сухая кора',
            'Wet':'ПОСЛЕ     /     Мокрая кора'}
    if (data['states']!={'Before':None,'Dry':0.,'Wet':1.} or len(data['fixed'])!=6
            or list(data['views'])!=list(captions) or len(data['mi61']['images'])!=2
            or set(data['bark_after'])!={'nature_8','nature_9','nature_10'}
            or any(data['meshes'][name]['sha256']==h for name,h in data['bark_after'].items())):
        raise ValueError('expected three MI61 states on revised bark meshes')
    draw_board(folder,data,titles,captions,'Кора ели №85','Bark.jpg',
               'MI61    /    После переработки показаны значения RoadWetness 0 и 1. Хвоя сухая во всех кадрах.',
               'P35M    /    Одинаковые камеры, геометрия и свет. Под кроной включена мягкая подсветка.',
               'BC-сжатия')


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    board(parser.parse_args().folder)
