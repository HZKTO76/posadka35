"""Fixed P35M cameras at Oktyabrskaya Square. Run from unreal/ with CanopyPreview --walk --square.
Tree centres (m) from the actual ForestSites exporter. © OpenStreetMap contributors, ODbL 1.0.
"""
import json
from pathlib import Path
import sys
import numpy as np
import WalkPreview
from StadiumPreview import digest

ORIGIN=(-198.,-104.,0.)
CENTRES=[[-220,-78],[-202,-131]]
VIEWS={
    'avenue':((-219.76,-61.7,1.43),(-219.7,-80.,.85),27.),
    'rink':((-201.23,-105.36,3.15),(-204.5,-122.,1.51),28.),
    'edge':((-222.72,-150.75,3.28),(-210.,-147.64,1.9),28.),
    'square':((-247.,-68.,46.),(-198.,-106.,1.05),26.),
}
KEYS={(15,'nature_'+str(m),i) for m,i in [(8,4),(10,4),(5,6),(5,10),(5,12),(5,43),(5,44),(6,15),(6,34),(9,3)]}


def load(*args):
    return WalkPreview.load(*args,origin=ORIGIN,region=KEYS)


def render(*args):
    return WalkPreview.render(*args,base=ORIGIN,views=VIEWS,centres=CENTRES)


def board(folder):
    from ForestCells import coordinates
    from SpruceLight import draw_board
    titles={'Before':'ДО     /     Деревья на покрытии','After':'ПОСЛЕ     /     Свободные проходы'}
    labels={'avenue':'01    Аллея со стороны площади','rink':'02    Три ствола на площадке',
            'edge':'03    Подход с Ленинградской','square':'04    Общий вид с высоты'}
    root=folder.parent
    bystage={}
    common=None
    maps=[]
    for stage in titles:
        path=root if stage=='After' else root/'Before'
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if m.pop('comparison')!=stage or list(m['views'])!=list(labels):raise ValueError('cameras')
        for key,(eye,aim,lens) in VIEWS.items():
            v=m['views'][key]
            if v['lens_mm']!=lens or not np.allclose([v['eye'],v['target']],(np.array([eye,aim])-ORIGIN)*[-1,1,1],
                                                     atol=1.e-5,rtol=0.):raise ValueError(key)
        block=m.pop('walk')
        maps.append(coordinates(path/'Sites.csv'))
        centres={'/'.join(map(str,k)):list(maps[-1]['detail_15',k[1],k[2]]) for k in KEYS}
        if (block['roots']!=centres or block['sites']!=digest(path/'Sites.csv') or
            block['lookup']!=digest(path/'t_tree_cells.png') or block['flora']!=digest(path/'Flora.json') or
            block['shrubs']!=digest(root/'ShrubMoves.csv') or 'city_15' not in m['meshes']):
            raise ValueError('placement or mesh mismatch')
        if m['triangles']!=sum(v['triangles'] for v in m['meshes'].values()):
            raise ValueError('wrong mesh budget')
        if not {'city_5','city_12','city_15'}.issubset(m['meshes']):raise ValueError('missing ground or pavement')
        block.update(meshes=m.pop('meshes'),triangles=m.pop('triangles'))
        bystage[stage]=block
        if common and common!=m:raise ValueError([k for k in m if common[k]!=m[k]])
        common=m
    a,b=maps
    if a.keys()!=b.keys() or {key for key in a if a[key]!=b[key]}!={('detail_15',t,i) for _,t,i in KEYS}:
        raise ValueError('unexpected tree moves')
    left,right=bystage.values()
    if (left['tufts'],right['tufts'])!=(8702,6850):raise ValueError('unexpected meadow population')
    counts={f'tuft_{i}':n for i,n in enumerate([463,423,433,477,56,0])}
    if left['meshes'].keys()!=right['meshes'].keys():raise ValueError('different asset sets')
    for key,v in left['meshes'].items():
        other=right['meshes'][key]
        if (other['sha256']!=v['sha256'] or v['instances']-other['instances']!=counts.get(key,0) or
            v['triangles']*other['instances']!=other['triangles']*v['instances']):
            raise ValueError('unexpected change '+key)
    common.update(stages=bystage,triangles=[left['triangles'],right['triangles']])
    draw_board(folder,common,titles,labels,'Октябрьская площадь','Square.jpg',
        'Перенесены десять деревьев. Убрана трава на мощении. Камеры и освещение сохранены.',
        'Покрытие и подходы из игровых P35M. Высота и состояние на местности требуют сверки.','BC-сжатия',grouped=True)


if __name__=='__main__':board(Path(sys.argv[1]))
