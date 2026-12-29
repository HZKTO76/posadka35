"""Fixed cameras on city_15 concrete in P35M. © OpenStreetMap contributors, ODbL 1.0."""
from copy import copy
import json
from pathlib import Path
import sys
import numpy as np
from SquarePreview import ORIGIN,KEYS,CENTRES
import WalkPreview

VIEWS={
    'joint':((-207.82,-101.26,.62),(-207.52,-102.51,.365),43.),
    'ramp':((-201.32,-101.28,1.085),(-203.25,-102.32,.615),32.),
    'access':((-202.23,-99.23,2.24),(-202.58,-103.1,.72),32.),
}


def load(args,world,data,place,vegetation):
    # Keep the same final ground and vegetation in both views.
    final=copy(args)
    final.soil='After'
    def override(path,*a):
        if path.stem=='city_15' and args.soil=='After':
            path=args.paving/path.name
        place(path,*a)
    return WalkPreview.load(final,world,data,override,vegetation,origin=ORIGIN,region=KEYS)


def render(*args):
    return WalkPreview.render(*args,base=ORIGIN,views=VIEWS,centres=CENTRES)


def board(folder):
    from SpruceLight import draw_board
    titles={'Before':'ДО     /     Открытые просветы','After':'ПОСЛЕ     /     Торцы по рельефу'}
    labels={'joint':'01    Стык на перепаде высоты','ramp':'02    Вид вдоль кромки',
            'access':'03    Подход со стороны аллеи'}
    common=None
    stages={}
    for stage in titles:
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if m.pop('comparison')!=stage or list(m['views'])!=list(labels):raise ValueError('cameras')
        for key,(eye,aim,lens) in VIEWS.items():
            v=m['views'][key]
            if v['lens_mm']!=lens or not np.allclose([v['eye'],v['target']],(np.array([eye,aim])-ORIGIN)*[-1,1,1],
                                                     atol=1.e-5,rtol=0.):raise ValueError(key)
        if m['triangles']!=sum(v['triangles'] for v in m['meshes'].values()):
            raise ValueError('wrong mesh budget')
        if not {'city_5','city_12','city_15'}.issubset(m['meshes']):raise ValueError('missing terrain')
        stages[stage]=dict(city_15=m['meshes'].pop('city_15'),triangles=m.pop('triangles'))
        if common and common!=m:raise ValueError([k for k in m if common[k]!=m[k]])
        common=m
    base,patched=stages.values()
    if (base['city_15']['triangles']!=66409 or patched['city_15']['triangles']!=67237 or
        patched['triangles']-base['triangles']!=828):raise ValueError('unexpected city_15 geometry')
    common.update(stages=stages,triangles=[base['triangles'],patched['triangles']])
    draw_board(folder,common,titles,labels,'Октябрьская площадь','Paving.jpg',
        'Добавлены торцы покрытия. Камеры, освещение, грунт, деревья и трава сохранены.',
        'Игровые P35M и P35F. Высоты на местности требуют сверки.','BC-сжатия',grouped=True)


if __name__=='__main__':board(Path(sys.argv[1]))
