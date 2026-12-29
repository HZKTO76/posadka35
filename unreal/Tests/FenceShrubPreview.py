"""Dry shrub clearance at two profiled fences. Run from unreal/ after exporting
the FenceFixPreview inputs plus Saved/FenceShrub/ShrubMoves.csv.

d=Saved/FenceShrubPreview
mkdir -p "$d"
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
flora=Content/PosadkaData/runtime/flora.bin
"$d/Flora" "$flora" --json -1584.3153 1030.6222 -1586.2266 1007.9867 -1577.0522 1029.1236 -1592.1169 1013.1763 "$d/fence34.json"
"$d/Flora" "$flora" --json -87.8301 -195.1269 "$d/fence15.json"
for site in fence34 fence15; do
    for stage in Before After; do
        blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/TreePreview/Porches --soil "$stage" --meadow "$d/$site.json" --tree-cells Saved/FenceFinal4/t_tree_cells.png --tree-clear "$site" --tree-moves Saved/TreeYard/YardMoves.csv --fences Saved/Fences --fence-metal Content/Python/Fence --fence-branches Saved/FenceFinal4/BranchMoves.csv --fence-shrubs Saved/FenceShrub/ShrubMoves.csv --width 688 --samples 16 --instances 38 --ev .15 --out "$d/Final/$site/$stage"
    done
done
python3 -B Tests/FenceShrubPreview.py "$d/Final" Saved/FenceShrub/ShrubMoves.csv Saved/FenceFinal4/BranchMoves.csv Saved/FenceFinal4/t_tree_cells.png

The four corrected spruce placements and MI78 lookup are fixed. The unchanged
'four' view can be checked against the previous FenceFixPreview After pass by
appending --reference Saved/FenceFixPreview/Needles/Updated/After.
P35M geometry in Blender Cycles without UE, wind, Nanite or BC compression.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""


from pathlib import Path
from hashlib import sha256
import csv,json
import numpy as np

VIEWS={
    'fence34':{
        'four':([-1584.17,1011.65,2.62],[-1586.31,1009.06,1.34],31.),
        'close':([-1585.35,1009.80,1.69],[-1586.60,1009.158,1.447],44.),
        'zero':([-1579.405,1028.98,1.63],[-1578.27,1030.775,.993],32.),
        'three':([-1592.74,1028.64,1.58],[-1591.07,1027.45,1.1],36.),
        'one':([-1589.73,1020.54,1.25],[-1591.06,1021.38,.89],36.),
    },
    'fence15':{
        'large':([-77.97,-208.45,5.64],[-75.58,-207.58,4.98],30.),
        'small':([-91.86,-178.2,5.15],[-90.22,-178.92,4.75],36.),
    }
}

def shrubs_at(path,site):
    with path.open(encoding='utf8') as f:
        rows=list(csv.DictReader(f))
    moves={('detail_'+r['tile'],r['name'],int(r['instance'])):
           [np.array([float(r[stage+'_'+k+'_cm']) for k in 'xyz'])*.01 for stage in ('old','new')]
           for r in rows}
    selected={k:v for k,v in moves.items() if k[0]=='detail_'+site[5:]}
    expected={('detail_15','nature_0',46),('detail_15','nature_1',29),
              ('detail_34','nature_1',1),*(('detail_34','nature_0',i) for i in (0,2,3))}
    if len(moves)!=len(rows) or set(moves)!=expected:
        raise ValueError('expected six reviewed shrub movements')
    if any(not np.isfinite(pair).all() for pair in selected.values()):raise ValueError('invalid position')
    return selected


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def verify(folder,site,path,branches,cells):
    from FenceFixPreview import movements
    shrubs=shrubs_at(path,site)
    spruces=movements(branches,site)
    ground='city_15' if site=='fence15' else 'city_25'
    common=None
    stages={}
    for i,stage in enumerate(('Before','After')):
        m=json.loads((folder/site/stage/'manifest.json').read_bytes())
        if (m.pop('comparison')!=stage or m['site']!=site or tuple(m['views'])!=tuple(VIEWS[site])
                or not m['camera_backface_culling'] or ground not in m['meshes']
                or m['lookup']!=digest(cells) or m['shrubs_sha256']!=digest(path)
                or m['spruces_sha256']!=digest(branches)):
            raise ValueError('unexpected shrubs, lookup, site or views')
        for view,(eye,target,lens) in VIEWS[site].items():
            c=m['views'][view]
            for field,expected in (('eye',eye),('target',target)):
                point=np.asarray(c[field])*[-1.,1.,1.]+m['origin_m']
                if not np.allclose(point,expected,rtol=0,atol=1e-6) or c['lens_mm']!=lens:
                    raise ValueError('unexpected camera')
        for key,(old,new) in spruces.items():
            # The inspected fence in tile 15 is outside the 38 m plant radius of spruce 3.
            if np.linalg.norm(old[:2]-m['origin_m'][:2])>m['tree_limit_m']:continue
            if not np.allclose(m['relocated']['/'.join(map(str,key))],new,rtol=0,atol=1e-5):
                raise ValueError('a corrected spruce moved')
        stages[stage]={}
        for key,positions in shrubs.items():
            label='/'.join(map(str,key))
            pos=m['relocated'].pop(label)
            if not np.allclose(pos,positions[i],rtol=0,atol=1e-5):
                raise ValueError('incorrect shrub placement')
            stages[stage][label]=pos
        if common and common!=m:raise ValueError('only shrub locations may vary in a pair')
        common=m
    common['shrubs_m']=stages
    return common


def compare_reference(folder,reference,site):
    from PIL import Image
    base=json.loads((reference/'manifest.json').read_bytes())
    if base['views']['four']!=site['views']['four']:
        raise ValueError('changed camera relative to previous spruce comparison')
    with Image.open(reference/'After_four.jpg') as a, Image.open(folder/'fence34/Before/Before_four.jpg') as b:
        if a.size!=b.size or a.tobytes()!=b.tobytes():raise ValueError('different baseline image')


def boards(folder,path,branches,cells,reference):
    from SpruceLight import draw_board
    from shutil import copyfile
    scenes={k:verify(folder,k,path,branches,cells) for k in VIEWS}
    if reference:compare_reference(folder,reference,scenes['fence34'])
    info={}
    for key in ('source','width','samples','ev','seed','sky','sun','sun_strength','lookup','panel_maps',
                'shrubs_sha256','spruces_sha256'):
        info[key]=scenes['fence34'][key]
        if scenes['fence15'][key]!=info[key]:raise ValueError('different rendering parameters')
    info.update(sites=scenes,triangles=sum(m['triangles'] for m in scenes.values()))
    titles={'Before':'ДО     /     Листья сквозь ограду','After':'ПОСЛЕ     /     Свободный профлист'}
    layouts={
        'Shrubs':{
            'four':'01    Куст №2    /    Пролёт 17, прежний ракурс после переноса ели №4',
            'close':'02    Куст №2    /    Вид вдоль рёбер профлиста',
            'zero':'03    Куст №0    /    Пролёт 6',
            'large':'04    Куст №29    /    Пролёт 44',
        },
        'ShrubsExtra':{
            'three':'05    Куст №3    /    Пролёт 20',
            'one':'06    Куст №1    /    Пролёт 21',
            'small':'07    Куст №46    /    Пролёт 54',
        }
    }
    for name,captions in layouts.items():
        dest=folder/name
        for stage in titles:
            (dest/stage).mkdir(parents=True,exist_ok=True)
            for view in captions:
                site,=[k for k in VIEWS if view in VIEWS[k]]
                file=Path(stage)/f'{stage}_{view}.jpg'
                copyfile(folder/site/file,dest/file)
        draw_board(dest,dict(info,views=list(captions)),titles,captions,'Кусты у ограды',name+'.jpg',
                   'P35M    /    В каждой паре меняется только положение кустов. Камеры, свет, профлист и ели совпадают.',
                   'Без Nanite. Проверка в движке впереди.','BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    for arg in ('folder','path','branches','cells'):parser.add_argument(arg,type=Path)
    parser.add_argument('--reference',type=Path)
    boards(**vars(parser.parse_args()))
