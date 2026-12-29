"""Three reproducible road views on actual P35M geometry. From unreal/:
blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/CanopyPreview.py -- --after Saved/North/Canopy/After.txt --out Saved/North/TreeRenders
python3 -B Tests/CanopyBoard.py Saved/North/TreeRenders
Use --spruce Before|After and --spruce-meshes for a fixed-position spruce asset comparison.
Use --edge Edge.txt to compare yard tree positions with fixed --after roots and Near spruces.
Add --spruce-light to --edge to render three MI62 states at the final six root positions.
Or use --spruce-bark PATH for three MI61 states, with original --spruce-meshes and new bark meshes at PATH.
For dry snag comparisons use --spruce-collar Before|After with --edge and the respective --spruce-meshes path.
The scene loading and diagnostic shaders follow Tests/StationPreview.py.
© OpenStreetMap contributors, ODbL 1.0.
"""
import sys,json,math,argparse,hashlib,struct,csv
from pathlib import Path
import bpy
from mathutils import Vector
import numpy as np
D=Path('Content/PosadkaData')
W=json.loads((D/'runtime/world.json').read_bytes());M=json.loads((D/'materials.json').read_bytes())
def source(fname):
    raw=fname.read_bytes();fs=struct.unpack_from('<4s2I',raw);assert fs[:2]==(b'P35M',1)
    off=12
    for k in range(fs[2]):
        i,n,c=struct.unpack_from('<3I',raw,off);off+=12
        a=np.frombuffer(raw,'<f4',n*9,off).reshape(n,9)
        col=np.frombuffer(raw,'u1',n*36,off).reshape(n,36)[:,32:]
        off+=36*n;f=np.frombuffer(raw,'<u4',c,off).reshape(-1,3);off+=4*c
        assert np.max(f)<n
        yield k,i,a[:,:3],a[:,3:6],a[:,6:8],col,f
    assert off==len(raw)


parser=argparse.ArgumentParser()
parser.add_argument('--after',type=Path,required=True,help='3 replacements, mesh instance X Y Z in cm')
parser.add_argument('--out',type=Path,required=True)
parser.add_argument('--porches',type=Path,default=Path('Saved/Porches/g++-out/After'))
parser.add_argument('--north',type=Path,default=Path('Saved/North'))
parser.add_argument('--width',type=int,default=864)
parser.add_argument('--samples',type=int,default=24)
parser.add_argument('--instances',type=float,default=165.)
parser.add_argument('--ev',type=float,default=.45)
parser.add_argument('--spruce',choices=('Before','After'),help='Keep all three corrected roots and use the supplied conifer meshes')
parser.add_argument('--spruce-meshes',type=Path,default=Path('Saved/Spruce/Near'))
parser.add_argument('--stand-only',action='store_true',help='Only render the conifer stand for a forced LOD comparison')
parser.add_argument('--edge',type=Path,help='Compare three further yard placements with Near spruces, previous three roots fixed')
parser.add_argument('--spruce-light',action='store_true',help='Use final --edge positions for the spruce shading comparison')
parser.add_argument('--spruce-bark',type=Path,help='Revised Near spruce P35M files for the bark material comparison')
parser.add_argument('--spruce-collar',choices=('Before','After'),help='View the branch collars in --spruce-meshes')
parser.add_argument('--soil',choices=('Before','After'),help='Preview MI78 and streamed terrain near the spruces')
parser.add_argument('--tree-cells',type=Path,help='Use a specific ForestCells.py PNG in --soil After')
parser.add_argument('--walk',type=Path,help='Six C3 roots with Before and After site exports')
parser.add_argument('--square',action='store_true',help='Use --walk with the Oktyabrskaya Square sites and cameras')
parser.add_argument('--paving',type=Path,help='Compare a replacement city_15.p35 with --square')
parser.add_argument('--stadium',type=Path,help='Existing forest sites and shrubs for the stadium cameras')
parser.add_argument('--stadium-clear',type=Path,help='CSV for the stadium clearance paired comparison')
parser.add_argument('--stadium-meshes',type=Path,help='Override P35M files for a fixed cleared stadium comparison')
parser.add_argument('--stadium-close',action='store_true',help='Only the goal joint and grass for extra sampling')
parser.add_argument('--north-end',type=Path,help='Compare city_95 from Before/After subdirectories at node 207 using --soil')
parser.add_argument('--tree-clear',choices=('north','birch','block','herzen','fence15','fence34','shed99','bench5'),help='Compare tree placements at a roof or in a yard')
parser.add_argument('--fences',type=Path,help='Use Before/After MI79 exports for a fence15 or fence34 comparison')
parser.add_argument('--fastener-only',action='store_true',help='Render the reference washer on fence15 only')
parser.add_argument('--fence-branches',type=Path,help='Compare spruce positions at the revised fence15 or fence34 profile')
parser.add_argument('--fence-shrubs',type=Path,help='Compare shrubs at fixed --fence-branches final positions')
parser.add_argument('--fence-metal',type=Path,help='Directory of revised dry FenceBase and FenceNormal maps')
parser.add_argument('--tree-moves',type=Path,help='CSV of final tree positions for --tree-clear')
parser.add_argument('--meadow',type=Path,help='Tests/Flora.cpp --json for the soil cameras')
parser.add_argument('--grass-sites',type=Path,help='Use final tree positions in the D1 meadow comparison')
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
diagnostics=sum(map(bool,(args.spruce_light,args.spruce_bark,args.spruce_collar,args.soil)))
if args.soil and not args.meadow:parser.error('--soil requires --meadow')
if diagnostics>1:parser.error('choose a single spruce comparison')
if diagnostics and not args.edge:parser.error('spruce comparisons require final --edge positions')
if args.north_end and (not args.soil or args.instances!=90.):
    parser.error('--north-end requires --soil and --instances 90 to include both terrain sections')
