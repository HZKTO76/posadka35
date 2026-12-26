# общее: MakeHuman-голова (наша топология) и ICT в одной сцене Blender
import sys,os;_a=list(sys.argv);sys.argv=['x'];sys.path.insert(0,'/home/claude/like')
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()):
    import mv;from mv import *
sys.argv=_a
import bpy,math,json
from mathutils import Matrix,Vector
from mathutils.bvhtree import BVHTree
ICT=np.load('/home/claude/bl/ict.npz');IN,IQ,IID,IE=ICT['N'].astype(float),ICT['Q'],ICT['ID'],ICT['E'];IEN=[str(s) for s in ICT['en']];LM68=json.load(open('/home/claude/bl/ict_idx.json'))['idx_to_landmark_verts']
QF=[[int(i) for i in f if i>=0] for f in IQ];FACE=[f for f in QF[:9230]];HEADF=[f for f in QF[:11144]]
def tri_(q):
    o=[]
    for f in q:
        for k in range(1,len(f)-1):o.append((f[0],f[k],f[k+1]))
    return np.array(o)
TF=tri_(HEADF);TFACE=tri_(FACE)
def nrm(V,T):
    n=np.cross(V[T[:,1]]-V[T[:,0]],V[T[:,2]]-V[T[:,0]]);o=np.zeros_like(V)
    for k in range(3):np.add.at(o,T[:,k],n)
    return o/np.maximum(np.linalg.norm(o,axis=1,keepdims=True),1e-12)
YUP=lambda P:np.stack([P[:,0],-P[:,2],P[:,1]],1)
def clay(meshes,cams,out,W=420,H=520,sp=12,cols=None,light=(.6,1.,1.6)):
    """meshes: [(V,faces,rgb)], cams: [(yaw°,pitch°,центр,ширина)] орто; одна картинка в ряд"""
    bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene;ims=[]
    for V,F,c in meshes:
        me=bpy.data.meshes.new('m');me.from_pydata(YUP(np.asarray(V)).tolist(),[],[list(map(int,f)) for f in F]);me.shade_smooth();o=bpy.data.objects.new('m',me);S.collection.objects.link(o);m=bpy.data.materials.new('m');m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=.45;me.materials.append(m)
    w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.45,.5,.6,1);w.node_tree.nodes['Background'].inputs[1].default_value=.45
    l=bpy.data.lights.new('s','SUN');l.energy=3.;l.angle=.15;lo=bpy.data.objects.new('s',l);lo.rotation_euler=Vector((-light[0],light[2],-light[1])).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(lo)
    S.render.engine='CYCLES';S.cycles.samples=sp;S.cycles.use_denoising=True;S.cycles.max_bounces=2;S.view_settings.view_transform='Standard';S.render.resolution_x=W;S.render.resolution_y=H
    ca=bpy.data.cameras.new('c');ca.type='ORTHO';co=bpy.data.objects.new('c',ca);S.collection.objects.link(co);S.camera=co
    for yw,pt,ce,wd in cams:
        ce=Vector(YUP(np.array([ce],float))[0]);y,p=math.radians(yw),math.radians(pt);d=Vector((math.sin(y)*math.cos(p),-math.cos(y)*math.cos(p),math.sin(p)));co.location=ce+d*wd*4;co.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler();ca.ortho_scale=wd*max(1,H/W);ca.clip_end=wd*20;ca.clip_start=.001;S.render.filepath='/tmp/_clay.png';bpy.ops.render.render(write_still=True);ims.append(cv2.imread('/tmp/_clay.png'))
    I=np.hstack(ims);
    if out:cv2.imwrite(out,I,[1,88])
    return I
