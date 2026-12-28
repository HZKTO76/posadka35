"""Lay out the original matched Cycles frames in Blender, with distances measured at X=0."""
import json
import sys
from pathlib import Path

import bpy

source = Path(sys.argv[sys.argv.index('--')+1]).resolve()
metadata = json.loads((source/'poses.json').read_text())
metrics = {(r['model'],r['state']): r for r in metadata['measures']}
W = metadata['width']
H = round(W*9/16)
if W != 768:
    raise ValueError("Publish the boards from the 768px renders.")
marg, gap = 30, 16
WIDTH, HEIGHT = 2*W+2*marg+gap, 1272
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.cycles.device='CPU'
scene.cycles.samples=10
scene.cycles.use_denoising=False
scene.cycles.use_adaptive_sampling=False
scene.cycles.max_bounces=0
scene.cycles.pixel_filter_type='BOX'
scene.render.resolution_x = WIDTH
scene.render.resolution_y = HEIGHT
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='JPEG'
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.quality=95
scene.view_settings.view_transform='Standard'
scene.render.dither_intensity=0.
cam=bpy.data.cameras.new('Page')
cam.type='ORTHO'
cam.ortho_scale=WIDTH*.001
cam.sensor_fit='HORIZONTAL'
cam.clip_start=.001
cam.clip_end=100
camera=bpy.data.objects.new('Page',cam)
scene.collection.objects.link(camera)
camera.location=(0.,0.,2.)
scene.camera=camera
fonts=[bpy.data.fonts.load('/usr/share/fonts/truetype/dejavu/DejaVuSans'+s+'.ttf') for s in ('','-Bold')]
swatches={}
objects=[]
def pos(x,y,z):
    return ((x-WIDTH/2)*.001,(HEIGHT/2-y)*.001,z*.001)
def color(code):
    rgb=[int(code[i:i+2],16)/255. for i in (0,2,4)]
    return [v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4 for v in rgb]+[1.]
def ink(key):
    if key in swatches:
        return swatches[key]
    mat=bpy.data.materials.new(str(key))
    mat.use_nodes=True
    tree=mat.node_tree
    tree.nodes.clear()
    emit=tree.nodes.new('ShaderNodeEmission')
    if isinstance(key,Path):
        texture=tree.nodes.new('ShaderNodeTexImage')
        texture.image=bpy.data.images.load(str(key))
        assert tuple(texture.image.size)==(W,H)
        texture.interpolation='Closest'
        tree.links.new(texture.outputs[0],emit.inputs['Color'])
    else:
        emit.inputs['Color'].default_value=color(key)
    out=tree.nodes.new('ShaderNodeOutputMaterial')
    tree.links.new(emit.outputs[0],out.inputs[0])
    swatches[key]=mat
    return mat
def append(data,key):
    data.materials.append(ink(key))
    ob=bpy.data.objects.new('Label',data)
    scene.collection.objects.link(ob)
    objects.append(ob)
    return ob
def box(x,y,w,h,col,z=1.):
    mesh=bpy.data.meshes.new('Plate')
    mesh.from_pydata([pos(x,y+h,z),pos(x+w,y+h,z),pos(x+w,y,z),pos(x,y,z)],[],[(0,1,2,3)])
    if isinstance(col,Path):
        uv=mesh.uv_layers.new()
        for v,coord in zip(uv.data,((0,0),(1,0),(1,1),(0,1))): v.uv=coord
    return append(mesh,col)
white='F1F5F7'
dim='B0C1CD'
muted='869DAD'
line='355166'
blue='70E4EB'
coral='FFB380'
mint='9CEAC5'
def text(x,y,caption,size=24,col=white,bold=False,right=False,limit=0):
    font=bpy.data.curves.new('Text','FONT')
    font.font=fonts[int(bold)]
    font.size=.001*size
    font.align_x='RIGHT' if right else 'LEFT'
    font.align_y='CENTER'
    font.body=caption
    font.resolution_u=8
    ob=append(font,col)
    ob.location=pos(x,y,5.)
    if limit:
        bpy.context.view_layer.update()
        if ob.dimensions.x>.001*limit:
            k=.001*limit/ob.dimensions.x
            ob.scale=(k,k,k)