if args.grass_sites and (not args.soil or args.north_end or args.tree_clear or not args.tree_cells):
    parser.error('D1 grass comparison needs --soil and --tree-cells, without --north-end or --tree-clear')
tip=np.array([-1428.3,-1107.,0.] if args.north_end else [-1572.,-1222.,0.])
if args.paving and not args.square:parser.error('--paving requires --square')
if args.square and not args.walk:parser.error('--square requires --walk')
if args.walk:
    if (not args.soil or not args.tree_cells or args.north_end or args.tree_clear or args.grass_sites
            or args.stadium or args.stadium_meshes):
        parser.error('--walk requires --soil and --tree-cells as a separate comparison')
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    if args.paving:import PavingPreview as WalkPreview
    elif args.square:import SquarePreview as WalkPreview
    else:import WalkPreview
    tip=np.array(WalkPreview.ORIGIN)
if args.stadium_close and not (args.stadium and args.stadium_meshes):
    parser.error('--stadium-close requires --stadium and --stadium-meshes')
if args.stadium:
    if not args.soil or not args.stadium_clear or not args.tree_cells or args.tree_clear or args.grass_sites or args.north_end:
        parser.error('--stadium needs --stadium-clear, --tree-cells and --soil as a separate comparison')
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    import StadiumPreview
    tip=np.array(StadiumPreview.ORIGIN)
moves={}
panel=None
if args.fastener_only and (not args.fences or args.tree_clear!='fence15' or args.soil!='After'):
    parser.error('--fastener-only needs --fences, --tree-clear fence15 and --soil After')
branches={}
if args.fence_branches:
    if not args.fences or args.tree_clear not in ('fence15','fence34'):
        parser.error('--fence-branches requires --fences and --tree-clear fence15 or fence34')
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from FenceFixPreview import movements
    branches=movements(args.fence_branches,args.tree_clear)
shrubs={}
if args.fence_shrubs:
    if not branches:parser.error('--fence-shrubs requires --fence-branches')
    from FenceShrubPreview import shrubs_at
    shrubs=shrubs_at(args.fence_shrubs,args.tree_clear)
if args.fences:
    if args.tree_clear not in ('fence15','fence34') or not args.fence_metal:
        parser.error('--fences needs --tree-clear fence15 or fence34 and --fence-metal')
    panel='detail_'+args.tree_clear[5:]
