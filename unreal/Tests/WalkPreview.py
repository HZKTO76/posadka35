"""P35M diagnostic on the 2.40 m walkway in city_4. Run from unreal/ after
WalkRoots, WalkGrass and both ForestCells exports (old lookup in Before/, new
at root). Requires the existing ShrubMoves.csv and Saved/PrecisionFinal/P5.

d=Saved/Walk
g++ -std=c++20 -O2 Tests/Flora.cpp -o "$d/Flora"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --before-walk -45 -681 -108 -685 "$d/Before/WalkFlora.json"
"$d/Flora" Content/PosadkaData/runtime/flora.bin --json -45 -681 -108 -685 "$d/WalkFlora.json"
for stage in Before After; do
    src="$d/Before"
    if [ "$stage" = After ]; then src="$d"; fi
    blender -b --factory-startup -t 4 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --edge Saved/SpruceCollar/Edge.txt --spruce-meshes Saved/SpruceCollar/Final/Near --walk "$d" --soil "$stage" --meadow "$src/WalkFlora.json" --tree-cells "$src/t_tree_cells.png" --width 720 --samples 20 --instances 95 --ev .18 --out "$d/Views/$stage"
done
python3 -B Tests/WalkPreview.py "$d/Views" "$d"

Fixed Near spruces and P35F samples at two locations, with the local walk filter
applied only in After. No UE, wind, texture compression or live streaming.
© OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import json
import numpy as np
from StadiumPreview import entries,digest

ORIGIN=(-77.,-683.,0.)
VIEWS={
    'east':((-29.6,-679.2,1.77),(-38.6,-680.26,.67),27.),
    'fir':((-47.1,-682.0,1.52),(-53.8,-681.3,.16),25.),
    'west':((-111.3,-686.56,1.16),(-102.6,-684.8,-.12),25.),
    'tall':((-128.0,-686.0,1.38),(-118.1,-685.16,.09),26.),
}
KEYS={(4,'nature_10',0),(4,'nature_8',54),(4,'nature_6',2),(4,'nature_6',14),(4,'nature_9',50),(4,'nature_10',54)}

def moved(path):
    table=entries(path/'WalkMoves.csv')
    if table.keys()!=KEYS:raise ValueError('unexpected movements')
    return {k:[[float(row[f'{prefix}_{coord}_cm'])*.01 for coord in 'xyz']
               for prefix in ('old','new')] for k,row in table.items()}


def load(args,world,data,place,vegetation,origin=ORIGIN,region=None):
    from ForestCells import coordinates
    folder=args.walk
    source=folder/'Sites.csv'
    if region and args.soil=='Before':source=folder/'Before/Sites.csv'
    sites=coordinates(source)
    changes=moved(folder) if region is None else region
    shrubs=entries(folder/'ShrubMoves.csv')
    state=int(args.soil=='After')
    expected=folder if state else folder/'Before'
    if len(sites)!=50878 or len(shrubs)!=6 or digest(args.tree_cells)!=digest(expected/'t_tree_cells.png'):
        raise ValueError('unexpected source or ground lookup')
    tip=np.array(origin)
    plants,relocated={},{}
    for j,tile in enumerate(world['tiles']):
        base=np.array(tile['center'])*.01
        near=np.linalg.norm(np.maximum(0.,abs(base[:2]-tip[:2])-130.))<=(225. if region else args.instances+5.)
        for name in ((tile['mesh'],tile['deco']) if near else ()):
            if not name:continue
            path=(Path('Saved/PrecisionFinal/P5') if j==18 else data/'meshes')/(name+'.p35')
            place(path,base[None],np.zeros(1),np.ones((1,3)))
        for group in tile['foliage']:
            name=group['mesh']
            for index,(x,y,z,yaw,scale) in enumerate(group['instances']):
                if (x*.01-tip[0])**2+(y*.01-tip[1])**2>(args.instances+40.)**2:continue
                key=(j,name,index)
                p=np.array([x,y,z])*.01
                if group['trunk']:
                    q=sites[tile['deco'] or f'tile_{j}',name,index]
                    if key in changes and region is not None:
                        relocated['/'.join(map(str,key))]=list(q)
                    elif key in changes:
                        before,after=changes[key]
                        if not np.allclose([p,q],[before,after],atol=.00001,rtol=0.):
                            raise ValueError('wrong root position')
                        q=relocated['/'.join(map(str,key))]=changes[key][state]
                    p=np.array(q)
                elif key in shrubs:
                    p=np.array([float(shrubs[key]['new_'+k+'_cm']) for k in 'xyz'])*.01
                if ((p[:2]-tip[:2])**2).sum()<=args.instances**2:
                    plants.setdefault(name,[]).append([*p,np.radians(yaw),scale,scale,scale])
                elif key in changes:raise ValueError('missing target')
    if len(relocated)!=len(changes):raise ValueError('missing root')
    for name,rows in plants.items():
        b=np.array(rows)
        place(vegetation(name),b[:,:3],b[:,3],b[:,4:])
    grass=np.array(json.loads(args.meadow.read_bytes()))
    for k,name in enumerate(world['meadow']):
        selected=grass[grass[:,6]==k]
        for start in range(0,len(selected),500):
            b=selected[start:start+500]
            place(data/'meshes'/(name+'.p35'),b[:,:3],b[:,3],b[:,[4,4,5]])
    return dict(roots=relocated,sites=digest(source),moves=None if region else digest(folder/'WalkMoves.csv'),
                lookup=digest(args.tree_cells),tufts=len(grass),flora=digest(args.meadow),
                shrubs=digest(folder/'ShrubMoves.csv'))


def render(manifest,out,scene,obj,mats,args,D,M,walk,base=ORIGIN,views=VIEWS,centres=None):
    import bpy
    from mathutils import Vector
    from SpruceLight import foliage
    from SpruceBarkViews import bark
    from SoilPreview import ground
    origin=np.array(base)
    bark(mats[61],base).default_value=0.
    foliage(mats[62],base).default_value=0.
    spacing,images=ground(mats[78],D/'textures',M[78],base,args.tree_cells)
    manifest.update(walk=walk,comparison=args.soil,mi78=images,views={},grass_limit_m=[55,55,55,55,100,30],
                    grass_union_xy_m=centres or [[-45,-681],[-108,-685]])
    # Diagnostic fill to make shaded joints visible in both views.
    lamp=bpy.data.lights.new('Inspection','AREA')
    lamp.shape='DISK'
    fill=bpy.data.objects.new('Inspection',lamp)
    scene.collection.objects.link(fill)
    for key,(eye,aim,lens) in views.items():
        a,b=[Vector(((p-origin)*[-1.,1.,1.]).tolist()) for p in (eye,aim)]
        obj.location=a;obj.rotation_euler=(b-a).to_track_quat('-Z','Y').to_euler()
        obj.data.lens=lens;spacing.default_value=36./(args.width*lens)
        d=(b-a).length
        fill.location=a+d*Vector((.12,.09,.20))
        lamp.energy=7.*d*d;lamp.size=.44*d
        fill.rotation_euler=(b-fill.location).to_track_quat('-Z','Y').to_euler()
        manifest['views'][key]=dict(eye=list(a),target=list(b),lens_mm=lens,
            fill_m=list(fill.location),watts=lamp.energy,disc_m=lamp.size)
        scene.render.filepath=str(out/f'{args.soil}_{key}.jpg')
        bpy.ops.render.render(write_still=True)


def board(folder,inputs):
    from SpruceLight import draw_board
    titles={'Before':'ДО     /     Стволы на дорожке','After':'ПОСЛЕ     /     Стволы за краем'}
    captions={
        'east':'01    Берёза №2    /    Соседняя ель №50 также отодвинута от дорожки.',
        'fir':'02    Ель №0    /    Трава, росшая сквозь покрытие, убрана на ширину дорожки.',
        'west':'03    Берёза №14    /    Ствол с левого края кадра теперь стоит на грунте.',
        'tall':'04    Ель №54    /    Ветки перенесённой ели ушли за край дорожки.',
    }
    stages={}
    common=None
    shifts=moved(inputs)
    for idx,stage in enumerate(titles):
        m=json.loads((folder/stage/'manifest.json').read_bytes())
        if m.pop('comparison')!=stage or tuple(m['views'])!=tuple(captions):
            raise ValueError('wrong views')
        for key,(eye,aim,lens) in VIEWS.items():
            c=m['views'][key]
            expected=(np.array([eye,aim])-ORIGIN)*[-1.,1.,1.]
            if not np.allclose([c['eye'],c['target']],expected,atol=.00001,rtol=0.) or c['lens_mm']!=lens:
                raise ValueError('camera drift')
        survey=m.pop('walk')
        patch=inputs if idx else inputs/'Before'
        if (survey['sites']!=digest(inputs/'Sites.csv') or survey['lookup']!=digest(patch/'t_tree_cells.png')
            or survey['flora']!=digest(patch/'WalkFlora.json') or survey['shrubs']!=digest(inputs/'ShrubMoves.csv')
            or survey['moves']!=digest(inputs/'WalkMoves.csv') or survey['tufts']!=7330-113*idx
            or 'city_4' not in m['meshes'] or m['triangles']!=sum(v['triangles'] for v in m['meshes'].values())):
            raise ValueError('unexpected foliage or mesh export')
        if survey['roots']!={'/'.join(map(str,k)):v[idx] for k,v in shifts.items()}:
            raise ValueError('unexpected tree coordinates')
        survey.update(meshes=m.pop('meshes'),triangles=m.pop('triangles'))
        stages[stage]=survey
        if common and m!=common:raise ValueError('mesh, camera or lighting changed')
        common=m
    if stages['Before']['lookup']==stages['After']['lookup']:
        raise ValueError('missing MI78 update')
    a,b=stages.values()
    if a['meshes'].keys()!=b['meshes'].keys():raise ValueError('missing asset')
    delta={f'tuft_{k}':n for k,n in enumerate([25,28,21,36,3,0])}
    for name,old in a['meshes'].items():
        new=b['meshes'][name]
        if (new['sha256']!=old['sha256'] or old['instances']-new['instances']!=delta.get(name,0)
                or old['triangles']*new['instances']!=new['triangles']*old['instances']):
            raise ValueError('unexpected geometry change '+name)
    common.update(stages=stages,triangles=[a['triangles'],b['triangles']])
    draw_board(folder,common,titles,captions,'Дорожка в C3','Walk.jpg',
        'P35M    /    Фиксированные камеры, дневной свет и одинаковая подсветка в каждой паре.',
        'Перенесены четыре ели и две берёзы. Убраны 113 пучков внутри полосы.','BC-сжатия',grouped=True)


if __name__=='__main__':
    import argparse
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    cli.add_argument('inputs',type=Path)
    board(**vars(cli.parse_args()))
