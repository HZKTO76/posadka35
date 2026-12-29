"""Dry branch/profile clearance at detail_34 and detail_15. Run from unreal/
after the FencePreview exports, TreeYard and FenceBranches.py -> Saved/FenceFinal4.

d=Saved/FenceFixPreview/Needles
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
flora=Content/PosadkaData/runtime/flora.bin
"$d/Flora" "$flora" --json -1584.3153 1030.6222 -1586.2266 1007.9867 -1577.0522 1029.1236 -1592.1169 1013.1763 "$d/fence34.json"
"$d/Flora" "$flora" --json -10.2901 -113.3209 "$d/fence15.json"
for site in fence34 fence15; do
    out="$d/Updated"
    if [ "$site" = fence15 ]; then out="$d/Sheets"; fi
    for stage in Before After; do
        cells=Saved/TreeYard/t_tree_cells.png
        if [ "$stage" = After ]; then cells=Saved/FenceFinal4/t_tree_cells.png; fi
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/TreePreview/Porches --soil "$stage" --meadow "$d/$site.json" --tree-cells "$cells" --tree-clear "$site" --tree-moves Saved/TreeYard/YardMoves.csv --fences Saved/Fences --fence-metal Content/Python/Fence --fence-branches Saved/FenceFinal4/BranchMoves.csv --width 688 --samples 16 --instances 38 --ev .15 --out "$out/$stage"
    done
    python3 -B Tests/FenceFixPreview.py "$out" Saved/FenceFinal4/BranchMoves.csv
done

Both stages use the same revised profiled MI79 and previously corrected trees.
Blender Cycles P35M approximation without UE, BC, Nanite or wind.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import csv
from pathlib import Path
import json
from hashlib import sha256
import numpy as np

NEEDLE=('detail_15','nature_8',3)
TARGETS={('detail_34','nature_9',4),('detail_34','nature_8',2),('detail_34','nature_8',6)}


def movements(path,site):
    result={}
    with path.open(encoding='utf8') as f:
        for r in csv.DictReader(f):
            key='detail_'+r['tile'],r['name'],int(r['instance'])
            result[key]=[np.array([float(r[step+'_'+k+'_cm']) for k in 'xyz'])*.01 for step in ('old','new')]
    if set(result) not in (TARGETS,TARGETS|{NEEDLE}):
        raise ValueError('expected the reviewed spruce placements')
    selected={k:v for k,v in result.items() if k[0]=='detail_'+site[5:]}
    if not selected:raise ValueError('no spruce placements at this fence')
    return selected


def render_branches(render,manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells,metal,views=None):
    import bpy
    from mathutils import Vector
    from FencePreview import shader
    manifest['panel_maps']=shader(mats['panel'],'After',metal,[])
    manifest['camera_backface_culling']=True
    spacing=render(manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells,True)
    del manifest['inspection']
    # World coordinates in metres. Cameras face the old contact centroids on the actual MI79.
    cameras={
        'four':([-1584.17,1011.65,2.62],[-1586.31,1009.06,1.34],31.),
        'two':([-1574.5,1031.17,2.87],[-1577.10,1030.4,1.57],28.),
        'six':([-1588.,1015.3,2.47],[-1591.10,1013.2,1.52],34.),
        'top':([-1590.72,1010.5,2.84],[-1591.52,1013.33,1.82],31.),
    }
    if manifest['site']=='fence15':
        # A small opaque portion of the needle card protrudes near the end of panel 23.
        origin=np.array([-8.42076172,-115.36672241,3.80773651])
        outward=np.array([.09900212,-.99508722,0.])
        along=np.cross(outward,[0.,0.,1.])
        def point(u,r,z):return origin+u*along+r*outward+[0.,0.,z]
        cameras={
            'wide':(point(3.2,2.95,1.55),point(2.18,.015,1.05),34.),
            'tip':(point(2.47,.28,.922),point(2.198,.02,.835),65.),
        }
    if views is not None:cameras=views
    def local(v):
        return ((np.array(v)-manifest['origin_m'])*[-1.,1.,1.]).tolist()
    fill=scene.objects['Inspection']
    for name,(eye,aim,lens) in cameras.items():
        p,q=local(eye),local(aim)
        obj.location=p
        obj.rotation_euler=(Vector(q)-Vector(p)).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens
        spacing.default_value=36./(manifest['width']*lens)
        distance=(Vector(p)-Vector(q)).length
        needle=manifest['site']=='fence15' and views is None
        fill.location=Vector(p)+(distance*Vector((.08,.11,.20)) if needle else Vector((.22,.12,.45)))
        fill.rotation_euler=(Vector(q)-fill.location).to_track_quat('-Z','Y').to_euler()
        fill.data.size=.52*distance if needle else 1.5
        fill.data.energy=(5. if needle else 8.)*distance*distance
        manifest['views'][name]=dict(eye=p,target=q,lens_mm=lens,watts=fill.data.energy,
                                     disc_m=fill.data.size,position=list(fill.location))
        scene.render.filepath=str(out/f'{stage}_{name}.jpg')
        bpy.ops.render.render(write_still=True)


def board(folder,path):
    from SpruceLight import draw_board
    site=json.loads((folder/'Before'/'manifest.json').read_bytes())['site']
    offsets=movements(path,site)
    captions={
        'four':'01    Ель №4    /    Сдвиг на 1,20 м у пролётов 16 и 17',
        'two':'02    Ель №2    /    Сдвиг на 1,38 м у пролётов 5 и 6',
        'six':'03    Ель №6    /    Сдвиг на 1,98 м у пролёта 24',
        'top':'04    Ель №6    /    Просвет над верхней кромкой ограды',
    }
    titles={'Before':'ДО     /     Ветки сквозь профлист','After':'ПОСЛЕ     /     Ветки за оградой'}
    ground='city_25'
    board_name='Branches.jpg'
    caption='Три дерева и подстилка MI78. Без Nanite, проверка UE впереди.'
    if site=='fence15':
        ground='city_15'
        board_name='Needles.jpg'
        caption='Одна ель и подстилка MI78. Без Nanite, проверка UE впереди.'
        titles={'Before':'ДО     /     Хвоя снаружи','After':'ПОСЛЕ     /     Хвоя за оградой'}
        captions={'wide':'01    Ель №3    /    Сдвиг на 2,51 м у пролёта 23 с внешней стороны',
                  'tip':'02    Деталь    /    Выступ хвои на высоте около 84 см от нижнего края'}
    stages,common={},None
    for i,stage in enumerate(titles):
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if (m.pop('comparison')!=stage or tuple(m['views'])!=tuple(captions)
                or not m['camera_backface_culling'] or ground not in m['meshes']):
            raise ValueError('check cameras, ground and fence')
        roots={}
        for key,locations in offsets.items():
            name='/'.join(map(str,key))
            roots[name]=m['relocated'].pop(name)
            if not np.allclose(roots[name],locations[i],rtol=0,atol=.00001):
                raise ValueError('wrong spruce position')
        stages[stage]=dict(positions_m=roots,lookup=m.pop('lookup'))
        if common and common!=m:raise ValueError('only the selected spruces and the forest lookup may change')
        common=m
    if stages['Before']['lookup']==stages['After']['lookup']:
        raise ValueError('missing updated forest lookup')
    common.update(stages=stages,changes_sha256=sha256(path.read_bytes()).hexdigest())
    draw_board(folder,common,titles,captions,'Ели у ограды',board_name,
               'P35M    /    Геометрия ограды, освещение и камеры совпадают в каждой паре.',
               caption,
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    parser.add_argument('moves',type=Path)
    args=parser.parse_args()
    board(args.folder,args.moves)
