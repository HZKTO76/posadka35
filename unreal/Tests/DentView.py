"""Run in Blender from unreal/. Geometry in centimetres, diagnostics in mm."""
import argparse
import ast
import csv
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

import bpy
import numpy as np
from mathutils import Vector

parser = argparse.ArgumentParser()
parser.add_argument("run", type=Path, help="output folder of check_dent_onset.sh")
parser.add_argument("rims", type=Path, help="tagged stock_samara/niva_rim2_r.p35")
parser.add_argument("out", type=Path)
parser.add_argument("--width", type=int, default=768)
parser.add_argument("--samples", type=int, default=24)
parser.add_argument("--views", default="section,wheel")
parser.add_argument("--models", default="3,17")
parser.add_argument("--states", default="before,after")
parser.add_argument("--hit", type=int, default=24)
parser.add_argument("--tick", type=int, default=25)
args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
folder = args.out.resolve()
folder.mkdir(parents=True, exist_ok=True)

# Blender bundles NumPy. Load only the CPU shader functions from the project,
# leaving the unrelated standalone SciPy tools and their CLIs out of Blender.
ns = {"np":np, "pi":math.pi}
hashes = {}
for path, functions in (
    ("Tests/TyreSurface.py", ("smooth","dot","rim_depth","fittings_offset","rim_offset","offset")),
    ("Tests/TornContact.py", ("tread_mask","compression","seated"))):
    raw = Path(path).read_bytes()
    hashes[path] = hashlib.sha256(raw).hexdigest()
    defs = [f for f in ast.parse(raw).body if isinstance(f,ast.FunctionDef) and f.name in functions]
    if len(defs)!=len(functions):
        raise ValueError("Incomplete shader functions")
    exec(compile(ast.Module(body=defs,type_ignores=[]),path,"exec"),ns)

def read(path):
    raw=path.read_bytes()
    hashes[path.name]=hashlib.sha256(raw).hexdigest()
    sig,v,n=struct.unpack_from('<4sII',raw)
    assert sig==b'P35M' and v==1
    k=12
    for i in range(n):
        m,nv,ni=struct.unpack_from('<III',raw,k)
        k+=12
        a=np.frombuffer(raw,'<f4',nv*9,k).reshape(-1,9)
        b=np.frombuffer(raw,'u1',nv*36,k).reshape(-1,36)[:,32:]
        k+=36*nv
        t=np.frombuffer(raw,'<u4',ni,k).reshape(-1,3)
        k+=4*ni
        yield m,a[:,:3].astype(float),a[:,3:6].astype(float),a[:,6:8],b,t
    assert k==len(raw)

def unit(n):
    return n/np.maximum(np.linalg.norm(n,axis=1),1.e-12)[:,None]

def trace(path):
    hashes[path.name]=hashlib.sha256(path.read_bytes()).hexdigest()
    with path.open() as fp:
        rows = [r for r in csv.DictReader(fp) if (int(r["side"]), int(r["wet"]), int(r["camber"]),
                int(r["hit"]), int(r["tick"])) == (1,0,20,args.hit,args.tick)]
    if len(rows)!=2:
        raise ValueError(f"Expected two distinct tyre profiles, got {len(rows)} for {path}")
    return {int(r["id"]): {k:float(v) for k,v in r.items()} for r in rows}

poses = trace(args.run/"dents.csv")
expect = trace(args.run/"contact.csv")
measurements=[]
def load(model,ver):
    r=poses[model].copy()
    assert r["dent0"]>0. and r["tear"]==1. and r["cut"]==0. and r["trail"]==int(model==17)
    assert r["air"]==r["loss"]==r["wear"]==r["shift"]==0.
    assert abs(r["weight"]-expect[model]["weight"])<1.e-7 and abs(r["late"]-expect[model]["prior"])<1.e-7
    r["wpo"]=float(np.float32(r["late"] if ver=="before" else r["weight"]))
    tyre,=read(args.run/"cut"/f"stock_{'samara' if model==3 else 'niva_trail'}_tyre_r.p35")
    metal=list(read(args.rims/f"stock_{'samara' if model==3 else 'niva'}_rim2_r.p35"))
    if [item[0] for item in metal]!=[14,15,1] or not np.any((metal[2][4][:,3]>0)&(metal[2][4][:,3]<255)):
        raise ValueError("Expected tagged wheel mesh")
    return r,tyre,metal