if args.tree_clear:
    if args.north_end or not args.soil or not args.tree_moves or not args.tree_cells:
        parser.error('--tree-clear requires --soil, --tree-moves and --tree-cells')
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from TreePreview import survey
    tip,moves=survey(args.tree_clear,args.tree_moves)
    if branches and not shrubs and args.tree_clear=='fence15':tip=next(iter(branches.values()))[0]
rot=np.diag([-1.,1.,1.])
with (args.north/'Plants.csv').open() as f:
    omit={(r['tile'],r['mesh'],int(r['instance'])) for r in csv.DictReader(f) if r['skip']=='1'}
if len(omit)!=8:raise ValueError('north plant selection')
def placements(path,expected):
    result={}
    for line in path.read_text().splitlines():
        if not line.strip():continue
        mesh,i,x,y,z=line.split()
        key=('detail_96',mesh,int(i))
        pos=np.array([float(x),float(y),float(z)])*.01
        if key in result or not np.isfinite(pos).all():raise ValueError(f'invalid placement {path} {key}')
        result[key]=pos
    if result.keys()!={('detail_96',*tree) for tree in expected}:
        raise ValueError(f'unexpected placements {path}')
    return result


shifts=placements(args.after,[('nature_9',96),('nature_10',65),('nature_10',66)])
fixed={}
if args.edge:
    if args.spruce or args.stand_only:parser.error('--edge is a separate pair of scenes')
    fixed,shifts=shifts,placements(args.edge,[('nature_9',i) for i in (69,100,104)])
if args.walk or args.stadium or args.north_end or (args.tree_clear and args.tree_clear!='north'):
    # The six earlier relocations are outside these views.
    if any(np.linalg.norm(p[:2]-tip[:2])<=args.instances for p in (*fixed.values(),*shifts.values())):
        raise ValueError('check distance to the six earlier tree movements')
    shifts.clear()
    fixed.clear()
out=args.out
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.render.threads_mode='FIXED';scene.render.threads=4 if args.spruce or args.edge else 3
scene.cycles.device='CPU';scene.cycles.samples=args.samples
scene.cycles.use_denoising=False
scene.cycles.use_adaptive_sampling=False
scene.cycles.max_bounces=4;scene.cycles.diffuse_bounces=2;scene.cycles.glossy_bounces=1
scene.cycles.transparent_max_bounces=20
scene.cycles.seed=205
scene.cycles.sample_clamp_indirect=2.5
scene.cycles.blur_glossy=1.0
scene.cycles.use_fast_gi=True;scene.cycles.ao_bounces=1;scene.cycles.ao_bounces_render=1
scene.render.resolution_x=args.width;scene.render.resolution_y=round(args.width*9/16)
scene.render.resolution_percentage=100
scene.render.image_settings.file_format='JPEG';scene.render.image_settings.quality=96;scene.render.image_settings.color_mode='RGB'
scene.render.use_persistent_data=True
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=args.ev
world=scene.world=bpy.data.worlds.new('Day')
world.use_nodes=True
sky=world.node_tree.nodes.new('ShaderNodeTexSky')
sky.sky_type='NISHITA';sky.sun_disc=False
sky.sun_elevation=math.radians(39.)
sky.sun_rotation=math.radians(217.)
sky.air_density=1.1;sky.dust_density=1.2
bg=world.node_tree.nodes.get('Background')
world.node_tree.links.new(sky.outputs['Color'],bg.inputs[0]);bg.inputs[1].default_value=.39
sun=bpy.data.lights.new('Sun','SUN');sun.energy=3.4;sun.angle=math.radians(4.)
sun.color=(1.,.945,.875)
sunobj=bpy.data.objects.new('Sun',sun);scene.collection.objects.link(sunobj)
sunobj.rotation_euler=Vector((-.62,.83,-.95)).to_track_quat('-Z','Y').to_euler()

