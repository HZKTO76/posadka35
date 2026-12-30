"""From unreal/, point DIR at ImpactMesh exports before/{24,36} and after/{24,36}.
blender -b --factory-startup -t 1 --python-exit-code 1 -P Tests/HoodEdgeView.py -- render DIR --data Content/PosadkaData
python3 -B Tests/HoodEdgeView.py sheet DIR
"""
import argparse
import csv
import json
from pathlib import Path
import sys

TICKS = (24,36)
STATES = ('before','after')
W,H = 816,520


def obstacle(ridge):
    # Three (x,y,z) -> Blender (z,x,y). Metres from the C++ contact scene.
    # The test planes are at normal offset zero. Rear faces run 9 cm
    # away from the car for visibility. Neither mesh affects the C++ pose.
    import bpy
    from math import atan2
    from mathutils import Vector
    origin = Vector((1.94,-.53,.35))
    x,y = (2**-.5,2**-.5) if ridge else (.6,.8)
    normal = Vector((-y,x,0.))
    tangent = Vector((x,y,0.))
    def bar(name,left,right,low,high,colour):
        centre = origin + tangent*((left+right)*.5) - normal*.045
        centre.z = (low+high)*.5
        bpy.ops.mesh.primitive_cube_add(size=1.,location=centre,rotation=(0.,0.,atan2(y,x)))
        obj = bpy.context.object
        obj.name = name
        obj.scale = (right-left,.09,high-low)
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        shader = mat.node_tree.nodes.get('Principled BSDF')
        shader.inputs['Base Color'].default_value = (*colour,1.)
        shader.inputs['Roughness'].default_value = .43
        obj.data.materials.append(mat)
    bar('Lower rail',-.55,.55,.26,.44,(.28,.32,.38))
    left,right = (-.21,-.17) if ridge else (-.29,-.15)
    bar('Raised edge',left,right,.44,1.52,(.86,.22,.026))


def render(args):
    import bpy
    from mathutils import Vector
    sys.path.insert(0,str(Path('Tests').resolve()))
    from RoofSlideView import Reader,laminate,point,setup

    for tick in TICKS:
        for state in STATES:
            if args.single and args.single!=f'{state}-{tick}':
                continue
            folder = args.out/state/str(tick)
            if json.loads((folder/'lineup.json').read_text())['variant']!=3:
                raise ValueError('expected VAZ-2114 panels')
            scene = setup(args.samples,1)
            scene.cycles.use_denoising = False
            scene.render.threads = args.threads
            scene.render.resolution_x,scene.render.resolution_y = W,H
            scene.render.resolution_percentage = args.percent
            eye = scene.camera
            if tick==24:
                eye.data.lens = 57.
                eye.location = (.80,-2.78,1.72)
                target = Vector((1.65,-.64,1.21))
            else:
                eye.data.lens = 44.
                eye.location = (2.46,-5.95,2.54)
                target = Vector((.46,-.16,.87))
            eye.rotation_euler = (target-eye.location).to_track_quat('-Z','Y').to_euler()
            # Reorient the rollover studio towards the front of the car.
            for obj in scene.objects:
                if obj.type=='MESH':
                    obj.scale = (10.,10.,1.)   # extend studio floor past the frame
                if obj.type=='LIGHT':
                    obj.location.x *= -1.
                    if tick==24 and obj.location.z>2.5:
                        obj.location.x += 2.8
                    obj.rotation_euler = (Vector((1.16,0.,1.05))-obj.location).to_track_quat('-Z','Y').to_euler()
            obstacle(args.ridge)
            reader = Reader(args.data.resolve())
            for k in range(15):
                reader.place(str(folder.resolve()/f'torp_{k}'),(0.,0.,0.))
            if 2 in reader.materials and reader.rows[2]['type']=='Glass':
                laminate(reader.materials[2],reader.rows[2]['opacity'])
            with (folder/'hubs.csv').open() as fp:
                hubs = list(csv.DictReader(fp))
            if sorted(int(row['corner']) for row in hubs)!=list(range(4)):
                raise ValueError('expected four hubs')
            for row in hubs:
                tag = ('fl','fr','rl','rr')[int(row['corner'])]
                pos = point([float(row[k]) for k in 'xyz'])
                reader.place('torp_wheel_'+tag,pos,-float(row['toe']))
            scene.render.filepath = str(args.out.resolve()/f'{state}-{tick}.png')
            bpy.ops.render.render(write_still=True)


def sheet(args):
    from PIL import Image,ImageDraw,ImageFont
    board = Image.new('RGB',(2*W+64,2*H+284),'#0f1720')
    draw = ImageDraw.Draw(board)
    def label(x,y,s,size,color='#eff6fc',bold=False,anchor='lm'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        draw.text((x,y),s,font=font,fill=color,anchor=anchor)
    label(24,40,'ВАЗ-2114  /  Узкая стойка шириной 4 см, удар под 45°' if args.ridge else 'ВАЗ-2114  /  Повторный удар у ступенчатого края',35,bold=True)
    label(24,88,'Скорость 13 м/с    /    Балка 26–44 см    /    Верх стойки 152 см    /    Оранжевым показана проверочная стойка',24,'#bfd0de')
    for i,tick in enumerate(TICKS):
        top = 161+i*(H+62)
        for j,state in enumerate(STATES):
            x = 24+j*(W+16)
            label(x,top-27,('До правки','После правки')[j],24,('#ffbb84','#82ecc6')[j],True)
            label(x+W,top-27,('Шаг 24   ·   Контакт' if tick==24 else 'Шаг 36   ·   100 мс спустя'),23,anchor='rm')
            with Image.open(args.out/f'{state}-{tick}.png') as img:
                if img.size!=(W,H):
                    raise ValueError('expected full-size renders')
                board.paste(img,(x,top))
    label(24,2*H+251,'Blender Cycles    /    Панели P35M и ступицы из C++    /    Камеры в парах совпадают    /    Студийный свет    /    Вне UE',22,'#bfd0de')
    board.save(args.out/('Ridge.jpg' if args.ridge else 'Edge.jpg'),quality=94,subsampling=0)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode',choices=['render','sheet'])
    cli.add_argument('out',type=Path)
    cli.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    cli.add_argument('--ridge',action='store_true',help='4 cm upright at 45 degrees')
    cli.add_argument('--threads',type=int,default=1)
    cli.add_argument('--samples',type=int,default=24)
    cli.add_argument('--percent',type=int,default=100)
    cli.add_argument('--single',choices=[f'{s}-{t}' for s in STATES for t in TICKS])
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.mode=='render':
        render(args)
    else:
        sheet(args)