def stand(r,part,is_tyre):
    m,p,n,uv,c,f=part
    scale=np.array([r['scale'],r['width'],r['scale']])
    u=r['axis'];v=math.hypot(r['nx'],r['nz'])
    a=-r['nx']/v;b=r['nz']/v
    assert abs(u*u+v*v-1.)<1e-10
    # Orthonormal frame with the car's yaw removed. Column 2 is the local normal.
    R=np.array([[b,0.,-a],[0.,1.,0.],[a,0.,b]])@np.array([[1.,0.,0.],[0.,v,u],[0.,-u,v]])
    plane=np.array([r['px'],r['py'],r['pz']])
    assert np.linalg.norm(R[:,2]*scale-plane)<1.e-9
    folds=[tuple(r[f"{k}{i}"] for k in ("dent","site","span")) for i in range(4) if r[f"dent{i}"]]
    if is_tyre:
        old=p
        p=p+ns['offset'](p,r['drop'],r['tear'],r['cut'],1.,r['flange'],down=(a,-b),
                         bead_shift=r['shift'],bead_angle=r['angle'],bead_arc=r['arc'],rim_folds=folds,heel=True,road_tread=r["id"]==3)
        mask=ns['tread_mask'](np.column_stack([old,n,uv]),f,np.arange(len(old))) if r['id']==17 else None
        p=ns['seated'](old,p,plane,r['height'],r['drop'],r['flange'],1.,r['wpo'],lugs=mask,
                       heel=True,samara=r['id']==3,tear=r['tear'])
    elif m==1:
        tags=c[:,3]
        delta=ns['fittings_offset'](p,tags,1,folds)
        delta[tags==255]=ns['rim_offset'](p[tags==255],1.,r['flange'],rim_folds=folds)
        p=p+delta
    else:
        p=p+ns['rim_offset'](p,1.,r['flange'],rim_folds=folds)
    q=(p*scale)@R+np.array([0.,0.,r['height']])
    return m,q,unit((n/scale)@R),uv,c,f

def bisect(mesh):
    m,p,n,u,c,f=mesh
    coords=np.hstack((p,n,u,c))
    # Keep the half behind X=0 in wheel coordinates. Interpolate the original
    # attributes linearly at each intersection, without modifying the other half.
    xf=p[f,0]
    all_in=xf.max(axis=1)<=0.
    kept=f[all_in].tolist()
    additions=[];segments=[]
    for tri in f[(xf.min(axis=1)<0.)&~all_in]:
        poly=[];ends=[]
        for i,j in zip(tri,np.roll(tri,-1)):
            x=p[i,0];y=p[j,0]
            if x<=0.:poly.append(int(i))
            if (x<=0.)!=(y<=0.):
                t=x/(x-y)
                a=coords[i]+(coords[j]-coords[i])*t
                poly.append(len(coords)+len(additions));additions.append(a)
                ends.append(a[:3])
        for k in range(2,len(poly)):kept.append([poly[0],poly[k-1],poly[k]])
        if len(ends)==2:segments.append(ends)
    if additions:coords=np.vstack((coords,additions))
    keep,corr=np.unique(kept,return_inverse=True)
    q=coords[keep]
    return (m,q[:,:3],q[:,3:6],q[:,6:8],q[:,8:12],corr.reshape(-1,3)),segments

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.cycles.device='CPU'
scene.cycles.samples=args.samples
scene.cycles.seed=22
scene.cycles.use_animated_seed=False
scene.cycles.use_denoising=False
scene.cycles.use_adaptive_sampling=False
scene.cycles.max_bounces=3
scene.cycles.sample_clamp_indirect=1.3
scene.cycles.glossy_bounces=3
scene.cycles.diffuse_bounces=2
scene.render.threads_mode='FIXED'
scene.render.threads=2
scene.render.resolution_percentage=100
scene.render.resolution_x=args.width
scene.render.resolution_y=round(args.width*9/16)
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGB'
scene.render.image_settings.color_depth='8'
scene.render.dither_intensity=.3
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=-.95
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.055,.072,.09)
def position(v):return Vector((.01*v[0],-.01*v[1],.01*v[2]))
def lamp(name,pt,aim,watts,w,h,color):
    l=bpy.data.lights.new(name,'AREA')
    l.energy=watts;l.color=color;l.shape='RECTANGLE';l.size=w*.01;l.size_y=h*.01
    ob=bpy.data.objects.new(name,l)
    scene.collection.objects.link(ob)
    ob.location=position(pt)
    ob.rotation_euler=(position(aim)-position(pt)).to_track_quat('-Z','Y').to_euler()