mats={};sources={};assets={};total=0
def load(path):
    path=Path(path)
    if path not in assets:
        assets[path]=list(source(path))
        sources[path.stem]={'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'instances':0,'triangles':0}
    return assets[path]

def shader(mi,profile=False,special=None):
    key=special or ('panel' if profile else mi)
    if key in mats:return mats[key]
    row=M[mi]
    m=mats[key]=bpy.data.materials.new(f'MI_{key}')
    m.use_nodes=True
    tree=m.node_tree;connect=tree.links.new;add=tree.nodes.new;bs=tree.nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=row['roughness']
    bs.inputs['Metallic'].default_value=row['metallic']
    vc=add('ShaderNodeVertexColor');vc.layer_name='Source'
    color=vc.outputs['Color']
    def mix(a,b,mode='MULTIPLY',x=1.):
        fx=add('ShaderNodeMixRGB');fx.blend_type=mode
        if isinstance(x,float):fx.inputs[0].default_value=x
        else:connect(x,fx.inputs[0])
        connect(a,fx.inputs[1])
        if isinstance(b,tuple):fx.inputs[2].default_value=(*b,1.)
        else:connect(b,fx.inputs[2])
        return fx.outputs[0]
    def tex(key,normal=False):
        t=add('ShaderNodeTexImage');t.image=bpy.data.images.load(str(D/'textures'/(row[key]+'.png')),check_existing=True)
        if normal:t.image.colorspace_settings.name='Non-Color'
        return t
    if row['base']:
        t=tex('base')
        if row.get('ground'):
            # Source RGB are regional masks here rather than vertex albedo.
            mask=add('ShaderNodeSeparateXYZ');connect(color,mask.inputs[0])
            base=mix(t.outputs[0],(.60,.84,.67))
            yard=mix(tex('yardBase').outputs[0],(.44,.43,.44))
            mud=mix(tex('mudBase').outputs[0],(.58,.54,.50))
            turf=mix(base,yard,'MIX',.40)
            color=mix(turf,mud,'MIX',mask.outputs[0])
            color=mix(color,(.80,.80,.80),'MULTIPLY',mask.outputs[1])
        else:color=mix(t.outputs[0],color)
        if row['type']=='Cutout':
            gate=add('ShaderNodeMath');gate.operation='GREATER_THAN'
            gate.inputs[1].default_value=.30 if row.get('canopy') else .33
            connect(t.outputs[1],gate.inputs[0]);connect(gate.outputs[0],bs.inputs['Alpha'])
    if row['normal']:
        t=tex('normal',True);n=add('ShaderNodeNormalMap');n.inputs[0].default_value=.8
        connect(t.outputs[0],n.inputs['Color']);connect(n.outputs[0],bs.inputs['Normal'])
    if row.get('roadSurface')=='road':bs.inputs['Roughness'].default_value=.714
    if row.get('roadSurface')=='mark':color=mix(color,(4.1,4.1,4.1))
    connect(color,bs.inputs['Base Color'])
    return m

SPRUCE=('nature_8','nature_9','nature_10')
def vegetation(name):
    use_near=(args.spruce=='After' or args.edge) and name in SPRUCE
    return (args.spruce_meshes if use_near else D/'meshes')/(name+'.p35')

def place(path,centers,yaw,scales):
    global total
    count=len(yaw)
    if not count:return
    matrices=np.zeros((count,3,3))
    c=np.cos(yaw);s=np.sin(yaw)
    matrices[:,0,0]=c;matrices[:,1,1]=c
    matrices[:,1,0]=-s;matrices[:,0,1]=s;matrices[:,2,2]=1.
    matrices=matrices*scales[:,:,None]@rot
    sections=load(path);report=sources[path.stem]
    report['instances']+=count
    for k,i,positions,normals,coords,col,faces in sections:
        vert=((positions*.01)@matrices+((centers-tip)@rot)[:,None,:]).reshape(-1,3)
        # After the UE-to-Blender reflection, project triangles have outward winding.
        ind=(faces[None]+np.arange(count)[:,None,None]*len(positions)).astype(np.int32).reshape(-1,3)
        uv=np.tile(coords,(count,1));uv[:,1]=1.-uv[:,1]
        rgba=np.tile(col,(count,1)).astype('f')/255.
        if M[i].get('meadow'):
            t=np.clip((1.-uv[:,1])/.28,0,1)
            rgba[:,:3]*=(.77+.23*t*t*(3.-2.*t))[:,None]
        v=bpy.data.meshes.new(f'{path.stem}_{k}')
        v.vertices.add(len(vert));v.vertices.foreach_set('co',vert.astype('f').ravel())
        v.loops.add(ind.size);v.loops.foreach_set('vertex_index',ind.ravel())
        v.polygons.add(len(ind));v.polygons.foreach_set('loop_start',np.arange(0,ind.size,3,dtype='i'))
        v.update(calc_edges=True)
        profile=path.stem==panel and i==79
        special=None
        if args.stadium_meshes and args.soil=='After':
            if path.stem=='city_66' and i==1:special='pitch'
            if path.stem in ('detail_14','detail_66') and i==66:special='goal'
        if profile or special or ((args.spruce or args.edge) and path.stem in SPRUCE) or (args.soil and i in (78,194)):
            # Inverse transpose for world-space normals under the reflected basis.
            unit=(normals@np.linalg.inv(matrices).transpose(0,2,1)).reshape(-1,3)
            unit/=np.linalg.norm(unit,axis=1)[:,None]
            if not np.isfinite(unit).all():raise ValueError('invalid P35M normal')
            v.polygons.foreach_set('use_smooth',np.ones(len(ind),dtype=bool))
            v.normals_split_custom_set_from_vertices(unit.tolist())
        tex=v.uv_layers.new(name='UV0');tex.data.foreach_set('uv',uv[ind.ravel()].astype('f').ravel())
        attr=v.color_attributes.new(name='Source',type='FLOAT_COLOR',domain='POINT')
        attr.data.foreach_set('color',rgba.ravel())
        v.materials.append(shader(int(i),profile,special))
        o=bpy.data.objects.new(v.name,v);scene.collection.objects.link(o)
        total+=len(ind);report['triangles']+=len(ind)

# Place the three existing assets separately, moving only their origins
# between the passes. The remaining instances are selected once.
foliage={}
changes={}
found_fixed=set()
roots=[]
relocated={}
if args.grass_sites:
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from ForestCells import coordinates
    tree_sites=coordinates(args.grass_sites)
if args.walk:
    walk=WalkPreview.load(args,W,D,place,vegetation)
if args.stadium:
    stadium=StadiumPreview.load(args,W,D,place,vegetation)
for j,tile in enumerate(W['tiles']):
    if args.walk or args.stadium:break
    center=np.array(tile['center'])/100.
    if np.linalg.norm(np.maximum(0.,abs(center[:2]-tip[:2])-130.))>args.instances:
        # Terrain at this garden fence is exported two tiles away.
        if args.tree_clear=='fence15' and tile['mesh'] in ('city_5','city_17'):
            place(D/'meshes'/(tile['mesh']+'.p35'),center[None],np.zeros(1),np.ones((1,3)))
        continue
    for name in (tile['mesh'],tile['deco']):
        if not name: continue
        path=next(root/(name+'.p35') for root in (args.north/'After',args.porches,D/'meshes') if (root/(name+'.p35')).is_file())
        if name in ('city_95','detail_95') and path.parent!=args.porches:raise ValueError(name)
        if name in ('city_96','detail_96') and path.parent!=args.north/'After':raise ValueError(name)
        if args.north_end and name=='city_95':path=args.north_end/args.soil/(name+'.p35')
        if name==panel:path=args.fences/('After' if branches else args.soil)/(name+'.p35')
        place(path,center[None],np.zeros(1),np.ones((1,3)))
    for group in tile['foliage']:
        for i,(x,y,z,yaw,scale) in enumerate(group['instances']):
            key=tile['deco'],group['mesh'],i
            if key in omit: continue
            pos=np.array([x,y,z])*.01
            if args.grass_sites and group['trunk']:
                pos=np.array(tree_sites[tile['deco'] or f'tile_{j}',key[1],i])
            if np.linalg.norm(pos[:2]-tip[:2])>args.instances:continue
            if key in fixed:
                pos=fixed[key]
                found_fixed.add(key)
            if key in moves:
                old,new=moves[key]
                if not np.allclose(pos,old,rtol=0,atol=1.e-5):raise ValueError('tree position changed')
                if args.fences or args.soil=='After':pos=new
                relocated[f'{key[0]}/{key[1]}/{i}']=pos.tolist()
            if key in branches:
                old,new=branches[key]
                if not np.allclose(pos,old,rtol=0,atol=1.e-5):raise ValueError('unexpected prior spruce position')
                if shrubs or args.soil=='After':pos=new
                relocated[f'{key[0]}/{key[1]}/{i}']=pos.tolist()
            if key in shrubs:
                old,new=shrubs[key]
                if group['trunk'] or not np.allclose(pos,old,rtol=0,atol=1.e-5):
                    raise ValueError('unexpected prior shrub position')
                if args.soil=='After':pos=new
                relocated[f'{key[0]}/{key[1]}/{i}']=pos.tolist()
            if args.soil and group['trunk']:
                root=shifts.get(key,pos)
                roots.append([*root,scale,int(key[1].split('_')[-1])])
            if args.spruce and key in shifts:
                pos=shifts[key]
                changes[key]=([],pos,pos)
            if not args.spruce and key in shifts:
                prior=set(scene.objects)
                place(vegetation(key[1]),pos[None],np.radians([yaw]),np.full((1,3),scale))
                changed=list(set(scene.objects)-prior)
                if len(changed)!=2:raise ValueError('check tree sections')
                changes[key]=(changed,pos,shifts[key])
            else:
                foliage.setdefault(key[1],[]).append([*pos,np.radians(yaw),scale,scale,scale])
for key,vals in foliage.items():
    b=np.asarray(vals)
    place(vegetation(key),b[:,:3],b[:,3],b[:,4:])
if args.soil and not args.stadium and not args.walk:
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from SoilPreview import meadow
    centers=[tip[:2].tolist()] if (args.north_end or args.tree_clear) else None
    if branches and args.tree_clear=='fence34':centers.extend(p[:2].tolist() for p,q in branches.values())
    lawn=meadow(args.meadow,D,W,place,centers,bool(args.grass_sites),allow_empty=args.tree_clear=='fence34')
    if args.grass_sites:
        lawn['sites_sha256']=hashlib.sha256(args.grass_sites.read_bytes()).hexdigest()
if changes.keys()!=shifts.keys() or found_fixed!=fixed.keys():raise ValueError('incomplete scene')
print('loaded',len(sources),total,flush=True)
cam=bpy.data.cameras.new('Molodezhnaya')
obj=scene.camera=bpy.data.objects.new(cam.name,cam);scene.collection.objects.link(obj)
cam.sensor_width=36.
cam.clip_start=.05
cam.clip_end=1200.


def road(index,s,offset,z):
    data=np.asarray(W['roads'][index])*.01
    distances=np.r_[0.,np.linalg.norm(np.diff(data,axis=0),axis=1).cumsum()]
    if index==151:s+=distances[-1]
    k=np.searchsorted(distances,s)-1
    along=(data[k+1]-data[k])/(distances[k+1]-distances[k])
    point=data[k]+along*(s-distances[k])+offset*np.array([-along[1],along[0]])
    return ((np.r_[point,z]-tip)@rot).tolist()


cams={
    'approach':(road(151,-28.,1.15,2.84),road(151,-15.8,1.95,2.52),26.),
    'outbound':(road(229,3.6,1.20,2.56),road(229,16.,1.15,2.13),25.),
    'inbound':(road(229,28.,-1.20,2.47),road(229,15.,-1.75,2.17),26.),
}
manifest=dict(source='Posadka35 P35M, Blender Cycles '+bpy.app.version_string,
    origin_m=tip.tolist(),basis=rot.tolist(),camera_component='Blender XYZ metres, 36 mm sensor',
    views={},triangles=total,meshes=sources,grass_limit_m=0,tree_limit_m=args.instances,
    width=args.width,samples=args.samples,seed=205,mi62_clip=.33,
    sky='Nishita 39 degrees, rotation 217, strength 0.39',sun=[-.62,.83,-.95],sun_strength=3.4,
    color_transform='AgX Medium High Contrast',ev=args.ev,
    trees={f'{name}_{i}':dict(before=p.tolist(),after=q.tolist()) for (_,name,i),(_,p,q) in changes.items()})
if args.edge:
    cams={
        'fence':([5.,36.,20.],[-10.,26.,6.],22.),
        'shed':([10.,-44.,9.5],[-.5,-47.5,4.],23.),
        'roof':([-26.,-52.,12.],[-9.,-55.,8.6],18.),
    }
    manifest['fixed']={f'{name}_{i}':p.tolist() for (_,name,i),p in fixed.items()}
    if not args.soil:manifest['normal_source']='P35M custom normals on nature_8/9/10'
if args.spruce:
    del cams['outbound']
    cams.update({
        'stand':([14.,22.,5.],[35.,-5.,10.35],24.),
        'stem':([30.855,-13.749326674,1.9],[30.33,-12.84,2.39],24.),
    })
    # The low boughs block direct daylight. A small soft light makes the trunk
    # and the branch junctions legible in the close-up on both meshes.
    lamp=bpy.data.lights.new('Inspection','AREA')
    lamp.energy=24.;lamp.shape='DISK';lamp.size=.65
    fill=bpy.data.objects.new('Inspection',lamp)
    scene.collection.objects.link(fill)
    eye,target,_=cams['stem']
    fill.location=Vector(eye)+Vector((.25,.30,.17))
    fill.rotation_euler=(Vector(target)-fill.location).to_track_quat('-Z','Y').to_euler()
    manifest['inspection']=dict(view='stem',watts=lamp.energy,disc_m=lamp.size,
                                position=list(fill.location),target=target)
    if args.stand_only:cams={'stand':cams['stand']}
    manifest['spruce']=args.spruce
    manifest['normal_source']='P35M custom normals on nature_8/9/10'
for stage in ((args.spruce,) if args.spruce else ('Before','After')):
    if diagnostics and stage=='Before':continue
    if not args.spruce and stage=='After':
        for objects,p,q in changes.values():
            for item in objects:item.location=((q-p)@rot).tolist()
    if diagnostics:
        sys.path.insert(0,str(Path(__file__).resolve().parent))
        if args.walk:
            WalkPreview.render(manifest,out,scene,obj,mats,args,D,M,walk)
        elif args.stadium:
            StadiumPreview.render(manifest,out,scene,obj,mats,args,D,M,stadium)
        elif args.soil:
            if args.tree_clear:
                from TreePreview import render
                manifest.update(site=args.tree_clear,relocated=relocated)
            elif args.north_end:from NorthEndPreview import render
            else:from SoilPreview import render
            if branches:
                from FenceFixPreview import render_branches
                cameras=None
                if shrubs:
                    from FenceShrubPreview import VIEWS
                    cameras=VIEWS[args.tree_clear]
                    manifest.update(shrubs_sha256=hashlib.sha256(args.fence_shrubs.read_bytes()).hexdigest(),
                        spruces_sha256=hashlib.sha256(args.fence_branches.read_bytes()).hexdigest())
                render_branches(render,manifest,out,scene,obj,mats,args.soil,D,M,lawn,roots,args.tree_cells,args.fence_metal,cameras)
            elif args.fences:
                from FencePreview import compare
                compare(render,manifest,out,scene,obj,mats,args.soil,D,M,lawn,roots,args.tree_cells,args.fence_metal,args.fastener_only)
            else:render(manifest,out,scene,obj,mats,args.soil,D,M,lawn,roots,args.tree_cells)
        elif args.spruce_collar:
            from SpruceCollarViews import render
            render(manifest,out,scene,obj,mats,args.spruce_collar)
        elif args.spruce_bark:
            from SpruceBarkViews import render
            render(manifest,out,scene,obj,mats,source,args.spruce_meshes,args.spruce_bark)
        else:
            from SpruceLight import render
            render(manifest,out,scene,obj,mats[62],M[62],sunobj,sky,bg)
        break
    for name,(eye,aim,lens) in cams.items():
        obj.location=eye
        obj.rotation_euler=(Vector(aim)-Vector(eye)).to_track_quat('-Z','Y').to_euler()
        cam.lens=lens
        if args.spruce:fill.hide_render=name!='stem'
        manifest['views'][name]=dict(eye=eye,target=aim,lens_mm=lens)
        scene.render.filepath=str(out/(stage+'_'+name+'.jpg'))
        bpy.ops.render.render(write_still=True)
(out/('manifest_'+args.spruce+'.json' if args.spruce else 'manifest.json')).write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
