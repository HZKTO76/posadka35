"""Station 207 inspection. MI63, 75 and 78 from P35M. Distances in metres.
Blender Cycles with grazing light and camera backface culling. MI78 uses the
same dry soil model on both sides. MI63 is a diagnostic PNG and roughness preview.
From unreal/ after generating the NorthEnd test exports in Saved/VergeCheck:
d=Saved/North/EndViews
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -1428.3 -1107 "$d/Flora.json"
for stage in Before After; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/Spruce/Edge.txt --porches Saved/North/Porches/After --spruce-meshes Saved/SpruceCollar/Near --north-end Saved/VergeCheck --soil "$stage" --meadow "$d/Flora.json" --width 720 --samples 32 --instances 90 --ev .28 --out "$d/$stage"
done
python3 -B Tests/NorthEndPreview.py "$d"
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import json
from hashlib import sha256


def render(manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark
    from SoilPreview import Graph,ground
    from ForestCells import ASSET
    origin=manifest['origin_m']
    if 61 in mats:bark(mats[61],origin).default_value=0.
    if 62 in mats:foliage(mats[62],origin).default_value=0.
    path=cells or ASSET
    spacing,images=ground(mats[78],data/'textures',rows[78],origin,path)
    for i in (63,75,78):
        if i not in mats:continue
        g=Graph(mats[i])
        face=g.new('ShaderNodeNewGeometry').outputs['Backfacing']
        # Cycles shadow rays traverse a top-lit sheet from below. Cull only camera backfaces.
        camera=g.new('ShaderNodeLightPath').outputs['Is Camera Ray']
        mask=g.node('MixShader',g.mul(face,camera),g.bs.outputs[0],g.node('BsdfTransparent'))
        g.wire(g.tree.nodes.get('Material Output').inputs['Surface'],mask)
    manifest.update(comparison=stage,grass_limit_m=lawn['limit_m'],meadow=lawn,
                    mi78=dict(textures=images,lookup=sha256(path.read_bytes()).hexdigest()),
                    station='207',cull_backfaces=[63,75,78])
    manifest['views']={}
    def point(s,y,z):
        return [-.94851992*s+.31671749*y,.31671749*s+.94851992*y,z]
    light=scene.objects['Sun']
    manifest['sun']=[-.894,-.447,-.36]
    light.rotation_euler=Vector(manifest['sun']).to_track_quat('-Z','Y').to_euler()
    light.data.energy=7.5
    manifest['sun_strength']=light.data.energy
    camera_sky=scene.world.node_tree.nodes.get('Sky Texture')
    camera_sky.sun_rotation=5.176
    camera_sky.sun_elevation=.3455
    scene.world.node_tree.nodes.get('Background').inputs[1].default_value=.15
    manifest['sky']='Nishita elevation .3455 rad, rotation 5.176 rad, strength 0.15'
    cameras={
        'wide':((7.,-3.,1.4),(3.,-.4,.10),27.),
        'end':((4.68,-.46,.155),(4.1958,-.72747,.09),42.),
        'left':((1.18,-4.48,.234),(1.50,-4.089,.155),39.),
        'right':((1.94,4.29,.2),(1.50,3.976,.051),50.),
    }
    for name,(source,target,lens) in cameras.items():
        eye,aim=point(*source),point(*target)
        obj.location=eye
        obj.rotation_euler=(Vector(aim)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens
        spacing.default_value=36./(manifest['width']*lens)
        manifest['views'][name]=dict(eye=eye,target=aim,lens_mm=lens,camera_s_y_z=source,target_s_y_z=target)
        scene.render.filepath=str(out/(stage+'_'+name+'.jpg'))
        bpy.ops.render.render(write_still=True)


def board(folder):
    from SpruceLight import draw_board
    before,after=(json.loads((folder/k/'manifest.json').read_bytes()) for k in ('Before','After'))
    stages={}
    for key,m in zip(('Before','After'),(before,after)):
        if m.pop('comparison')!=key or 'city_228' not in m['meshes']:
            raise ValueError('check the station and two terrain sections')
        stages[key]=dict(triangles=m.pop('triangles'),city_95=m['meshes'].pop('city_95'))
    if (before!=after or stages['After']['triangles']-stages['Before']['triangles']!=14
            or stages['After']['city_95']['sha256']==stages['Before']['city_95']['sha256']):
        raise ValueError('expected the 207 patch only, with matching camera and scene settings')
    captions={'wide':'01    Узел 207    /    Общий вид со стороны грунта',
              'end':'02    Торец    /    Точка схода левого переднего колеса, 4,20 м от узла',
              'left':'03    Левый край    /    Сечение в 1,50 м от узла',
              'right':'04    Правый край    /    То же сечение над соседним участком грунта'}
    if list(before['views'])!=list(captions):raise ValueError('unexpected cameras')
    before.update(stages=stages,triangles=stages['After']['triangles'])
    titles={'Before':'ДО     /     Край над грунтом','After':'ПОСЛЕ     /     Сопряжение с грунтом'}
    draw_board(folder,before,titles,captions,'Узел 207','End.jpg',
               'P35M    /    Одинаковые камеры и боковой свет. Тень подчёркивает просвет под асфальтом.',
               'MI63 и MI78    /    Сухая дорога, грунт и растения из flora.bin.',
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    board(cli.parse_args().folder)
