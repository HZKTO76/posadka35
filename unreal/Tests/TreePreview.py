"""P35M diagnostic for trees through roofs. From unreal/, after building the
CanopyPreview --edge and NorthEndPreview exports, with the original (PR68)
MI78 lookup at Saved/SoilPreview/t_tree_cells.png and PR70 in Saved/TreeClear:

d=Saved/TreePreview
mkdir -p "$d/Porches"
cp Saved/VergeCheck/After/city_95.p35 Saved/North/Porches/After/detail_95.p35 "$d/Porches/"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -1572 -1222 -1560 525 -1570 500 -1570 1928 "$d/Flora.json"
for stage in Before After; do
    cells=Saved/SoilPreview/t_tree_cells.png
    if [ "$stage" = After ]; then cells=Saved/TreeClear/t_tree_cells.png; fi
    for site in north birch block herzen; do
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches "$d/Porches" --soil "$stage" --meadow "$d/Flora.json" --tree-cells "$cells" --tree-clear "$site" --tree-moves Saved/TreeClear/TreeMoves.csv --width 720 --samples 24 --instances 75 --ev .45 --out "$d/Final/$site/$stage"
    done
done
python3 -B Tests/TreePreview.py "$d/Final" Saved/TreeClear/TreeMoves.csv
For yard placements, using the same prerequisite exports and the two current
lookups from TreeClear (before) and TreeYard (after), run:
d=Saved/TreeYardPreview
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -87.8301 -195.1269 -1584.3153 1030.6222 -230.6937 -355.8425 -554.5248 -857.3084 "$d/Flora.json"
for stage in Before After; do
    cells=Saved/TreeClear/t_tree_cells.png
    if [ "$stage" = After ]; then cells=Saved/TreeYard/t_tree_cells.png; fi
    for site in fence15 fence34 bench5 shed99; do
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/TreePreview/Porches --soil "$stage" --meadow "$d/Flora.json" --tree-cells "$cells" --tree-clear "$site" --tree-moves Saved/TreeYard/YardMoves.csv --width 720 --samples 20 --instances 38 --ev .15 --out "$d/Final/$site/$stage"
    done
done
python3 -B Tests/TreePreview.py "$d/Final" Saved/TreeYard/YardMoves.csv --yard
A 38 m plant radius excludes the earlier 19 roof moves on both sides.
Blender Cycles approximation. No UE, texture compression or wind.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import csv
from hashlib import sha256
import json
from pathlib import Path
import numpy as np

SITES={
    'north':(-1572.,-1222.,0.),
    'birch':(-1560.,525.,0.),
    'block':(-1570.,500.,0.),
    'herzen':(-1570.,1928.,0.),
    'fence15':(-87.8301,-195.1269,3.9191),
    'fence34':(-1584.3153,1030.6222,.2435),
    'shed99':(-554.5248,-857.3084,1.5081),
    'bench5':(-230.6937,-355.8425,1.9711),
}


YARDS=('fence15','fence34','shed99','bench5')


def survey(site,path):
    changes={}
    with path.open(encoding='utf8') as src:
        for row in csv.DictReader(src):
            key=('detail_'+row['tile'],row['name'],int(row['instance']))
            changes[key]=[np.array([float(row[f'{k}_{a}_cm']) for a in 'xyz'])*.01 for k in ('old','new')]
    if len(changes)!=(13 if site in YARDS else 19):raise ValueError('unexpected tree move count')
    return np.array(SITES[site]),changes


def render(manifest,out,scene,obj,mats,stage,data,rows,lawn,roots,cells,prepare_only=False):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark
    from SoilPreview import ground
    origin=manifest['origin_m']
    if 61 in mats:bark(mats[61],origin).default_value=0.
    if 62 in mats:foliage(mats[62],origin).default_value=0.
    spacing,images=ground(mats[78],data/'textures',rows[78],origin,cells)
    manifest.update(comparison=stage,grass_limit_m=lawn['limit_m'],meadow=lawn,
                    mi78=dict(textures=images),lookup=sha256(cells.read_bytes()).hexdigest())
    manifest['views']={}
    manifest['fixed'].update({k:v['after'] for k,v in manifest.pop('trees').items()})
    site=manifest['site']
    cameras={
        'north':([-22.,-10.,18.58],[-1.5,-11.,7.5],29.),
        'birch':([0.,26.,23.62],[0.,2.,10.],28.),
        'block':([-20.6,26.6,28.56],[1.,4.,10.5],28.),
        'herzen':([24.,-4.,21.16],[-1.,-2.,6.2],28.),
        'fence15':([2.92,-1.0,2.7],[.26,.40,1.04],31.),
        'fence34':([-2.6,1.4,2.34],[.02,.11,1.13],30.),
        'shed99':([-1.8,-2.58,4.82],[.11,.07,2.17],30.),
        'bench5':([1.5,.74,1.37],[0.,-.34,.54],30.),
    }
    eye,aim,lens=cameras[site]
    if site in YARDS:
        # A soft inspection lamp reveals the contact edge in the trunk shadow.
        if site=='fence15' and not {'city_5','city_17'}<=manifest['meshes'].keys():
            raise ValueError('expected both adjacent MI78 sections')
        light=bpy.data.lights.new('Inspection','AREA')
        light.energy=8.*(Vector(eye)-Vector(aim)).length_squared
        light.shape='DISK'
        light.size=1.55
        fill=bpy.data.objects.new('Inspection',light)
        scene.collection.objects.link(fill)
        fill.location=Vector(eye)+Vector((.23,.27,.36))
        fill.rotation_euler=(Vector(aim)-fill.location).to_track_quat('-Z','Y').to_euler()
        manifest['inspection']=dict(watts=light.energy,disc_m=light.size,position=list(fill.location),target=aim)
    if prepare_only:return spacing
    obj.location=eye
    obj.rotation_euler=(Vector(aim)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
    obj.data.lens=lens
    spacing.default_value=36./(manifest['width']*lens)
    manifest['views'][site]=dict(eye=eye,target=aim,lens_mm=lens)
    scene.render.filepath=str(out/(stage+'_'+site+'.jpg'))
    bpy.ops.render.render(write_still=True)
    return spacing


def board(folder,moves,yard=False):
    import shutil
    from SpruceLight import draw_board
    captions={
        'north':'01    Ель №86    /    Дом с двускатной крышей, участок D1',
        'birch':'02    Берёза №24    /    Перенос на 13,70 м в сторону от здания',
        'block':'03    Группа из трёх елей    /    Деревья №5, 8 и 10 у красной крыши',
        'herzen':'04    Улица Герцена    /    Ели №61 и 63 у кирпичного здания',
    }
    titles={'Before':'ДО     /     Деревья сквозь кровлю','After':'ПОСЛЕ     /     Деревья рядом со зданиями'}
    expected={
        'north':{'detail_96/nature_10/86'},
        'birch':{'detail_44/nature_6/24'},
        'block':{'detail_133/nature_8/5','detail_133/nature_10/8','detail_133/nature_8/10'},
        'herzen':{'detail_132/nature_10/61','detail_132/nature_9/63'},
    }
    if yard:
        titles={'Before':'ДО     /     Пересечения во дворах','After':'ПОСЛЕ     /     Деревья перенесены'}
        captions={
            'fence15':'01    Дерево №24 у ограды    /    Перенос на 4,44 м',
            'fence34':'02    Дерево №1 у ограды    /    Перенос на 7,21 м',
            'bench5':'03    Берёза №6 у скамьи    /    Перенос на 12,02 м',
            'shed99':'04    Берёза №9 между постройками    /    Перенос на 6,26 м',
        }
        expected={
            'fence15':{'detail_15/nature_5/24'},
            'fence34':{'detail_34/nature_5/1'},
            'bench5':{'detail_5/nature_6/6'},
            'shed99':{'detail_99/nature_5/9'},
        }
    _,changes=survey(next(iter(captions)),moves)
    sites,lookup,common={}, {}, {}
    for site in captions:
        stages={}
        for i,key in enumerate(titles):
            source=folder/site/key
            m=json.loads((source/'manifest.json').read_bytes())
            if m.pop('comparison')!=key or m['site']!=site or list(m['views'])!=[site]:
                raise ValueError('unexpected comparison, site or camera')
            if len(m['fixed'])!=(6 if site=='north' else 0):
                raise ValueError('previous six spruce placements must be retained')
            sha=m.pop('lookup')
            if lookup.setdefault(key,sha)!=sha:raise ValueError('lookup changed between sites')
            roots=m.pop('relocated')
            if not expected[site].issubset(roots):raise ValueError('missing target tree')
            for name,xyz in roots.items():
                tile,mesh,index=name.split('/')
                if not np.allclose(xyz,changes[tile,mesh,int(index)][i],atol=1.e-5,rtol=0):
                    raise ValueError('wrong position for '+name)
            stages[key]=roots
            if sites.setdefault(site,m)!=m:
                raise ValueError('camera, geometry, light or other scene setting changed')
            for item in ('source','width','samples','seed'):
                if common.setdefault(item,m[item])!=m[item]:raise ValueError(item)
            (folder/key).mkdir(exist_ok=True)
            shutil.copyfile(source/f'{key}_{site}.jpg',folder/key/f'{key}_{site}.jpg')
        if stages['Before'].keys()!=stages['After'].keys():raise ValueError('different tree sets')
        sites[site]['positions_m']=stages
    if lookup['Before']==lookup['After']:raise ValueError('expected updated MI78 lookup')
    common.update(sites=sites,lookup_sha256=lookup,moves_sha256=sha256(moves.read_bytes()).hexdigest(),
                  triangles={s:m['triangles'] for s,m in sites.items()})
    heading,filename,count=('Дворы','Yards.jpg','Четыре из 13') if yard else ('Деревья у зданий','Trees.jpg','Семь из 19')
    draw_board(folder,common,titles,captions,heading,filename,
               f'P35M    /    {count} перенесённых деревьев. В каждой паре совпадают камера, свет и геометрия моделей.',
               'Изменены позиции деревьев и карта подстилки MI78.',
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('moves',type=Path)
    cli.add_argument('--yard',action='store_true',help='Compare yard positions using YardMoves.csv')
    options=cli.parse_args()
    board(options.folder,options.moves,options.yard)
