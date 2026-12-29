"""P35M field, surrounding tiles and UE flora, diagnostic Cycles rendering.
From unreal/ after PitchSurvey.py, ForestCells.py (current and --before-pitch),
the six shrub adjustments and the same Near spruce exports as FenceFixPreview:

d=Saved/Pitch
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
for stage in Before After; do
    mode=--before-pitch
    cells="$d/Before/t_tree_cells.png"
    if [ "$stage" = After ]; then mode=--json; cells="$d/t_tree_cells.png"; fi
    "$d/Flora" Content/PosadkaData/runtime/flora.bin "$mode" -531 -26 -590 -47 -590 -17 -472 -10 -472 -40 "$d/$mode.json"
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Near --soil "$stage" --stadium "$d" --stadium-clear "$d/Removed.csv" --meadow "$d/$mode.json" --tree-cells "$cells" --width 688 --samples 24 --instances 245 --ev .05 --out "$d/Field/$stage"
done
python3 -B Tests/StadiumPreview.py "$d/Field" "$d"

Both variants keep the previous 48 placement changes. Near trees and the union
of five visible P35F samples are fixed per stage, without live UE streaming.
No Nanite, BC compression, wind, weather or game postprocessing.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import csv,json
from hashlib import sha256
from pathlib import Path
import numpy as np

ORIGIN=(-531.,-26.,0.)
CAMERAS={
    'roof':((-537.,-92.,128.),(-531.,-26.,0.),29.5),
    'bank':((-592.,-44.,2.1),(-590.,-32.,.35),26.),
    'track':((-477.,-1.,1.7),(-478.,-12.,.1),28.),
    'gate':((-565.,-25.,1.6),(-579.,-26.,.15),34.),
}

def digest(path):return sha256(path.read_bytes()).hexdigest()

def entries(path):
    with path.open(encoding='utf-8') as fp:
        rows=list(csv.DictReader(fp))
    result={(int(r['tile']),r['name'],int(r['instance'])):r for r in rows}
    if len(result)!=len(rows):raise ValueError('duplicate placements')
    return result

def load(args,world,data,place,vegetation):
    from ForestCells import coordinates
    original=coordinates(args.stadium/'Before'/'Sites.csv')
    final=coordinates(args.stadium/'Sites.csv')
    shrubs=entries(args.stadium/'ShrubMoves.csv')
    clear=entries(args.stadium_clear)
    remove=args.soil=='After' or args.stadium_meshes is not None
    excluded={(world['tiles'][t]['deco'],m,i) for t,m,i in clear}
    if (len(clear)!=31 or len(original)!=50901 or len(final)!=50878 or
        original.keys()-final.keys()!=original.keys()&excluded or
        any(original[k]!=v for k,v in final.items())):raise ValueError('unexpected field placements')
    if digest(args.tree_cells)!=digest((args.stadium if remove else args.stadium/'Before')/'t_tree_cells.png'):
        raise ValueError('inconsistent tree litter')
    tip=np.array(ORIGIN)
    found=set()
    plants={}
    changed=[]
    global_changes=0
    for j,tile in enumerate(world['tiles']):
        center=np.array(tile['center'])*.01
        near=np.linalg.norm(np.maximum(0.,abs(center[:2]-tip[:2])-130.))<=args.instances+20.
        for name in ((tile['mesh'],tile['deco']) if near else ()):
            if not name:continue
            path=data/'meshes'/(name+'.p35')
            if args.stadium_meshes and args.soil=='After' and name in ('city_66','detail_14','detail_66'):
                path=args.stadium_meshes/path.name
            place(path,center[None],np.zeros(1),np.ones((1,3)))
        for group in tile['foliage']:
            mesh=group['mesh']
            for i,(x,y,z,angle,scale) in enumerate(group['instances']):
                key=(j,mesh,i)
                old=np.array([x,y,z])*.01
                if group['trunk']:
                    site=(tile['deco'] or f'tile_{j}',mesh,i)
                    if site not in original:
                        if j!=96:raise ValueError('missing tree outside North survey')
                        continue
                    pos=np.array(original[site])
                elif key in shrubs:
                    pos=np.array([float(shrubs[key]['new_'+k+'_cm']) for k in 'xyz'])*.01
                else:pos=old
                moved=(np.abs(pos-old)>1e-5).any()
                if moved:global_changes+=1
                if (abs(pos[:2]-tip[:2])**2).sum()>args.instances**2:continue
                if moved:changed.append([*key,*pos])
                if key in clear:
                    row=clear[key]
                    target=np.array([float(row[k]) for k in ('x_m','y_m','z_m','yaw','scale')])
                    if not np.allclose([*pos,angle,scale],target,rtol=0,atol=1e-5):
                        raise ValueError('placement changed: '+str(key))
                    found.add(key)
                    if remove:continue
                plants.setdefault(mesh,[]).append([*pos,np.radians(angle),scale,scale,scale])
    if global_changes!=48:raise ValueError("unexpected previous shifts")
    if set(clear)!=found:raise ValueError('incomplete render selection')
    for name,values in plants.items():
        b=np.array(values)
        place(vegetation(name),b[:,:3],b[:,3],b[:,4:])
    meadow=np.array(json.loads(args.meadow.read_bytes()))
    for i,name in enumerate(world['meadow']):
        selected=meadow[meadow[:,6]==i]
        for start in range(0,len(selected),500):
            b=selected[start:start+500]
            place(data/'meshes'/(name+'.p35'),b[:,:3],b[:,3],b[:,[4,4,5]])
    return dict(sites=digest((args.stadium if remove else args.stadium/'Before')/'Sites.csv'),
                global_changes=global_changes,shrubs=digest(args.stadium/'ShrubMoves.csv'),
                meadow=digest(args.meadow),tufts=len(meadow),changes=changed,removed=len(clear) if remove else 0,
                placement_csv=digest(args.stadium_clear),lookup=digest(args.tree_cells))

def render(manifest,out,scene,obj,mats,args,D,M,stadium):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark
    from SoilPreview import ground
    origin=np.array(ORIGIN)
    bark(mats[61],ORIGIN).default_value=0.
    foliage(mats[62],ORIGIN).default_value=0.
    spacing,images=ground(mats[78],D/'textures',M[78],ORIGIN,args.tree_cells)
    manifest.update(stadium=stadium,comparison=args.soil,mi78=images,views={})
    cameras=dict(CAMERAS)
    if args.stadium_meshes:
        from StadiumSurface import DETAIL,surface
        cameras.update(DETAIL)
        if args.stadium_close:cameras={k:cameras[k] for k in ('weld','line')}
        if args.soil=='After':manifest['surface']=surface(mats,Path('Content/Python/Pitch'))
    for key,(eye,aim,lens) in cameras.items():
        a,b=[Vector(((p-origin)*[-1.,1.,1.]).tolist()) for p in (eye,aim)]
        obj.location=a;obj.rotation_euler=(b-a).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens;spacing.default_value=36./(args.width*lens)
        manifest['views'][key]=dict(eye=list(a),target=list(b),lens_mm=lens)
        if args.stadium_meshes and key not in CAMERAS:
            scene.cycles.samples=args.samples+args.samples//2
            manifest['views'][key]['samples']=scene.cycles.samples
        scene.render.filepath=str(out/f'{args.soil}_{key}.jpg')
        bpy.ops.render.render(write_still=True)


def board(folder,inputs):
    from SpruceLight import draw_board
    from collections import Counter
    titles={'Before':'ДО     /     Стволы на поле','After':'ПОСЛЕ     /     Проходы свободны'}
    captions={
        'roof':'01    С высоты    /    Обзор поля и беговой дорожки',
        'bank':'02    Вираж    /    Ель на беговой дорожке',
        'track':'03    Из-за бровки    /    Берёза на стыке покрытий',
        'gate':'04    Перед воротами    /    Кусты и высокая трава',
    }
    expected=Counter(k[1] for k in entries(inputs/'Removed.csv'))
    states={}
    common=None
    for i,stage in enumerate(titles):
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if m.pop('comparison')!=stage or tuple(m['views'])!=tuple(captions):raise ValueError('wrong views')
        patch=inputs if i else inputs/'Before'
        site=m.pop('stadium')
        if (site['sites']!=digest(patch/'Sites.csv') or site['lookup']!=digest(patch/'t_tree_cells.png')
            or site['meadow']!=digest(inputs/('--json.json' if i else '--before-pitch.json'))
            or site['shrubs']!=digest(inputs/'ShrubMoves.csv') or site['placement_csv']!=digest(inputs/'Removed.csv')
            or site['global_changes']!=48 or site['removed']!=31*i or site['tufts']!=16566-5376*i):
            raise ValueError('unexpected foliage export')
        state=states[stage]=dict(forest=site,meshes=m.pop('meshes'),triangles=m.pop('triangles'))
        if state['triangles']!=sum(v['triangles'] for v in state['meshes'].values()):
            raise ValueError('triangle count')
        if common and m!=common:raise ValueError('different camera, ground texture or light')
        common=m
    before,after=states.values()
    if before['forest']['changes']!=after['forest']['changes']:
        raise ValueError('an earlier placement changed')
    if before['meshes'].keys()!=after['meshes'].keys():raise ValueError('different mesh selection')
    for k,source in before['meshes'].items():
        target=after['meshes'][k]
        if source['sha256']!=target['sha256']:raise ValueError('mesh changed: '+k)
        if not k.startswith('tuft_') and source['instances']-target['instances']!=expected[k]:
            raise ValueError('unexpected population change: '+k)
    common.update(stages=states,triangles=[v['triangles'] for v in states.values()],
                  grass_limit_m=[55,55,55,55,100,30],
                  grass_union_xy_m=[[-531,-26],[-590,-47],[-590,-17],[-472,-10],[-472,-40]])
    draw_board(folder,common,titles,captions,'Футбольное поле','Field.jpg',
        'P35M    /    Одинаковые камеры и свет. Покрытие и ворота остались прежними.',
        'Контур OSM от 16.03.2017. Без Nanite и проверки в движке.','BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('inputs',type=Path)
    board(**vars(cli.parse_args()))
