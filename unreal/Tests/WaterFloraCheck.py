"""Cross-check actual C++ output against the fitted MI167 roots.
Option --views assembles a Cycles comparison using the previous fitted-water frames.
Run after WaterFlora.py and WaterFlora.cpp, see Docs/Handoff/WaterFlora.md.
"""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path

from NorthPlants import DATA,check,parts
from SpruceLight import draw_board
from StadiumPreview import digest


def fields(path):
    with path.open(encoding='utf-8') as f:
        return list(csv.DictReader(f))


def root(row):
    return float(row['x_m']),float(row['y_m']),round(float(row['z_m']),6),int(row['type'])


def render(stream,out,removed):
    old=stream/'Views'
    new=out/'Views'
    a,b=[json.loads((folder/'Manifest.json').read_bytes()) for folder in (old,new)]
    before=json.loads((stream/'Flora.json').read_bytes())
    after=json.loads((out/'AfterFlora.json').read_bytes())
    check(digest(stream/'Flora.json')==a.pop('flora') and digest(out/'AfterFlora.json')==b.pop('flora'),'meadow input')
    check(a.pop('tufts')==len(before) and b.pop('tufts')==len(after),'frame seed counts')
    changed=[]
    retained=[]
    for row in before:
        x,y,z,*_,kind=row
        if (x,y,round(z,6),kind) in removed:changed.append(row)
        else:retained.append(row)
    check(after==retained and len(changed)==819,'incorrect meadow change in camera range')
    counts=Counter(r[6] for r in changed)
    models=json.loads((DATA/'runtime/world.json').read_bytes())['meadow']
    cost=sum(counts[i]*sum(len(f) for _,_,f in parts(DATA/'meshes'/(name+'.p35')))
             for i,name in enumerate(models))
    na,nb=a.pop('triangles'),b.pop('triangles')
    check(na['Before']==nb['Before'] and na['After']==nb['After'] and na['common']-nb['common']==cost,
          'non-meadow triangles changed')
    check(a==b,'different cameras, geometry, seed or render settings')
    titles={'Before':'ДО     /     Трава в русле','After':'ПОСЛЕ     /     Открытая вода'}
    views={'arch':'01    Архангельская улица','rail':'02    Железная дорога',
           'lenina':'03    Улица Ленина','bank':'04    Кромка ручья','low':'05    Берег у дороги'}
    check(list(a['views'])==list(views),'camera list')
    ref=json.loads((old/'Pairs.json').read_bytes())['output_sha256']
    for key in views:
        path=old/f'After_{key}.jpg'
        check(digest(path)==ref[path.name],'changed reference')
        (new/f'Before_{key}.jpg').write_bytes(path.read_bytes())
    a.update(triangles=[na['common']+na['After'],nb['common']+nb['After']],
             meadow=[len(before),len(after)],culled_per_model=dict(counts),reduced_triangles=cost,
             manifests=[digest(folder/'Manifest.json') for folder in (old,new)])
    draw_board(new,a,titles,views,'Растительность и вода','WaterFlora.jpg',
        'В обеих сериях русло уже опущено к грунту. Убраны растения P35F с центром на открытой воде.',
        'Исходные P35M и размещения P35F. Камеры и свет одинаковы.')


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/WaterFlora'))
    cli.add_argument('--stream',type=Path,default=Path('Saved/StreamFit'))
    cli.add_argument('--removed',type=Path)
    cli.add_argument('--views',action='store_true')
    opt=cli.parse_args()
    survey=fields(opt.out/'WaterFlora.csv')
    runtime=fields(opt.removed or opt.out/'Removed.csv')
    expected={root(r) for r in survey if int(r['remove'])}
    removed={root(r) for r in runtime}
    check(len(removed)==len(runtime)==6508 and removed==expected,'unexpected runtime exclusion')
    check(len(survey)==6890 and len({root(r)[:2] for r in survey})==len(survey),'projection census')
    wet={root(r) for r in survey if float(r['projected_water_m'])>float(r['ground_m'])}
    check(removed=={p for p in wet if p[3]!=5} and len(wet)==6509,'bank or gravel exposed')
    print('open-water MI194 before',len(expected),'after',len(expected-removed),
          'preserved gravel',len(wet-removed),'preserved covered section',len(survey)-len(wet))
    if opt.views:render(opt.stream,opt.out,removed)


if __name__=='__main__':
    main()
