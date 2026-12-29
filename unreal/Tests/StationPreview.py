"""Blender 4.3 Cycles diagnostic of the project meshes. Run in unreal/."""
import sys,json,math,argparse,hashlib,struct
from pathlib import Path
folder=Path('Saved/StationVisual')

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
parser.add_argument('--patch',type=Path,help='P35M from KharovskStation.cpp')
parser.add_argument('--id',default='before')
parser.add_argument('--width',type=int,default=864)
parser.add_argument('--samples',type=int,default=32)
parser.add_argument('--views',nargs='+')
parser.add_argument('--facade',type=Path,help='Camera.json from StationFacade.py for the 2013 frame')
parser.add_argument('--north',action='store_true',help='Molodezhnaya, 205 to 206')
parser.add_argument('--clear-plants',type=Path,help='filtered Plants.csv from NorthPlants.py')
parser.add_argument('--square',action='store_true',help='Pushkina Street, orientation along UE axes')
parser.add_argument('--instances',type=float,default=72.)
parser.add_argument('--ev',type=float,default=0.)
parser.add_argument('--ballast',action='store_true',help='station material on two surveyed track beds')
mode=parser.add_mutually_exclusive_group()
mode.add_argument('--forecourt',action='store_true',help='city side and station bus stop')
mode.add_argument('--south',choices=('bank','end'),help='south approach to Kharovskaya, detail_40')
mode.add_argument('--platform',action='store_true',help='railway platform and sleeper views')
mode.add_argument('--mir',action='store_true',help='cinema canopy and sign')
parser.add_argument('--mir-sign',type=Path,help='MI144.p35 beside MirMetal.p35 from Mir.cpp')
mode.add_argument('--cab',type=Path,help='Kch4 cabin views with Flora.cpp JSON')
mode.add_argument('--sever',type=Path,help='sports centre MI122 with Flora.cpp JSON')
parser.add_argument('--pitch',type=Path,default=Path('Saved/PitchFinal/After'),help='pitch and goal directory')
mode.add_argument('--postcard',action='store_true',help='station with the full trackside foreground')
parser.add_argument('--clean',action='store_true',help='also save lossless PNGs of the monument and gardens')
parser.add_argument('--sites',type=Path,help='ForestSites CSV, alongside t_tree_cells.png for --cab')
parser.add_argument('--spruce',type=Path,default=Path('Saved/SpruceCollar/Final/Near'),help='final spruce P35M')
parser.add_argument('--out',type=Path,default=folder,help='parent of the --id output directory')
args=parser.parse_args(sys.argv[sys.argv.index('--')+1:])
if args.mir_sign and not args.mir:parser.error('--mir-sign needs --mir')
if args.forecourt:
    args.platform=True
    args.ballast=True
    args.views=args.views or ['stop','arrival39','cityentry','steps39']
if args.south:args.platform=True
if args.ballast and not args.platform:parser.error('--ballast needs --platform or --south')
showcase=bool(args.cab or args.postcard or args.sever or args.mir or args.platform)
if showcase:
    if not args.patch or not args.sites or args.north or args.facade or args.square:
        parser.error('showcase needs --patch, --sites and its own camera basis')
    args.square=bool(args.cab)
    if args.south:
        names=('city_40','detail_40')
        args.views=args.views or (['bankpost','nearpost'] if args.south=='bank' else ['southpost'])
    elif args.mir:
        names=('city_18','detail_18')
        args.views=args.views or ['mir','lip']
    elif args.sever:
        names=('detail_14',)
        args.views=args.views or ['sever','svobody']
    else:
        names=('city_18','detail_18') if args.cab else ('city_39','detail_39')
        if args.platform:args.views=args.views or ['deck','fascia','line','edge']
        args.views=args.views or (['roof','window','monument','gardens'] if args.cab else ['Station'])
    for name in names:
        if not (args.patch/(name+'.p35')).is_file():parser.error('missing '+name)
