"""Dry branch collars in Cycles from two Near P35M exports. No UE, BC or wind.
Run from unreal/ after exporting the MI61 reference meshes and the new collars.
For each pair of --spruce-collar and --spruce-meshes, write to a different --out:
  Before    Saved/SpruceBark/Near     Saved/SpruceCollar/Views/Before
  After     Saved/SpruceCollar/Near   Saved/SpruceCollar/Views/After
blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/Spruce/Edge.txt --porches Saved/North/Porches/After --instances 90 --width 768 --samples 36 --ev .4 --spruce-collar Before --spruce-meshes Saved/SpruceBark/Near --out Saved/SpruceCollar/Views/Before
python3 -B Tests/SpruceCollarViews.py Saved/SpruceCollar/Views
Board assembly needs Pillow and DejaVu Sans. Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import json
from pathlib import Path


def render(manifest,out,scene,obj,mats,stage):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark,inspection
    foliage(mats[62],manifest['origin_m']).default_value=0.
    bark(mats[61],manifest['origin_m']).default_value=0.
    fill=inspection(scene)
    fill.data.energy=7.
    fill.data.size=.52
    cameras={
        'spur':([30.879257, -13.487676, 1.2992],[30.633804, -12.954521, 1.5126],54.0),
        'side':([29.778467, -12.542054, 1.5464],[30.022392, -12.908388, 1.6216],50.0),
        'base':([30.466431, -13.412037, 1.3524],[30.168419, -13.113224, 1.4854],62.0),
    }
    manifest['fixed'].update({k:v['after'] for k,v in manifest.pop('trees').items()})
    manifest['inspection']=dict(size_m=fill.data.size,watts=fill.data.energy)
    manifest['comparison']=stage
    manifest['material']='MI61 and MI62, dry Cycles approximations. No UE, BC compression or wind.'
    for name,(eye,target,lens) in cameras.items():
        obj.location=eye
        obj.rotation_euler=(Vector(target)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens
        fill.location=Vector(eye)+obj.rotation_euler.to_quaternion()@Vector((.0,.22,0.))
        fill.rotation_euler=(Vector(target)-fill.location).to_track_quat('-Z','Y').to_euler()
        manifest['views'][name]=dict(eye=eye,target=target,lens_mm=lens,fill=list(fill.location))
        scene.render.filepath=str(out/(stage+'_'+name+'.jpg'))
        bpy.ops.render.render(write_still=True)


def board(folder):
    from SpruceLight import draw_board
    captions={'spur':'01    Сучок 6    /    Переход от ствола к развилке',
              'side':'02    Сучок 1    /    Боковой ракурс',
              'base':'03    Сучок 2    /    Нижний наплыв крупным планом'}
    titles={'Before':'ДО     /     Прямой стык','After':'ПОСЛЕ     /     Наплыв у основания'}
    stages={}
    common=None
    for stage in titles:
        data=json.loads((folder/stage/'manifest.json').read_bytes())
        if data.pop('comparison')!=stage or list(data['views'])!=list(captions) or len(data['fixed'])!=6:
            raise ValueError('check view names and the six final placements')
        meshes=data['meshes']
        spruces={name:meshes.pop(name) for name in ('nature_8','nature_9','nature_10')}
        stages[stage]=dict(triangles=data.pop('triangles'),spruces=spruces)
        if common is not None and common!=data:
            raise ValueError('different camera, lighting, settings or background geometry')
        common=data
    for name,now in stages['After']['spruces'].items():
        old=stages['Before']['spruces'][name]
        if old['instances']!=now['instances'] or old['sha256']==now['sha256']:
            raise ValueError('check Before and After Near exports for '+name)
    common.update(stages=stages,triangles=stages['After']['triangles'])
    draw_board(folder,common,titles,captions,'Ель №85    /    Сухие сучки','Collar.jpg',
               'MI61    /    Один материал сухой коры. Меняется геометрия сучков.',
               'P35M    /    Одни камеры и мягкая подсветка под кроной.',
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    board(parser.parse_args().folder)