lamp('Key',(61,-40,76),(0,-5,19),36,69,31,(.84,.93,1.))
lamp('Fill',(31,67,57),(0.,4.,26.),22,50,36,(.84,.91,1.))
lamp('Rake',(-42,30,39),(0.,6.,18.),12,14,42,(1.,.85,.71))
lamp('Accent',(-30,-16,27),(-12.,-6.,5.),7,11,45,(.85,.89,.94))
cam=bpy.data.cameras.new('Inspection')
camera=bpy.data.objects.new('Inspection',cam)
scene.collection.objects.link(camera)
scene.camera=camera
cam.clip_start=.0001
cam.clip_end=150
cam.sensor_fit='HORIZONTAL'
cam.sensor_width=36
def view(eye,target,lens):
    camera.location=position(eye)
    camera.rotation_euler=(position(target)-position(eye)).to_track_quat('-Z','Y').to_euler()
    cam.lens=lens

def material(name):
    m=bpy.data.materials.new(name);m.use_nodes=True
    g=m.node_tree
    return m,g.nodes['Principled BSDF'],g.nodes.new,g.links.new
def noise(new,link,xyz,scale,detail):
    n=new('ShaderNodeTexNoise')
    n.inputs['Scale'].default_value=scale
    n.inputs['Detail'].default_value=detail
    n.inputs['Roughness'].default_value=.64
    link(xyz,n.inputs['Vector'])
    return n.outputs['Fac']
def ramp(new,link,v,low,high,a=.23,b=.72):
    n=new('ShaderNodeValToRGB')
    n.color_ramp.elements[0].position=a
    n.color_ramp.elements[1].position=b
    n.color_ramp.elements[0].color=(*low,1.)
    n.color_ramp.elements[1].color=(*high,1.)
    link(v,n.inputs['Fac'])
    return n.outputs[0]

def guide():
    bpy.ops.mesh.primitive_cube_add(size=1,location=position((.04,0.,0.)))
    bar=bpy.context.object
    bar.dimensions=(.00004,.8,.00032)
    m,shader,new,link=material('Road datum')
    shader.inputs['Base Color'].default_value=(0.,0.,0.,1.)
    shader.inputs['Emission Color'].default_value=(.07,.93,.90,1.)
    shader.inputs['Emission Strength'].default_value=2.65
    m.diffuse_color=(.04,.92,.86,1.)
    bar.data.materials.append(m);bar.visible_shadow=False
    bar.visible_diffuse=False;bar.visible_glossy=False
guide()
def pathline(edges,rubber):
    data=bpy.data.curves.new('Section','CURVE')
    data.dimensions='3D'
    data.bevel_depth=.00017 if rubber else .00018
    data.bevel_resolution=1;data.resolution_u=1
    for a,b in edges:
        line=data.splines.new('POLY')
        line.points.add(1)
        for pt,xyz in zip(line.points,(a,b)):
            pt.co=(*position((.006 if rubber else .018,*xyz[1:])),1.)
    ob=bpy.data.objects.new(data.name,data);scene.collection.objects.link(ob)
    m,shader,new,link=material('Section')
    shader.inputs['Base Color'].default_value=(0.,0.,0.,1.)
    shader.inputs['Emission Color'].default_value=(.63,.83,1.,1.) if rubber else (1.,.53,.14,1.)
    shader.inputs['Emission Strength'].default_value=1.8 if rubber else 4.1
    data.materials.append(m)
    ob.visible_shadow=False;ob.visible_diffuse=False;ob.visible_glossy=False
    return ob