def fmt(n,places=2):return f'{n:.{places}f}'.replace('.',',')
def bracket(x,y,r,tint):
    setup=metadata['views']['section']
    factor=W/setup['ortho_width_cm']
    marker=round(x+W/2+(setup['eye'][1]-r['slice_y_cm'])*factor)
    zero=round(y+H/2+setup['eye'][2]*factor)
    bottom=round(y+H/2+(setup['eye'][2]-.1*r['slice_min_mm'])*factor)
    ref=x+W-195
    assert marker+10<ref
    box(marker-3,bottom-3,6,6,tint,4.)
    for k in range(marker+7,ref-2,10):
        box(k,bottom-1,min(5,ref-k),2,tint,4.)
    box(ref-1,zero,2,bottom-zero,tint,4.)
    for v in (zero,bottom):box(ref-8,v-1,16,2,tint,4.)
    text(ref+17,zero-25,'Дорога  0 мм',24,blue,True)
    text(ref+17,bottom+14,fmt(-r['slice_min_mm'])+' мм',29,tint,True)
    text(x+W-23,y+30,'Сечение  X = 0',22,dim,False,True)
def board(view):
    while objects:bpy.data.objects.remove(objects.pop(),do_unlink=True)
    cut=view=='section'
    box(-2,-2,WIDTH+4,HEIGHT+4,'0E171F',0.)
    text(marg,44,'Разрыв шины и замин обода',43,white,True)
    text(WIDTH-marg,44,'Blender 4.3.2 Cycles   /   вне UE',27,dim,False,True)
    text(marg,94,'Правое переднее колесо   ·   нулевое давление   ·   развал 0,20 рад   ·   плоская сухая дорога',26,dim)
    box(marg,122,WIDTH-2*marg,1,line)
    for k,state in enumerate(('before','after')):
        x=marg+k*(W+gap)
        tint=coral if not k else mint
        box(x,143,5,26,tint)
        text(x+17,156,'ДО ПРАВКИ' if not k else 'ПОСЛЕ ПРАВКИ',28,tint,True)
        text(x+W-4,156,'Вес коррекции  '+fmt(metrics[3,state]['wpo'],3),25,dim,False,True)
        for i,model in enumerate((3,17)):
            title=('ВАЗ-2114','Нива MT')[i]
            row=metrics[model,state]
            y=242+i*495
            text(x,y-32,title,29,white,True)
            text(x+165,y-32,'Замин '+fmt(row['dent_mm'])+' мм',23,dim)
            text(x+W-4,y-32,'Погружение шины  '+fmt(-row['minimum_mm'])+' мм',25,tint,True,True)
            box(x,y,W,H,source/f"{model}-{view}-{state}.png")
            if cut:bracket(x,y,row,tint)
    box(marg,1190,WIDTH-2*marg,1,line)
    if cut:
        note='Оранжевым отмечена резина ниже плоскости дороги. Скобка показывает глубину в разрезе через ось.'
    else:
        note='Дорога скрывает погружённую часть колеса. Глубина измерена по всей шине до отсечения.'
    text(marg,1214,note,24,white)
    r=metrics[3,'after']
    text(marg,1250,f"P35M   /   DentOnset   ·   порог {int(r['rise_mm'])} мм   ·   шаг {int(r['tick'])} при 120 Гц   ·   расчёт материала на CPU   ·   одинаковые камеры в паре",22,dim)
    scene.render.filepath=str(source/('Section.jpg' if cut else 'Wheel.jpg'))
    bpy.ops.render.render(write_still=True)
for name in ('section','wheel'):board(name)