else:args.views=args.views or ['front','grade','track','platform']
tip=np.array([417.5392370327853,325.2302861914561,0.])
x,y=.9879397270013122,.15483893506664503
rot=np.array([[-x,-y,0.],[-y,x,0.],[0.,0.,1.]])
if args.south:
    tip=np.array([555.,325.,0.]) if args.south=='bank' else np.array([761.,352.,0.])
    rot=np.diag([-1.,1.,1.])
if args.forecourt:
    tip=np.array([412.27091309,356.63251953,0.])
    rot=np.array([[-.99393451,-.1099736,0.],[-.1099736,.99393451,0.],[0.,0.,1.]])
if args.square:
    tip=np.array([206.3,-577.6,0.])
    rot=np.diag([-1.,1.,1.])
if args.sever:
    tip=np.array([-479.28937988,-97.87797119,0.])
    rot=np.diag([-1.,1.,1.])
if args.mir:
    tip=np.array([19.37356445,-641.79592041,0.])
    rot=np.diag([-1.,1.,1.])
omit=set()
if args.north:
    tip=np.array([-1587.,-1223.,0.])
    rot=np.diag([-1.,1.,1.])
    if args.clear_plants:
        import csv
        with args.clear_plants.open() as f:
            omit={(r['tile'],r['mesh'],int(r['instance'])) for r in csv.DictReader(f) if r['skip']=='1'}
        if len(omit)!=8:raise ValueError('north plant selection')
out=args.out/args.id
out.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.render.threads_mode='FIXED';scene.render.threads=4 if args.cab or args.platform else 2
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
scene.render.image_settings.file_format='PNG';scene.render.image_settings.color_mode='RGB'
scene.render.use_persistent_data=True
scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=args.ev
world=scene.world=bpy.data.worlds.new('Day')
world.use_nodes=True
sky=world.node_tree.nodes.new('ShaderNodeTexSky')
sky.sky_type='NISHITA';sky.sun_disc=False
elevation,rotation,ambient=39,217,.39
direction,energy,angle,rgb=(-.62,.83,-.95),3.4,4.,(1.,.945,.875)
if args.sever:
    elevation,rotation,ambient=31,50,.305
    direction,energy,angle,rgb=(.55,-.835,-.601),4.25,1.9,(1.,.884,.765)
if args.mir:
    elevation,rotation,ambient=30,115,.325
    direction,energy,angle,rgb=(.818,-.575,-.577),3.75,1.5,(1.,.875,.739)
if args.platform:
    elevation,rotation,ambient=31,222,.325
    direction,energy,angle,rgb=(-.53,.87,-.67),3.9,1.8,(1.,.908,.81)
if args.forecourt:
    elevation,rotation,ambient=32,43,.36
    direction,energy,angle,rgb=(-.62,-.84,-.72),3.7,1.9,(1.,.92,.835)
if args.postcard:
    elevation,rotation,ambient=22,230,.26
    direction,energy,angle,rgb=(-.72,.69,-.4),4.5,1.1,(1.,.812,.604)
if args.cab:
    elevation,rotation,ambient=32,225,.275
    direction,energy,angle,rgb=(-.76,.65,-.625),4.8,1.4,(1.,.846,.683)
    scene.render.image_settings.file_format='JPEG';scene.render.image_settings.quality=97
sky.sun_elevation=math.radians(elevation)
sky.sun_rotation=math.radians(rotation)
sky.air_density=1.1;sky.dust_density=1.2
bg=world.node_tree.nodes.get('Background')
world.node_tree.links.new(sky.outputs['Color'],bg.inputs[0]);bg.inputs[1].default_value=ambient
sun=bpy.data.lights.new('Sun','SUN');sun.energy=energy;sun.angle=math.radians(angle)
sun.color=rgb
sunobj=bpy.data.objects.new('Sun',sun);scene.collection.objects.link(sunobj)
sunobj.rotation_euler=Vector(direction).to_track_quat('-Z','Y').to_euler()