lines=[]
def attach(part,record,cut):
    materialmesh=stand(record,part,part is tyre)
    if cut:materialmesh,contour=bisect(materialmesh)
    mat,p,n,uv,c,f=materialmesh
    is_tyre=part is tyre
    if cut:lines.append(pathline(contour,is_tyre))
    if cut:n=np.where((n[:,0]<0.)[:,None],-n,n)
    label='Rubber' if is_tyre else {14:'Stamped face',15:'Annulus',1:'Fittings'}[mat]
    geom=bpy.data.meshes.new(label)
    geom.from_pydata((p*np.array([.01,-.01,.01])).tolist(),[],f.tolist());geom.update()
    geom.polygons.foreach_set('use_smooth',np.ones(len(f),bool))
    nv=geom.attributes.new('SourceNormal','FLOAT_VECTOR','POINT')
    nv.data.foreach_set('vector',np.require(n*[1,-1,1],dtype='f',requirements='C').ravel())
    color=geom.color_attributes.new(name='Color',type='FLOAT_COLOR',domain='POINT')
    tone=np.array(c,dtype=np.float32)/255.
    tone[:,3]=1.
    if is_tyre: tone[:,:3]=np.maximum(.008, tone[:,:3]*.60)
    if mat in (14,15):
        # Untouched wheel tint in PosadkaFleetWheels / PosadkaNivaParts.
        rgb=bytes.fromhex('cc7625' if record['trail'] else 'b7bbbc')
        tone[:,:3]*=((np.array(list(rgb))/255.+.055)/1.055)**2.4
    color.data.foreach_set('color',tone.ravel())
    m,shader,new,link=material(label)
    color=new('ShaderNodeAttribute');color.attribute_name='Color'
    link(color.outputs['Color'],shader.inputs['Base Color'])
    xyz=new('ShaderNodeTexCoord').outputs['Object']
    grain=noise(new,link,xyz,1350.,2.)
    ar=(.53,.74) if is_tyre else (.31,.44) if mat==14 else (.28,.41) if mat==15 else (.42,.56)
    link(ramp(new,link,grain,(ar[0],)*3,(ar[1],)*3),shader.inputs['Roughness'])
    shader.inputs['Metallic'].default_value=0. if is_tyre else .7 if mat in (14,15) else .48
    attr=new('ShaderNodeAttribute');attr.attribute_name='SourceNormal'
    normal=new('ShaderNodeVectorMath');normal.operation='NORMALIZE'
    link(attr.outputs['Vector'],normal.inputs[0])
    bump=new('ShaderNodeBump')
    bump.inputs['Distance'].default_value=.000071 if is_tyre else .00002
    bump.inputs['Strength'].default_value=.32
    link(grain,bump.inputs['Height']);link(new('ShaderNodeNewGeometry').outputs['Normal'] if cut else normal.outputs[0],bump.inputs['Normal'])
    link(bump.outputs['Normal'],shader.inputs['Normal'])
    if cut:
        shader.inputs['Metallic'].default_value=.05
        shader.inputs['Specular IOR Level'].default_value=.16
        shader.inputs['Emission Color'].default_value=(.091,.117,.158,1.) if is_tyre else (.12,.09,.05,1.)
        shader.inputs['Emission Strength'].default_value=1.
        if is_tyre:
            pos=new('ShaderNodeSeparateXYZ')
            link(new('ShaderNodeNewGeometry').outputs['Position'],pos.inputs[0])
            flag=new('ShaderNodeMath')
            flag.operation='LESS_THAN'
            flag.inputs[1].default_value=0.
            link(pos.outputs['Z'],flag.inputs[0])
            col=new('ShaderNodeMixRGB')
            link(flag.outputs[0],col.inputs[0])
            col.inputs[1].default_value=(.084,.112,.167,1.)
            col.inputs[2].default_value=(.96,.198,.064,1.)
            link(col.outputs[0],shader.inputs['Emission Color'])
    geom.materials.append(m)
    o=bpy.data.objects.new(label,geom)
    scene.collection.objects.link(o)
    return o


