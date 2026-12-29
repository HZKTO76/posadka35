"""P35M diagnostic. Scene utilities adapted from Tests/CanopyPreview.py.
g++ -std=c++20 -O2 Tests/Flora.cpp -o Saved/ForestRange/Flora
Saved/ForestRange/Flora Content/PosadkaData/runtime/flora.bin --json -1216.83781 718.22084 Saved/ForestRange/Views/Flora.json
blender -b --factory-startup -t 3 --python-exit-code 1 -P Tests/ForestBlender.py -- Saved/ForestRange/Views
The pair shares geometry, camera, light, seed and LOD. The only change is visibility
of whole vegetation groups within the 390 m disk. UVs and source material slots are retained.
The alpha, sky, MI78 and culling cutoff are approximations. No UE render or GPU timing.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
import sys,json,math,argparse,hashlib,struct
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


cli=argparse.ArgumentParser()
cli.add_argument('out',type=Path)
cli.add_argument('--width',type=int,default=1440)
cli.add_argument('--samples',type=int,default=48)
cli.add_argument('--threads',type=int,default=3)
cli.add_argument('--ripple',type=Path,help='Render the water material comparison against the prior Kubena scene')
cli.add_argument('--ripple-textures',type=Path,default=Path('Content/Python/Kubena'))
cli.add_argument('--macro',action='store_true',help='38 mm shoreline detail from the same low eye')
cli.add_argument('--rain',action='store_true',help='Full rain on the water material only, same Bank lighting')
cli.add_argument('--shore',action='store_true',help='Low camera, 1.2 m above the measured bank near road 264')
args=cli.parse_args(sys.argv[sys.argv.index('--')+1:])
out=args.out
spec=json.loads((out/'View.json').read_bytes())
tip=np.array(spec['eye'])
rot=np.diag([-1.,1.,1.])
fwd=np.array(spec['heading'])
right=np.array([-fwd[1],fwd[0]])
slope=math.tan(math.radians(spec['fov']*.5))
panel=None
args.spruce=True
args.soil=True
args.ev=.45
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.render.threads_mode='FIXED';scene.render.threads=args.threads
scene.cycles.device='CPU';scene.cycles.samples=args.samples
scene.cycles.use_denoising=False
scene.cycles.use_adaptive_sampling=False
scene.cycles.max_bounces=2;scene.cycles.diffuse_bounces=2;scene.cycles.glossy_bounces=1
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
        sources[str(path.relative_to(Path.cwd()) if path.is_absolute() else path)]={'sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'instances':0,'triangles':0}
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
    if mi==167 and 'water' in spec:
        bs.inputs['Alpha'].default_value=row['opacity']
    connect(color,bs.inputs['Base Color'])
    return m

SPRUCE=('nature_8','nature_9','nature_10')
def place(path,centers,yaw,scales):
    global total
    count=len(yaw)
    if not count:return
    matrices=np.zeros((count,3,3))
    c=np.cos(yaw);s=np.sin(yaw)
    matrices[:,0,0]=c;matrices[:,1,1]=c
    matrices[:,1,0]=-s;matrices[:,0,1]=s;matrices[:,2,2]=1.
    matrices=matrices*scales[:,:,None]@rot
    sections=load(path);report=sources[str(path.relative_to(Path.cwd()) if path.is_absolute() else path)]
    report['instances']+=count
    for k,i,positions,normals,coords,col,faces in sections:
        if path.stem.startswith(('city_', 'detail_')):
            # Trim whole triangles outside both aligned views. Keep 42 m of shadow casters.
            xy=positions[:,:2]*.01+centers[0,:2]-tip[:2]
            x,y=xy@fwd,xy@right
            keep=(x[faces].max(1)>-42.) & ((x*slope-y)[faces].max(1)>-42.) & ((x*slope+y)[faces].max(1)>-42.)
            if not keep.any(): continue
            chosen,idx=np.unique(faces[keep].ravel(),return_inverse=True)
            positions,normals,coords,col=positions[chosen],normals[chosen],coords[chosen],col[chosen]
            faces=idx.reshape(-1,3)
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


for file,x,y,z in spec['static']:
    place(Path(file),np.array([[x,y,z]]),np.zeros(1),np.ones((1,3)))
print('static',total,flush=True)
batches={}
for file,x,y,z,yaw,scale,old,live,trunk,ahead,tile,index in spec['plants']:
    q=np.array([x,y])-tip[:2]
    if not live or q@fwd<-42. or abs(q@right)-slope*(q@fwd)>42.:continue
    batches.setdefault((file,old),[]).append((x,y,z,yaw,scale))
added=[]
added_tris=0
for (file,old),entries in batches.items():
    prior=set(scene.objects)
    before=total
    coords=np.array(entries)
    place(Path(file),coords[:,:3],coords[:,3],np.repeat(coords[:,4:5],3,axis=1))
    if not old:
        added.extend(set(scene.objects)-prior)
        added_tris+=total-before
if 'water' in spec:
    if added or 167 in mats:raise ValueError('water camera must exclude all other changes')
    file,x,y,z=spec['water']
    prior=set(scene.objects)
    before=total
    place(Path(file),np.array([[x,y,z]]),np.zeros(1),np.ones((1,3)))
    added=list(set(scene.objects)-prior)
    added_tris=total-before
    if len(added)!=1 or added_tris!=274 or 167 not in mats:raise ValueError('Kubena layout')
# Reuse the same dry material diagnostics as in the canopy and MI78 comparisons.
sys.path.insert(0,str(Path('Tests').resolve()))
from SpruceLight import foliage
from SpruceBarkViews import bark
from SoilPreview import ground
if 61 in mats:bark(mats[61],tip).default_value=0.
if 62 in mats:foliage(mats[62],tip).default_value=0.
spacing,_=ground(mats[78],D/'textures',M[78],tip,Path(spec.get('cells','Saved/FenceFinal4/t_tree_cells.png')))
spacing.default_value=2.*slope/args.width
lawn=np.array(json.loads((out/'Flora.json').read_bytes()))
lawn=lawn[np.linalg.norm(lawn[:,:2]-tip[:2],axis=1)<=35.]
for j,key in enumerate(W['meadow']):
    blades=lawn[lawn[:,6]==j]
    if len(blades):place(D/'meshes'/(key+'.p35'),blades[:,:3],blades[:,3],blades[:,[4,4,5]])
cam=bpy.data.cameras.new('Range')
obj=scene.camera=bpy.data.objects.new(cam.name,cam)
scene.collection.objects.link(obj)
cam.sensor_width=36.
cam.lens=18./slope
cam.clip_start=.05
cam.clip_end=1200.
obj.rotation_euler=Vector(np.r_[fwd,math.tan(math.radians(spec['pitch']))]@rot).to_track_quat('-Z','Y').to_euler()
if args.ripple:
    sys.path.insert(0,str(Path(__file__).resolve().parent))
    from KubenaRipple import render
    render(args,spec,scene,obj,mats,sources,total)
else:
    poses={}
    for state in ('Before','After'):
        poses[state]=[list(obj.location),list(obj.rotation_euler),cam.lens,cam.sensor_width,scene.cycles.seed]
        for tree in added:tree.hide_render=state=='Before'
        scene.render.filepath=str((out/(state+'.png')).resolve())
        bpy.ops.render.render(write_still=True)
    if poses['Before']!=poses['After']:raise ValueError('camera drift')
    report={k:spec[k] for k in ('thresholds_m','road','index','eye','car','pitch','heading','fov','origin','surface','sector','distances','root_disk','registered','components','sites_sha256')}
    report.update(poses=poses,renderer='Blender Cycles '+bpy.app.version_string,source='P35M, Sites.csv and streaming reconstruction, no UE capture',meadow=len(lawn),
        samples=args.samples,width=args.width,seed=scene.cycles.seed,ev=args.ev,geometry=total,added_triangles=added_tris,
        caveats='390 m XY hard cutoff, approximated LOD, nearby meadow 35 m, no vehicle, WPO or weather, 42 m shadow margin',assets=sources)
    if 'water' in spec:
        report.update(water=spec['water'],source='Blender Cycles on P35M, only change is MI167 registration, no UE capture',
            tree_cells_sha256=hashlib.sha256(Path(spec['cells']).read_bytes()).hexdigest(),
            meadow_sha256=hashlib.sha256((out/'Flora.json').read_bytes()).hexdigest())
    (out/'Blender.json').write_text(json.dumps(report,indent=2))