mats={};sources={};assets={};total=0
def load(path):
    path=Path(path)
    if path not in assets:
        assets[path]=list(source(path))
        sources[path.stem]={'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'instances':0,'triangles':0}
        if args.mir_sign and path.stem=='detail_18':
            # Replace the label, then append the separate MI71 range. Keep the source digest alongside
            # the separate patch digest, with no second copy of detail_18 on disk.
            patch,=source(args.mir_sign)
            original=assets[path][27]
            if patch[1]!=144 or original[1]!=144:raise ValueError('review cinema sign material')
            target=original[2].copy()
            target[:,2]-=6.
            if not np.array_equal(patch[2],target) or any(
                not np.array_equal(a,b) for a,b in zip(original[3:],patch[3:])):
                raise ValueError('unexpected cinema geometry')
            assets[path][27]=(27,*patch[1:])
            metal=args.mir_sign.with_name('MirMetal.p35')
            extra,=source(metal)
            if extra[1]!=71 or len(extra[-1])!=370:raise ValueError('cinema metal budget')
            assets[path].append((len(assets[path]),*extra[1:]))
            sources[path.stem]['case_sha256']=hashlib.sha256(metal.read_bytes()).hexdigest()
            sources[path.stem]['sign_sha256']=hashlib.sha256(args.mir_sign.read_bytes()).hexdigest()
    return assets[path]

def shader(mi):
    if mi in mats:return mats[mi]
    row=M[mi]
    m=mats[mi]=bpy.data.materials.new(f'MI_{mi}')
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
            gate.inputs[1].default_value=.30 if row.get('canopy') else .4
            connect(t.outputs[1],gate.inputs[0]);connect(gate.outputs[0],bs.inputs['Alpha'])
    if row['normal']:
        t=tex('normal',True);n=add('ShaderNodeNormalMap');n.inputs[0].default_value=.8
        connect(t.outputs[0],n.inputs['Color']);connect(n.outputs[0],bs.inputs['Normal'])
    if row.get('roadSurface')=='road':bs.inputs['Roughness'].default_value=.714
    if row.get('roadSurface')=='mark':color=mix(color,(4.1,4.1,4.1))
    connect(color,bs.inputs['Base Color'])
    return m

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
        if args.postcard or args.sever or args.mir or args.platform or (args.cab and (path.stem=='city_18' or path.stem.startswith('nature_') or i==78)):
            unit=(normals@np.linalg.inv(matrices).transpose(0,2,1)).reshape(-1,3)
            unit/=np.linalg.norm(unit,axis=1)[:,None]
            if not np.isfinite(unit).all():raise ValueError('invalid P35M normal')
            v.polygons.foreach_set('use_smooth',np.ones(len(ind),dtype=bool))
            v.normals_split_custom_set_from_vertices(unit.tolist())
        tex=v.uv_layers.new(name='UV0');tex.data.foreach_set('uv',uv[ind.ravel()].astype('f').ravel())
        attr=v.color_attributes.new(name='Source',type='FLOAT_COLOR',domain='POINT')
        attr.data.foreach_set('color',rgba.ravel())
        if args.ballast and i==75 and (path.stem,k) in (('city_39',16),('city_40',5)):
            from BallastPreview import shader as ballast_shader
            report['ballast_maps']={}
            v.materials.append(ballast_shader(report['ballast_maps']))
        elif path.stem=='city_39' and k==18 and i==70:
            from PlatformPreview import shader as platform_shader
            report['platform_maps']={}
            v.materials.append(platform_shader(report['platform_maps']))
        else:v.materials.append(shader(int(i)))
        o=bpy.data.objects.new(v.name,v);scene.collection.objects.link(o)
        total+=len(ind);report['triangles']+=len(ind)
print('loading tiles',flush=True)
foliage={}
sys.path.insert(0,str(Path(__file__).resolve().parent))
if args.south or args.forecourt:
    from StadiumPreview import entries,digest
    banks=args.sites.parent/'BankMoves.csv'
    shrubs=args.sites.parent/'ShrubMoves.csv'
    relocations={**entries(shrubs),**entries(banks)}
    shifts=[]
if showcase:
    from ForestCells import coordinates
    roots=coordinates(args.sites)
for j,tile in enumerate(W['tiles']):
    center=np.array(tile['center'])/100.
    # The ground directly below the sign belongs to city_49, beyond the nearby decor tiles.
    if not (args.sever and j==49) and np.linalg.norm(np.maximum(0.,abs(center[:2]-tip[:2])-130.))>args.instances:continue
    for name in (tile['mesh'],tile['deco']):
        if not name:continue
        path=(args.patch if args.patch and (args.patch/(name+'.p35')).is_file() else D/'meshes')/(name+'.p35')
        if args.sever and name in ('detail_66','city_66'):path=args.pitch/(name+'.p35')
        place(path,center[None],np.zeros(1),np.ones((1,3)))
    for group in tile['foliage']:
        for slot,(px,py,pz,deg,size) in enumerate(group['instances']):
            if (tile['deco'],group['mesh'],slot) in omit:continue
            if showcase and group['trunk']:
                xyz=roots.get((tile['deco'] or f'tile_{j}',group['mesh'],slot))
                if xyz is None:
                    if args.sever:continue
                    raise ValueError('missing tree site')
                px,py,pz=np.array(xyz)*100.
            elif (args.south or args.forecourt) and (j,group['mesh'],slot) in relocations:
                move=relocations[j,group['mesh'],slot]
                px,py,pz=(float(move['new_'+c+'_cm']) for c in 'xyz')
                if np.hypot(px*.01-tip[0],py*.01-tip[1])<=args.instances:
                    shifts.append([j,group['mesh'],slot,px,py,pz])
            if np.hypot(px*.01-tip[0],py*.01-tip[1])<=args.instances:
                foliage.setdefault(group['mesh'],[]).append([px*.01,py*.01,pz*.01,np.radians(deg),size,size,size])
for key,vals in foliage.items():
    b=np.asarray(vals)
    path=args.spruce if showcase and key in ('nature_8','nature_9','nature_10') else D/'meshes'
    place(path/(key+'.p35'),b[:,:3],b[:,3],b[:,4:])
if args.cab or args.sever:
    from SoilPreview import ground,meadow
    from SpruceBarkViews import bark
    from SpruceLight import foliage as needles
    # Common set can be rebuilt from the world-space eyes with Tests/Flora.cpp.
    cells=args.sites.parent/'t_tree_cells.png'
    eyes=[(201.60,-573.6),(202.27,-576.35),(196.1,-587.7),(190.5,-594.)]
    if args.sever:eyes=[(-474.18938,-87.87797),(-437.525,-39.725)]
    lawn=meadow(args.cab or args.sever,D,W,place,centers=eyes)
    spacing,images=ground(mats[78],D/'textures',M[78],tip,cells)
    if 61 in mats:bark(mats[61],tip).default_value=0.
    if 62 in mats:needles(mats[62],tip).default_value=0.
print('loaded',len(sources),total,flush=True)
cam=bpy.data.cameras.new("Station")
obj=scene.camera=bpy.data.objects.new(cam.name,cam);scene.collection.objects.link(obj)
cams={
 'front':((-10.6,-4.,3.12),(-.4,33.,4.53),22.5,0.),
 'grade':((-50.,.9,3.62),(-36.,4.04,2.37),30.,0.),
 'track':((0.,0.,3.95),(38.,26.,2.35),26.,0.),
 'platform':((30.,1.,3.47),(16.,7.,1.8),24.,0.)}
# Close shots use the station sign as origin, X towards the right wing.
def wing(x,y,z):
    world=np.array([412.27091309,356.63251953,0.])+np.array([
        -.99393451*x-.1099736*y,-.1099736*x+.99393451*y,z])
    return (rot@(world-tip)).tolist()


cams['grille']=(wing(-12.42,-2.7,3.36),wing(-10.6,2.,3.53),34.,0.)
cams['wing']=(wing(13.9,-7.1,2.75),wing(19.15,.92,3.62),35.,0.)
cams['right_wing']=(wing(18.3,-5.3,3.12),wing(19.25,.92,3.5),40.,0.)
cams['central']=(wing(-.75,-7.8,3.6),wing(0.,0.,3.22),31.,0.)
cams['left_door']=(wing(-4.45,-4.15,3.1),wing(-3.85,.22,3.27),26.,0.)
cams['right_door']=(wing(5.4,-4.15,3.3),wing(3.85,.22,3.27),27.,0.)
cams['pull']=(wing(-4.29,-.77,2.91),wing(-3.85,.11,2.75),33.,0.)
cams['entry']=(wing(-4.85,-12.7,2.25),wing(0.,-.8,2.64),32.,0.)
cams['stairs']=(wing(-4.8,-8.2,1.98),wing(-.7,-2.84,1.85),29.,0.)
cams['rail']=(wing(2.25,-5.8,1.2),wing(3.85,-3.5,1.8),26.,0.)
cams['tread']=(wing(-3.33,-5.28,.86),wing(-2.4,-3.7,.94),42.,0.)
if args.facade:
    ref=json.loads(args.facade.read_bytes())
    photo_eye=rot@(np.array(ref['eye_m'])-tip)
    photo_forward=rot@np.array(ref['forward'])
    focal=ref['lens_mm']*36./ref['assumed_sensor_width_mm']
    cams['facade']=(photo_eye.tolist(),(photo_eye+photo_forward).tolist(),focal,0.)


if args.square:
    cams={
        'square':((17.,-19.,7.),(-3.45,-5.68,2.72),35.,0.),
        'overhead':((-4.,-5.6,52.),(-4.,-5.6,0.),30.,48.),
        'pushkina':((10.6,-10.1,2.92),(0.,0.,3.),33.,0.),
        'head_on':((2.,-13.8,3.22),(0.,-3.2,3.59),41.,0.),
        'chain':((.704,-4.556,2.44),(.471,-4.022,2.284),43.,0.),
        'clamp':((.636,-4.145,4.18),(.406,-3.735,4.095),55.,0.),
        'door':((.08,-10.3,3.3),(.045,-3.83,3.38),36.,0.),
        'driving':((6.3,-3.9,2.36),(.2,-1.13,2.42),42.,0.),
        'case':((4.7,-7.4,3.5),(.03,-2.7,3.28),44.,0.),
        'profile':((16.4,-.83,3.08),(0.,0.,3.01),39.,0.)}

if args.north:
    cams={
        'sweep':((49.,-12.,46.),(-1.7,0.,1.1),31.,0.),
        'driving_bend':((-12.4,-29.6,2.92),(0.,-19.,1.4),23.,0.),
        'shed':((10.,-1.,3.7),(0.,-11.,2.0),24.,0.),
        'bend':((-7.5,30.,5.2),(4.,3.,2.),29.,0.),
        'plan':((0.,0.,70.),(0.,0.,0.),30.,114.)}

if args.platform:
    def point(x,y,z):
        return (rot@(np.array([x,y,z])-tip)).tolist()
    cams={
        'suspension':((11.,2.0,2.98),(22.,-.75,6.6),26.,0.),
        'shedrings':((18.58,2.10,7.1),(20.12,.89,7.48),49.,0.),
        'wireline':((-33.,-6.,3.),(18.,2.,5.1),26.,0.),
        'portal':((13.8,-4.3,3.34),(20.5,2.18,6.35),25.,0.),
        'tiebeam':((17.,2.6,7.32),(20.15,1.3,7.95),38.,0.),
        'stationyard':((9.1,-4.9,3.26),(18.,6.25,4.87),23.,0.),
        'passenger':((5.1,4.2,3.38),(20.,1.,4.27),27.,0.),
        'square39':((33.,-7.78,3.5),(18.,8.05,4.35),26.,0.),
        'arrival':((29.8,3.6,3.35),(13.4,1.4,3.78),26.,0.),
        'concourse':((8.2,-6.,3.3),(20.,7.7,4.3),24.,0.),
        'shoe':(point(457.427,333.6547,2.2042),point(457.2023,333.0223,2.0782),38.,0.),
        'web':(point(409.2365,326.2211,1.314),point(409.0118,325.5887,1.2831),43.,0.),
        'cross':((-40.8251,2.6605,2.415),(-38.98,1.35,2.00),38.,0.),
        'seats':((-18.61,2.78,2.05),(-15.75,.95,1.568),38.,0.),
        'deck':((-22.,1.20,3.77),(-13.8,5.78,1.95),32.,0.),
        'fascia':((-10.55,1.94,1.89),(-8.87,3.32,1.746),40.,0.),
        'line':((-21.,4.13,3.09),(-13.5,3.94,1.83),32.,0.),
        'edge':((-23.7,-1.32,3.28),(-12.6,17.8,2.78),24.,0.),
        'end':((-40.8251,2.6605,2.07),(-40.3931,2.0612,1.93),34.,0.),
        'trackbed':((-41.9823,2.6816,2.21),(-37.1191,2.0064,1.94),31.,0.),
    }
if args.south:
    def south(eye,aim,lens):
        return (point(*eye),point(*aim),lens,0.)
    cams={
        'stone':south((560.15,324.59,3.84),(560.87,325.17,3.28),40.),
        'slope':south((558.65,321.5,3.61),(560.041,322.909,2.618),37.),
        'railgrade':south((536.,322.3,4.84),(558.,326.2,3.33),42.),
        'dip':south((566.,309.,4.45),(558.7,326.44,3.65),34.),
        'across':south((567.,310.,3.57),(558.,326.32,3.2),46.),
        'along':south((578.4,328.7,4.91),(558.5,325.99,3.56),43.),
        'toe':south((556.,320.,2.4),(557.,322.,2.12),40.),
        'lowrail':south((570.,325.13,4.13),(561.,326.35,3.26),29.),
        'bed':south((572.8,327.05,3.76),(570.4,327.08,3.53),34.),
        'timber':south((531.75,320.83,3.6),(531.32,321.57,3.35),35.),
        'bankpost':south((554.03,319.83,2.64),(555.52,321.35,2.75),35.),
        'nearpost':south((556.65,320.9,2.49),(555.53,321.35,2.49),31.),
        'southpost':south((761.68,351.99,2.815),(761.26,352.265,2.837),45.),
    }
if args.postcard:
    cams={'Station':((-8.15,-5.72,3.04),(-.5,31.,2.56),25.,0.)}
if args.cab:
    cams={
        'roof':((4.7,4.,6.4),(.1,1.94,4.32),41.5,0.),
        'window':((4.03,1.25,3.72),(.88,1.98,3.93),38.,0.),
        'monument':((10.2,-10.1,2.76),(.0,-.33,3.08),36.,0.),
        'gardens':((15.8,-16.4,8.18),(-1.1,-.42,3.06),34.,0.)}

if args.sever:
    cams={
        'sever':((-5.1,10.0,-.68),(.1,0.,-.35),32.,0.),
        'svobody':((rot@(np.array([-437.525,-39.725,.0841])-tip)).tolist(),(0.,0.,.2),55.,0.),
    }

if args.forecourt:
    cams={
        'pull39':((.38,14.94,2.97),(.015,13.89,2.88),47.,0.),
        'jamb39':((1.39,15.06,3.44),(.74,13.86,3.57),42.,0.),
        'lintel39':((-.64,15.68,3.9),(0.,13.85,4.21),28.,0.),
        'awning39':((3.34,18.78,4.75),(.19,15.1,4.32),32.,0.),
        'post39':((-2.67,16.907,2.43),(-2.,15.76,1.91),42.,0.),
        'under39':((-2.91,17.25,3.29),(-.87,15.64,4.53),27.,0.),
        'westpaving':((23.1948,16.0657,3.4),(27.51255,13.4145,.67),35.,0.),
        'westedge':((24.60767,14.66261,1.35),(27.38985,13.15946,.66),34.,0.),
        'westair':((27.95,13.5,9.),(27.95,13.5,.65),34.,12.),
        'flange':((3.03,18.75,1.12),(2.4,18.04,.90),43.,0.),
        'grip':((2.88,18.9,2.5),(2.39,17.16,2.12),34.,0.),
        'edge39':((-2.96,18.55,1.17),(-2.35,17.59,1.01),35.,0.),
        'lane39':((16.2,39.7,2.02),(1.,13.9,3.28),22.,0.),
        'stop':(point(410.61308,384.64834,2.29),(0.,13.8,3.55),24.,0.),
        'arrival39':(point(409.2,397.8,1.98),(0.,13.8,3.4),24.,0.),
        'cityentry':((3.6,22.5,2.34),(0.,14.0,3.52),31.,0.),
        'steps39':((-4.6,19.72,1.8),(0.,16.6,.91),33.,0.),
        'citydoor':((1.11,18.7,2.70),(0.,13.8,3.12),33.,0.),
        'side39':((23.8,21.7,2.32),(4.7,13.2,3.26),32.,0.),
        'plaza':((10.,25.,55.),(10.,25.,0.),34.,94.),
    }
if args.mir:
    cams={
        'mir':((-7.15,-.45,1.77),(0.,0.,2.29),32.,0.),
        'lip':((-1.33,-2.89,2.74),(.08,-2.38,3.22),42.,0.),
    }

manifest=dict(source='Posadka35 P35M, Blender Cycles '+bpy.app.version_string,
    origin_m=tip.tolist(),basis=rot.tolist(),camera_component='Blender XYZ metres, 36 mm sensor',
    views={},triangles=total,meshes=sources,grass_limit_m=0,tree_limit_m=args.instances,
    width=args.width,samples=args.samples,seed=205,
    sky=f'Nishita {elevation} degrees, rotation {rotation}, strength {ambient}',
    sun=direction,sun_strength=energy,color_transform='AgX Medium High Contrast',ev=args.ev)
if args.south or args.forecourt:
    manifest.update(bank_moves=digest(banks),shrub_moves=digest(shrubs),shrub_sites=shifts)
if showcase:
    manifest.update(sun_angle=angle,sun_rgb=rgb,sites_sha256=hashlib.sha256(args.sites.read_bytes()).hexdigest())
if args.cab or args.sever:
    manifest.update(cells_sha256=hashlib.sha256(cells.read_bytes()).hexdigest(),
                    mi78=images,meadow=lawn,grass_limit_m=lawn['limit_m'])
for name in args.views:
    eye,aim,lens,ortho=cams[name]
    obj.location=eye
    obj.rotation_euler=(Vector(aim)-Vector(eye)).to_track_quat('-Z','Y').to_euler() if not ortho else (0.,0.,0.)
    cam.type='ORTHO' if ortho else 'PERSP'
    cam.ortho_scale=ortho if ortho else 1.
    cam.sensor_width=36.;cam.lens=lens
    cam.clip_start=.05;cam.clip_end=1200.
    manifest['views'][name]=dict(eye=eye,target=aim,lens_mm=lens,ortho_width_m=ortho)
    scene.render.resolution_y=round(args.width*9/16)
    if name=='facade':
        from mathutils import Matrix
        camera_basis=np.stack([rot@ref['right'],rot@ref['up'],-photo_forward],axis=1)
        if not np.isclose(np.linalg.det(camera_basis),1.):
            raise ValueError('invalid camera basis')
        obj.rotation_euler=Matrix(camera_basis.tolist()).to_euler()
        scene.render.resolution_y=round(args.width*ref['resolution'][1]/ref['resolution'][0])
        manifest['views'][name].update(basis=camera_basis.tolist(),height=scene.render.resolution_y)
    if args.cab or args.sever:spacing.default_value=36./(args.width*lens)
    scene.render.filepath=str(out/(name+('.jpg' if args.cab else '.png')))
    bpy.ops.render.render(write_still=True)
    if args.cab and args.clean and name in ('monument','gardens'):
        scene.render.image_settings.file_format='PNG'
        bpy.data.images['Render Result'].save_render(str(out/(name+'.png')),scene=scene)
        scene.render.image_settings.file_format='JPEG'
(out/'manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False)+'\n')