bpy.ops.mesh.primitive_plane_add(size=36.,location=(0.,0.,0.))
floor=bpy.context.object;floor.name='Road'
m,shader,new,link=material('Road')
xyz=new('ShaderNodeTexCoord').outputs['Object']
grain=noise(new,link,xyz,890.,2.)
rampnode=ramp(new,link,grain,(.024,.029,.035),(.095,.11,.12))
link(rampnode,shader.inputs['Base Color'])
shader.inputs['Roughness'].default_value=.76
bump=new('ShaderNodeBump')
bump.inputs['Distance'].default_value=.00035
bump.inputs['Strength'].default_value=.47
link(grain,bump.inputs['Height']);link(bump.outputs['Normal'],shader.inputs['Normal'])
floor.data.materials.append(m)
cameras={
 'section':dict(eye=[60.,-4.7,.73],target=[0.,-4.7,.73],lens_mm=60.,ortho_width_cm=11.8),
 'wheel':dict(eye=[65.,125.,42.],target=[0.,0.,23.],lens_mm=45.,ortho_width_cm=0.),
 'close':dict(eye=[42.,-53.,9.],target=[0.,-5.,7.],lens_mm=71.,ortho_width_cm=0.),
}
for model in map(int,args.models.split(',')):
    for ver in args.states.split(','):
        record,tyre,metal=load(model,ver)
        posed=stand(record,tyre,True)
        low=posed[1][np.unique(posed[-1]),2].min()*10
        test=expect[model]['prior_mm' if ver=='before' else 'actual_mm']
        if abs(low-test)>1.e-5:
            raise ValueError((model,ver,low,test))
        _,edges=bisect(posed)
        sample=min(np.asarray(edges).reshape(-1,3),key=lambda v:v[2])
        summary=dict(model=model,state=ver,minimum_mm=low,slice_y_cm=sample[1],slice_min_mm=sample[2]*10,
                     dent_mm=record['dent0']*record['scale']*10,**record)
        measurements.append(summary)
        print('METRIC',model,ver,'low',low,'slice',sample,flush=True)
        for name in args.views.split(','):
            cut=name=='section'
            setup=cameras[name].copy()
            if not cut and model==17:
                setup['eye']=[x*1.22 for x in setup['eye']]
                setup['target']=[x*1.22 for x in setup['target']]
            scene.cycles.max_bounces=0 if cut else 1
            scene.cycles.samples=args.samples if not cut else max(2,args.samples//3)
            for obj in scene.objects:
                if obj.type=='LIGHT':
                    obj.hide_render=obj.name not in (('Key','Fill') if cut else ('Key','Fill','Accent','Rake'))
            lines.clear()
            items=[attach(x,record,cut) for x in metal+[tyre]]
            bpy.data.objects['Cube'].hide_render=not cut
            floor.hide_render=cut
            camera.data.type='ORTHO' if cut else 'PERSP'
            view(setup['eye'],setup['target'],setup['lens_mm'])
            if cut:cam.ortho_scale=setup['ortho_width_cm']*.01
            scene.render.filepath=str(folder/(str(model)+'-'+name+'-'+ver+'.png'))
            bpy.ops.render.render(write_still=True)
            for item in items+lines:bpy.data.objects.remove(item,do_unlink=True)
(folder/'poses.json').write_text(json.dumps(dict(views=cameras,niva_exterior_scale=1.22,seed=22,
                 samples=args.samples,width=args.width,blender=bpy.app.version_string,
                 measures=measurements,hashes=hashes),indent=2))
