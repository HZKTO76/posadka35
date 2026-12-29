"""Render the same loaded P35M tread from below after SplitFootprint.py.
blender -b --factory-startup --python-exit-code 1 --python Tests/SplitFootprintView.py -- render DIR
python3 -B Tests/SplitFootprintView.py sheet DIR
"""
from pathlib import Path
import sys

import numpy as np

STATES = ('before','after')
NAMES = {3:'ВАЗ-2114  /  R13',17:'Нива  /  MT'}
WIDTH,HEIGHT = 506,278


def frame_cm(tick):
    # At full collapse the MT footprint spans nearly 50 cm.
    return 54 if tick==44 else 46


def render(out):
    import bpy
    from mathutils import Vector
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from ArchView import finish, build

    for model in NAMES:
        for state in STATES:
            bpy.ops.wm.read_factory_settings(use_empty=True)
            scene = bpy.context.scene
            scene.render.engine = 'CYCLES'
            scene.cycles.samples,scene.cycles.max_bounces = 24,2
            scene.cycles.use_denoising = False
            scene.cycles.seed = 35
            scene.render.resolution_x,scene.render.resolution_y = WIDTH,HEIGHT
            scene.render.resolution_percentage = 100
            scene.world = bpy.data.worlds.new('Studio')
            scene.world.color = (.068,.098,.14)
            cam = bpy.data.cameras.new('Under road')
            cam.type = 'ORTHO'
            eye = bpy.data.objects.new('Under road',cam)
            eye.location,eye.rotation_euler = (0,0,-1),(np.pi,0.,0.)
            scene.collection.objects.link(eye)
            scene.camera = eye
            for pos,power,rgb in [((-.22,.33,-.23),9.,(.91,.96,1.)),
                                  ((.3,-.25,-.14),6.,(.66,.8,1.))]:
                light = bpy.data.lights.new('Softbox','AREA')
                light.energy,light.size,light.color = power,.29,rgb
                lamp = bpy.data.objects.new('Softbox',light)
                lamp.location = pos
                lamp.rotation_euler = (-Vector(pos)).to_track_quat('-Z','Y').to_euler()
                scene.collection.objects.link(lamp)
            mat = finish('Road plane',(.023,.027,.032),.64,0.,1050.)
            nodes = mat.node_tree.nodes
            link = mat.node_tree.links.new
            # Shade by the true signed distance after interpolation across
            # the triangle. A vertex-only heatmap would exaggerate the patch.
            split = nodes.new('ShaderNodeSeparateXYZ')
            link(nodes.new('ShaderNodeNewGeometry').outputs['Position'],split.inputs[0])
            depth = nodes.new('ShaderNodeMath')
            depth.operation = 'MULTIPLY'
            depth.inputs[1].default_value = -200.
            link(split.outputs[2],depth.inputs[0])
            ramp = nodes.new('ShaderNodeValToRGB')
            link(depth.outputs[0],ramp.inputs[0])
            stops = ramp.color_ramp.elements
            stops[0].color = (.023,.027,.032,1.)
            stops[1].color = (1.,.12,.022,1.)
            stops.new(.001).color = (.048,.46,.37,1.)
            stops.new(.4).color = (.12,.72,.55,1.)
            stops.new(.401).color = (.96,.45,.045,1.)
            link(ramp.outputs[0],nodes.get('Principled BSDF').inputs['Base Color'])
            name = f'{model}-{state}'
            with np.load(out/(name+'.npz')) as src:
                cam.ortho_scale = frame_cm(int(src.get('tick',6)))/100.
                build(name,src['xyz'],src['faces'],[mat])
            scene.render.filepath = str((out/(name+'.png')).resolve())
            bpy.ops.render.render(write_still=True)


def sheet(out):
    from PIL import Image,ImageDraw,ImageFont
    from TreadArea import projected_area
    board = Image.new('RGB',(1060,868),'#0f1720')
    draw = ImageDraw.Draw(board)
    def line(x,y,s,size,color='#eef4fa',bold=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        draw.text((x,y),s,fill=color,font=font,anchor='lm')
    with np.load(out/'3-before.npz') as src:
        tick = int(src.get('tick',6))
    title = 'Смятие разорванной шины у обода' if tick==44 else 'Пятно контакта после разрыва шины'
    line(18,32,title,29,bold=True)
    line(18,69,f'Вид снизу    /    Шаг {tick}    /    Правая передняя шина    /    Ширина каждого кадра {frame_cm(tick)} см',19,'#b8cfde')
    for i,model in enumerate(NAMES):
        y = 112+329*i
        for j,state in enumerate(STATES):
            x = 18+j*518
            name = f'{model}-{state}'
            with np.load(out/(name+'.npz')) as src:
                if int(src.get('tick',6))!=tick:
                    raise ValueError('different suspension samples')
                if tick==44:
                    points = src['xyz']
                    limit = frame_cm(tick)*.5*np.array([1.,HEIGHT/WIDTH])
                    if (abs(points[points[:,2]<0.,:2])>=limit).any():
                        raise ValueError(('cropped patch',name))
                areas = [projected_area(src['xyz'],src['faces'],2.,pitch) for pitch in (.25,.125)]
                if abs(areas[0]-areas[1])>1.:
                    raise ValueError(('check area convergence',name,areas))
                print(name,'cm2 deeper than 2 mm at 0.25 and 0.125 mm',*areas)
                mm = f"{-float(src['low']):.2f}".replace('.',',')
            line(x,y,NAMES[model],19,bold=True)
            label = ('После' if j else 'До')+'   '+mm+f' мм   /   {areas[1]:.0f} см²'
            line(x+208,y,label,18,'#76e8bd' if j else '#ffb071',True)
            with Image.open(out/(name+'.png')) as img:
                assert img.size==(WIDTH,HEIGHT)
                board.paste(img,(x,y+21))
    line(18,766,'Глубина под плоскостью дороги',18)
    line(384,766,'до 2 мм',18,'#76e8bd',True)
    line(510,766,'глубже 2 мм',18,'#ffb071',True)
    line(18,800,'Над кадром указаны максимальная глубина и площадь оранжевой зоны в проекции на дорогу.',18)
    line(18,839,'Blender 4.3 Cycles    /    P35M после HLSL    /    Диагностические цвета    /    Вне UE',18,'#b8cfde')
    board.save(out/'Footprint.jpg',quality=84,subsampling=1)


if __name__=='__main__':
    mode,folder = sys.argv[-2:]
    {'sheet':sheet,'render':render}[mode](Path(folder))
