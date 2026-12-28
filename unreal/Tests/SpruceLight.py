"""MI62 backlight comparison on P35M geometry, final six placements.
From unreal/ after exporting the inputs for CanopyPreview.py --edge:
blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/Spruce/Edge.txt --porches Saved/North/Porches/After --spruce-light --width 720 --samples 48 --instances 165 --ev 1.45 --out Saved/Spruce/Light
python3 -B Tests/SpruceLight.py Saved/Spruce/Light
Board assembly needs Pillow and DejaVu Sans.
Cycles approximates the UE material with a Principled BSDF plus a tinted translucent lobe.
The old masked Default Lit material has one static reference for both weather states.
No wind, texture compression, or changes to the road, sky or surrounding materials.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import json
import hashlib
import math

TRANSMISSION=(.31,.45,.25)


def foliage(material,origin):
    """Mirror SPRUCE_TINT per shading point. CanopyPreview flips Blender X and UV V."""
    tree=material.node_tree
    add,link=tree.nodes.new,tree.links.new
    bs=tree.nodes.get('Principled BSDF')
    wetness=add('ShaderNodeValue').outputs[0]
    def wire(dst,value):
        if isinstance(value,(int,float,tuple)):dst.default_value=value
        else:link(value,dst)
    def scalar(op,*args):
        node=add('ShaderNodeMath')
        node.operation=op
        for pin,x in zip(node.inputs,args):wire(pin,x)
        return node.outputs[0]
    def color(a,b,w=1.,mode='MULTIPLY'):
        node=add('ShaderNodeMixRGB')
        node.blend_type=mode
        for pin,x in zip(node.inputs,(w,a,b)):wire(pin,x)
        return node.outputs[0]
    pos=add('ShaderNodeNewGeometry').outputs['Position']
    def band(x,y,z):
        d=add('ShaderNodeVectorMath')
        d.operation='DOT_PRODUCT'
        wire(d.inputs[0],pos)
        wire(d.inputs[1],(-x,y,z))
        offset=sum(i*j for i,j in zip(origin,(x,y,z)))
        f=scalar('FRACT',scalar('ADD',d.outputs['Value'],offset))
        return scalar('MULTIPLY',f,scalar('MULTIPLY_ADD',f,-4.,4.))
    warm=scalar('ADD',scalar('MULTIPLY',.55,band(.046,-.025,0.)),
                      scalar('MULTIPLY',.45,band(0.,.037,.062)))
    uv=add('ShaderNodeSeparateXYZ')
    wire(uv.inputs[0],add('ShaderNodeTexCoord').outputs['UV'])
    tip=uv.outputs['Y']
    wet=scalar('MULTIPLY',wetness,scalar('MULTIPLY_ADD',tip,.38,.62))
    tint=color((.87,.96,1.05,1.),(1.08,1.06,.92,1.),warm,'MIX')
    gain=scalar('MULTIPLY',scalar('MULTIPLY_ADD',tip,.15,.92),scalar('MULTIPLY_ADD',wet,-.18,1.))
    pigment=bs.inputs['Base Color'].links[0].from_socket
    albedo=color(color(pigment,tint),gain)
    wire(bs.inputs['Base Color'],albedo)
    rough=scalar('MULTIPLY_ADD',wet,-.31,.83*bs.inputs['Roughness'].default_value)
    # For the current MI62 roughness of 1 and UV within [0,1] the full range is [.46,.83].
    wire(bs.inputs['Roughness'],scalar('MULTIPLY_ADD',tip,-.06,rough))
    # Preserve the original binary gate for both reflective and transmitted components.
    mask=bs.inputs['Alpha'].links[0]
    gate=mask.from_socket
    tree.links.remove(mask)
    bs.inputs['Alpha'].default_value=1.
    light=add('ShaderNodeBsdfTranslucent')
    wire(light.inputs['Color'],color(albedo,(*TRANSMISSION,1.)))
    both=add('ShaderNodeAddShader')
    wire(both.inputs[0],bs.outputs[0])
    wire(both.inputs[1],light.outputs[0])
    cut=add('ShaderNodeMixShader')
    wire(cut.inputs[0],gate)
    wire(cut.inputs[1],add('ShaderNodeBsdfTransparent').outputs[0])
    wire(cut.inputs[2],both.outputs[0])
    wire(tree.nodes.get('Material Output').inputs['Surface'],cut.outputs[0])
    return wetness


def render(manifest,out,scene,obj,material,row,sun,sky,bg):
    import bpy
    from mathutils import Vector
    if row['roughness']!=1. or row['opacity']!=1. or row['type']!='Cutout':
        raise ValueError('check original MI62')
    cameras={
        'yard':([-12.,4.,2.],[-5.84,-.85,5.7],25.),
        'crown':([30.23,-9.79,7.1],[31.47,-11.99,9.0],68.),
        'glint':([27.27,-12.01,3.1],[29.03,-13.81,5.],68.),
    }
    scene.view_settings.look='AgX - Medium Low Contrast'
    manifest['color_transform']='AgX Medium Low Contrast'
    manifest['sun']=[-1.,.1,-.8]
    sun.rotation_euler=Vector(manifest['sun']).to_track_quat('-Z','Y').to_euler()
    sun.data.energy=5.
    sky.sun_rotation=math.radians(264.29)
    bg.inputs[1].default_value=.40
    manifest['sun_strength']=sun.data.energy
    manifest['sky']='Nishita 39 degrees, rotation 264.29, strength 0.40'
    manifest['fixed'].update({k:v['after'] for k,v in manifest.pop('trees').items()})
    manifest['mi62']=dict(transmission_rgb=TRANSMISSION,roughness=row['roughness'],
                          texture_sha256=hashlib.sha256((Path('Content/PosadkaData/textures')/(row['base']+'.png')).read_bytes()).hexdigest(),
                          notes='Cycles approximation, no UE, wind or BC7. Only MI62 varies.')
    manifest['states']={'Before':None,'Dry':0.,'Wet':1.}
    for state,w in manifest['states'].items():
        if state=='Dry':wetness=foliage(material,manifest['origin_m'])
        if w is not None:wetness.default_value=w
        for name,(eye,target,lens) in cameras.items():
            obj.location=eye
            obj.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
            obj.data.lens=lens
            manifest['views'][name]=dict(eye=eye,target=target,lens_mm=lens)
            scene.render.filepath=str(out/(state+'_'+name+'.jpg'))
            bpy.ops.render.render(write_still=True)


def board(folder):
    data=json.loads((folder/'manifest.json').read_bytes())
    captions={
        'yard':'01    Ели у домов    /    Вид из двора',
        'crown':'02    Середина кроны    /    Ель №85 на просвет',
        'glint':'03    Нижние ветви    /    Блик на мокрой хвое',
    }
    titles={'Before':'ДО     /     Default Lit',
            'Dry':'ПОСЛЕ     /     Сухая хвоя',
            'Wet':'ПОСЛЕ     /     Мокрая хвоя'}
    if (data['states']!={'Before':None,'Dry':0.,'Wet':1.} or len(data['fixed'])!=6
            or list(data['views'])!=list(captions) or data['mi62_clip']!=.33
            or tuple(data['mi62']['transmission_rgb'])!=TRANSMISSION):
        raise ValueError('expected final six positions, three views and three MI62 states')
    draw_board(folder,data,titles,captions,'Ели на просвет','Light.jpg',
               'MI62    /    У исходного материала нет реакции на дождь. Для Two Sided Foliage показаны значения RoadWetness 0 и 1.',
               'P35M    /    Одинаковые камеры, геометрия и свет. Меняется только материал хвои.')


def draw_board(folder,data,titles,captions,heading,filename,note,source,compression='BC7',grouped=False):
    from PIL import Image,ImageDraw,ImageFont
    w=data['width']
    if w<680:raise ValueError('render at full resolution')
    h=round(w*9/16)
    img=Image.new('RGB',(len(titles)*(w+16)+36,len(captions)*(h+56)+220),'#111d28')
    pen=ImageDraw.Draw(img)
    def label(x,y,text,size,bold=False,fill='#eaf3f7',anchor='lm'):
        font=ImageFont.truetype('DejaVuSans'+('-Bold' if bold else '')+'.ttf',size)
        pen.text((x,y),text,font=font,fill=fill,anchor=anchor)
    header,subtitle=(29,19) if len(titles)==2 else (39,27)
    label(26,44,'Харовск    /    '+heading,header,True)
    label(img.width-26,44,f'Blender Cycles    ·    Приближение без UE, {compression} и ветра',subtitle,True,'#bed0e1','rm')
    sha={}
    rgb={}
    for j,(state,title) in enumerate(titles.items()):
        x=26+j*(w+16)
        label(x,109,title,28,True,('#ffca98','#8ce8ca','#9bcafe')[j])
        for i,(view,caption) in enumerate(captions.items()):
            y=141+i*(h+56)
            path=(folder/state if grouped else folder)/f'{state}_{view}.jpg'
            key=path.relative_to(folder).as_posix()
            with Image.open(path) as frame:
                if frame.size!=(w,h) or frame.mode!='RGB':
                    raise ValueError(path)
                rgb[key]=hashlib.sha256(frame.tobytes()).hexdigest()
                sha[key]=hashlib.sha256(path.read_bytes()).hexdigest()
                img.paste(frame,(x,y))
            if j==0:label(26,y+h+25,caption,24,fill='#d4dfe7')
    if len(set(rgb.values()))!=len(titles)*len(captions):raise ValueError('duplicate frame')
    label(26,img.height-49,note,22,fill='#abc0d1')
    label(26,img.height-20,source,21,fill='#abc0d1')
    label(img.width-26,img.height-20,'© Участники OpenStreetMap    ·    ODbL 1.0',21,fill='#abc0d1',anchor='rm')
    path=folder/filename
    img.save(path,quality=94,subsampling=0)
    sha[path.name]=hashlib.sha256(path.read_bytes()).hexdigest()
    data.update(output_sha256=sha,decoded_rgb_sha256=rgb)
    (folder/'Pairs.json').write_text(json.dumps(data,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
    print(data['source'],data['triangles'],'triangles',w,h,data['samples'],'samples',path)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    board(parser.parse_args().folder)
