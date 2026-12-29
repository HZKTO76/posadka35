"""Probe original P35M root contacts with actual site transforms."""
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



sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.path.insert(0,'Tests')
from ForestCells import coordinates
B=Path('Saved/ShrubRun')
sites=coordinates(B/'Sites.csv')
rows=list(csv.DictReader((B/'TreeResidual.csv').open()))
def coords(r):
 j=int(r['tile'])
 return np.array(sites[W['tiles'][j]['deco'] or f'tile_{j}',r['name'],int(r['instance'])])

from types import SimpleNamespace
tip=np.zeros(3); rot=np.diag([-1.,1.,1.])
panel='detail_15'
args=SimpleNamespace(spruce=None,edge=True,spruce_meshes=Path('Saved/SpruceCollar/Final/Near'),
    soil='After',width=350,samples=4,ev=.20)
if '--' in sys.argv:
    v=sys.argv[sys.argv.index('--')+1:]
    if len(v)>0:args.width=int(v[0])
    if len(v)>1:args.samples=int(v[1])
args.out=Path('Saved/RootViews/Test')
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

def shader(mi,profile=False):
    key='panel' if profile else mi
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
        if profile or ((args.spruce or args.edge) and path.stem in SPRUCE) or (args.soil and i in (78,194)):
            # Inverse transpose for world-space normals under the reflected basis.
            unit=(normals@np.linalg.inv(matrices).transpose(0,2,1)).reshape(-1,3)
            unit/=np.linalg.norm(unit,axis=1)[:,None]
            if not np.isfinite(unit).all():raise ValueError('invalid P35M normal')
            v.polygons.foreach_set('use_smooth',np.ones(len(ind),dtype=bool))
            v.normals_split_custom_set_from_vertices(unit.tolist())
        tex=v.uv_layers.new(name='UV0');tex.data.foreach_set('uv',uv[ind.ravel()].astype('f').ravel())
        attr=v.color_attributes.new(name='Source',type='FLOAT_COLOR',domain='POINT')
        attr.data.foreach_set('color',rgba.ravel())
        v.materials.append(shader(int(i),profile))
        o=bpy.data.objects.new(v.name,v);scene.collection.objects.link(o)
        total+=len(ind);report['triangles']+=len(ind)

from SpruceLight import foliage as leaf_shader
from SpruceBarkViews import bark
from SoilPreview import ground
from FencePreview import shader as profile_shader
from mathutils import Vector
from ForestCells import coordinates
shots={
    '01track':(25,(2.0,-3.9,3.0),(0.,0.,.25),29.),
    '02grass':(22,(-2.3,4.1,2.5),(.1,.0,.31),28.),
    '03city':(4,(3.6,-1.9,2.15),(0.,0.,.31),30.),
    '04street':(9,(1.,-4.8,2.4),(0.,0.,.37),26.),
    '05panel':(0,(1.12,-.8,.44),(.14,0.,.28),34.),
    '06panel':(15,(-.8,1.15,.50),(0.,.22,.18),38.),
    '07panel':(47,(-1.3,.6,.53),(-.15,.18,.29),34.),
    '08stream':(48,(-3.5,2.8,2.03),(0.,0.,.9),27.),
    '09water':(44,(3.,-3.6,2.37),(0.,0.,.3),28.),
    '10cross':(22,(6.4,-9.4,9.5),(1.,0.,.3),26.),
    '11path':(1,(4.2,-1.1,2.25),(0.,0.,.3),29.),
    '12detail':(5,(1.2,-.4,.55),(.2,0.,.2),31.),
    '13channel':(17,(4.,-.8,2.15),(0.,0.,.75),28.),
}
focus=np.asarray([coords(rows[i]) for i in sorted(set(spec[0] for spec in shots.values()))])
changes={('detail_'+r['tile'],r['name'],int(r['instance'])):np.array([float(r['new_'+k+'_cm']) for k in 'xyz'])*.01
    for r in csv.DictReader((B/'ShrubMoves.csv').open())}
