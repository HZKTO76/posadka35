"""From unreal/, point DIR at ImpactMesh exports before/{36,50} and after/{36,50}.
blender -b --factory-startup -t 1 --python-exit-code 1 -P Tests/HoodRepeatView.py -- render DIR --data Content/PosadkaData
python3 -B Tests/HoodRepeatView.py sheet DIR
"""
import argparse
import csv
import json
from pathlib import Path
import sys

TICKS = (36,50)
STATES = ('before','after')
W,H = 720,520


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
            eye.data.lens = 46.
            eye.location = (4.24,-4.35,2.68)
            target = Vector((1.16,0.,1.05))
            eye.rotation_euler = (target-eye.location).to_track_quat('-Z','Y').to_euler()
            # Reorient the rollover studio towards the front of the car.
            for obj in scene.objects:
                if obj.type=='MESH':
                    obj.scale = (10.,10.,1.)   # extend studio floor past the frame
                if obj.type=='LIGHT':
                    obj.location.x *= -1.
                    obj.rotation_euler = (target-obj.location).to_track_quat('-Z','Y').to_euler()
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
    label(24,40,'ВАЗ-2114  /  Открытый капот при повторном ударе',35,bold=True)
    label(24,88,'Скорость каждого удара 13 м/с    /    Второй удар на шаге 24    /    Высота второй преграды 26–44 см',24,'#bfd0de')
    for i,tick in enumerate(TICKS):
        top = 161+i*(H+62)
        for j,state in enumerate(STATES):
            x = 24+j*(W+16)
            label(x,top-27,('До правки','После правки')[j],24,('#ffbb84','#82ecc6')[j],True)
            label(x+W,top-27,f'Шаг {tick}',23,anchor='rm')
            with Image.open(args.out/f'{state}-{tick}.png') as img:
                if img.size!=(W,H):
                    raise ValueError('expected full-size renders')
                board.paste(img,(x,top))
    label(24,2*H+251,'Blender Cycles    /    Панели P35M и ступицы из C++    /    Одна камера    /    Студийный свет    /    Вне UE',22,'#bfd0de')
    board.save(args.out/'Hood.jpg',quality=94,subsampling=0)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mode',choices=['render','sheet'])
    cli.add_argument('out',type=Path)
    cli.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    cli.add_argument('--threads',type=int,default=1)
    cli.add_argument('--samples',type=int,default=24)
    cli.add_argument('--percent',type=int,default=100)
    cli.add_argument('--single',choices=[f'{s}-{t}' for s in STATES for t in TICKS])
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if args.mode=='render':
        render(args)
    else:
        sheet(args)
