"""D1 meadow preview and validation after NorthGrass.cpp and ForestCells.py.
From unreal/ with the same P35M inputs as NorthGrass.py and SoilPreview.py:
d=Saved/VergeGrass
"$d/NorthGrass" Content/PosadkaData/runtime/flora.bin "$d/GrassStream.csv" "$d/Before.json" "$d/After.json"
for stage in Before After; do
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --out "$d/Grass/$stage" --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --porches Saved/VergeCheck/After --soil "$stage" --meadow "$d/$stage.json" --tree-cells Saved/TreeClear/t_tree_cells.png --grass-sites Saved/TreeClear/Sites.csv --width 704 --samples 18 --instances 90 --ev .45
done
python3 -B Tests/NorthGrassViews.py "$d/Grass"
Map data © OpenStreetMap contributors, ODbL 1.0. Modelled vegetation, not a survey.
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from collections import Counter
from SpruceLight import draw_board


def verify(folder):
    records = []
    for name in ('Before','After'):
        data = json.loads((folder/name/'manifest.json').read_bytes())
        if data.pop('comparison')!=name or not data.get('tree_texture_sha256'):
            raise ValueError('soil setup')
        details = data['meadow']
        source = (folder.parent/(name+'.json')).read_bytes()
        if not details.get('sites_sha256') or details['instances_sha256']!=sha256(source).hexdigest():
            raise ValueError('missing site or flora provenance')
        models = {k:data['meshes'].pop(k) for k in list(data['meshes']) if k.startswith('tuft_')}
        plants = Counter(tuple(values) for values in json.loads(source))
        meadow = {k:details.pop(k) for k in ('exported','visible','instances_sha256')}
        if sum(q['instances'] for q in models.values())!=meadow['visible']:
            raise ValueError('mismatched blade count')
        records.append((data,plants,dict(meadow,models=models,scene_triangles=data.pop('triangles'))))
    before,plants,src = records[0]
    after,extra,dst = records[1]
    if before!=after:
        raise ValueError('camera, lighting, site table or static geometry mismatch')
    if plants-extra or not extra-plants or max(extra.values())!=1:
        raise ValueError('changed source plant or duplicate')
    for key,v in src['models'].items():
        if v['sha256']!=dst['models'][key]['sha256']:
            raise ValueError('meadow geometry changed')
    before['triangles']=dst['scene_triangles']
    before['stages']=dict(Before=src,After=dst)
    print(len(extra-plants),'added to C++ export,',dst['visible']-src['visible'],'inside camera windows,',
          before['stem_count'],'unchanged tree origins')
    return before


def main(folder):
    data = verify(folder)
    captions = {'bend':'01    Поворот Молодёжной    /    Вид с проезжей части',
                'stand':'02    С уровня водителя    /    Дальний край обочины',
                'moved':'03    Ель №86    /    Участок за домом',
                'lane':'04    Подъезд по дороге 151    /    У ограды',
                'under':'05    Ель №85    /    Под нижними ветвями',
                'foot':'06    Ель №85    /    Просвет у ствола'}
    if set(captions)!=set(data['views']):
        raise ValueError('unexpected camera set')
    titles = {'Before':'ДО     /     Исходная трава','After':'ПОСЛЕ     /     Досадка на обочине'}
    draw_board(folder,data,titles,captions,'Молодёжная, трава у дороги','NorthGrass.jpg',
               'Те же камеры, деревья и свет. Контрольные кадры у корней сняты с мягкой подсветкой.',
               'P35M и позиции из C++ в радиусе 26 м. Художественная посадка.',
               'BC-сжатия',grouped=True)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    main(cli.parse_args().folder)