veg={}
radius=20.
for j,tile in enumerate(W['tiles']):
    center=np.array(tile['center'])*.01
    for name in (tile['mesh'],tile['deco']):
        if not name: continue
        path=next(root/(name+'.p35') for root in (Path('Saved/Fences/After'),Path('Saved/North/After'),Path('Saved/TreePreview/Porches'),D/'meshes') if (root/(name+'.p35')).is_file())
        keep=[]
        for k,i,positions,normals,coords0,col,faces in source(path):
            xy=positions[:,:2]*.01+center[:2]
            lo,hi=xy.min(0),xy.max(0)
            cand=focus[((focus[:,:2]>=lo-radius)&(focus[:,:2]<=hi+radius)).all(1),:2]
            if not len(cand):continue
            tri=xy[faces]
            lo,hi=tri.min(1),tri.max(1)
            good=np.zeros(len(tri),dtype=bool)
            for q in cand:good|=((q>=lo-radius)&(q<=hi+radius)).all(1)
            if not good.any():continue
            subset,ix=np.unique(faces[good].ravel(),return_inverse=True)
            keep.append((k,i,positions[subset],normals[subset],coords0[subset],col[subset],ix.reshape(-1,3)))
        if not keep:continue
        sources[path.stem]={'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'instances':0,'triangles':0}
        assets[path]=keep
        place(path,center[None],np.zeros(1),np.ones((1,3)))
        del assets[path]
    for group in tile['foliage']:
        name=group['mesh']
        for ix,(x,y,z,angle,scale) in enumerate(group['instances']):
            key=(tile['deco'] or f'tile_{j}',name,ix)
            p=sites.get(key) if group['trunk'] else changes.get(key,np.array([x,y,z])*.01)
            if p is None:continue
            if np.min(np.sum((focus[:,:2]-np.array(p[:2]))**2,axis=1))>radius**2:continue
            veg.setdefault(name,[]).append([*p,np.radians(angle),scale,scale,scale])
for key,vals in veg.items():
    b=np.asarray(vals);place(vegetation(key),b[:,:3],b[:,3],b[:,4:])
if 'panel' in mats:profile_shader(mats['panel'],'After',Path('Content/Python/Fence'),[])
if 61 in mats:bark(mats[61],tip.tolist()).default_value=0.
if 62 in mats:leaf_shader(mats[62],tip.tolist()).default_value=0.
if 167 in mats:
    bs=mats[167].node_tree.nodes.get('Principled BSDF')
    bs.inputs['Alpha'].default_value=M[167]['opacity']
    bs.inputs['IOR'].default_value=1.333
spacing,images=ground(mats[78],D/'textures',M[78],tip.tolist(),B/'t_tree_cells.png')
print('loaded',len(sources),total,flush=True)
cam=bpy.data.cameras.new('Diagnostic')
obj=scene.camera=bpy.data.objects.new(cam.name,cam);scene.collection.objects.link(obj)
cam.sensor_width=36.;cam.clip_start=.025;cam.clip_end=180.
lamp=bpy.data.lights.new('Inspection','AREA')
lamp.shape='DISK';fill=bpy.data.objects.new('Inspection',lamp);scene.collection.objects.link(fill)
views={}
for key,(i,eye,aim,lens) in shots.items():
    r=rows[i];p=coords(r)
    a,b=Vector((p+eye)@rot),Vector((p+aim)@rot)
    obj.location=a;obj.rotation_euler=(b-a).to_track_quat('-Z','Y').to_euler()
    cam.lens=lens;spacing.default_value=36./(args.width*lens)
    dist=(b-a).length
    fill.location=a+dist*Vector((.12,.09,.19));lamp.energy=7.*dist**2;lamp.size=.42*dist
    fill.rotation_euler=(b-fill.location).to_track_quat('-Z','Y').to_euler()
    views[key]=dict(row=i,contact=r,position=p.tolist(),eye=list(a),target=list(b),lens=lens)
    scene.render.filepath=str(out/(key+'.jpg'));bpy.ops.render.render(write_still=True)
(out/'manifest.json').write_text(json.dumps(dict(views=views,meshes=sources,triangles=total,width=args.width,samples=args.samples),indent=2))
