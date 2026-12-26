# рендер персонажа в Cycles: python3 look.py имя выход.jpg [face|body|both] [угол]
import bpy,sys,numpy as np,math
from mathutils import Vector
n,out=sys.argv[1],sys.argv[2];mode=sys.argv[3] if len(sys.argv)>3 else 'both';ang=float(sys.argv[4]) if len(sys.argv)>4 and ',' not in sys.argv[4] else .35
D=np.load(f'/tmp/{n}.look.npz');bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene
P,U,K,I=D['P'],D['u'],D['k'],D['i'];Y=np.stack([P[:,0],-P[:,2],P[:,1]],1);N=np.stack([D['n'][:,0],-D['n'][:,2],D['n'][:,1]],1)
img=bpy.data.images.load(f'/tmp/{n}.look.png');nim=bpy.data.images.load(f'/tmp/{n}.lookn.png');nim.colorspace_settings.name='Non-Color'
def mat(k):
    m=bpy.data.materials.new(f'k{k}');m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];tx=t.nodes.new('ShaderNodeTexImage');tx.image=img;t.links.new(tx.outputs[0],b.inputs['Base Color']);nt=t.nodes.new('ShaderNodeTexImage');nt.image=nim;nm=t.nodes.new('ShaderNodeNormalMap');t.links.new(nt.outputs[0],nm.inputs['Color']);t.links.new(nm.outputs[0],b.inputs['Normal'])
    b.inputs['Roughness'].default_value={0:.48,1:.9,2:.55,3:.5,4:.08}.get(k,.8)
    if k==0:b.inputs['Subsurface Weight'].default_value=.25;b.inputs['Subsurface Radius'].default_value=(.012,.004,.002);b.inputs['Subsurface Scale'].default_value=1.
    else:t.links.new(tx.outputs[1],b.inputs['Alpha'])
    return m
for k in np.unique(K):
    f=I[K[I[:,0]]==k];u,inv=np.unique(f,return_inverse=True);f=inv.reshape(-1,3);me=bpy.data.meshes.new(f'm{k}');me.from_pydata(Y[u].tolist(),[],f.tolist());uv=me.uv_layers.new();uv.data.foreach_set('uv',U[u][f.reshape(-1)].astype(np.float32).ravel());me.normals_split_custom_set_from_vertices(N[u].tolist());o=bpy.data.objects.new(f'o{k}',me);o.data.materials.append(mat(int(k)));S.collection.objects.link(o)
def area(p,t,s,e,c=(1,1,1)):
    l=bpy.data.lights.new('a','AREA');l.energy=e;l.size=s;l.color=c;o=bpy.data.objects.new('a',l);o.location=p;o.rotation_euler=(Vector(t)-Vector(p)).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(o)
ey=float(D['eye'][0][1]);area((1.2,-2.0,ey+.9),(0,0,ey),1.0,70,(1,.95,.88));area((-1.8,-1.4,ey+.2),(0,0,ey-.2),1.8,22,(.8,.9,1));area((-.8,1.9,ey+.8),(0,0,ey),.8,60,(.85,.92,1))
w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.32,.36,.42,1);w.node_tree.nodes['Background'].inputs[1].default_value=.55
S.render.engine='CYCLES';S.cycles.device='CPU';S.cycles.samples=40;S.cycles.use_denoising=True;S.cycles.max_bounces=5;S.cycles.transparent_max_bounces=16;S.view_settings.view_transform='AgX';S.view_settings.exposure=.35;S.render.image_settings.file_format='JPEG'
def shot(tgt,dist,fov,yaw,f,W=520,H=640,up=0):
    c=bpy.data.cameras.new('c');c.angle=math.radians(fov);o=bpy.data.objects.new('c',c);p=Vector((tgt[0]+math.sin(yaw)*dist,tgt[1]-math.cos(yaw)*dist,tgt[2]+up));o.location=p;o.rotation_euler=(Vector(tgt)-p).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(o);S.camera=o;S.render.resolution_x=W;S.render.resolution_y=H;S.render.filepath=f;bpy.ops.render.render(write_still=True)
if mode=='cam': # та же камера, что у снимка: python3 look.py имя@снимок out.jpg cam x0,y0,x1,y1 (кадр снимка)
    import json
    b,vw=n.split('@');J=json.load(open(sys.argv[5]))['cams'][vw];c=np.array(J['cam']);cx,cy=J['c0'];x0,y0,x1,y1=[float(v) for v in sys.argv[4].split(',')];s=float(D['s']);oy=float(D['oy'])
    r=c[:3];Cx,Sx,Cy,Sy,Cz,Sz=np.cos(r[0]),np.sin(r[0]),np.cos(r[1]),np.sin(r[1]),np.cos(r[2]),np.sin(r[2]);R=np.array([[Cz,-Sz,0],[Sz,Cz,0],[0,0,1]])@np.array([[1,0,0],[0,Cx,-Sx],[0,Sx,Cx]])@np.array([[Cy,0,Sy],[0,1,0],[-Sy,0,Cy]])
    CN=np.array([0,7.9,.6]);T=np.array([c[3],c[4],-c[5]]);eye=(-T)@R+CN;eye=eye*s+np.array([0,oy,0]);B=np.array([[1,0,0],[0,0,-1],[0,1,0]]);Rw=B@R.T # оси камеры в мире Blender
    from mathutils import Matrix
    cam=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',cam);m=np.eye(4);m[:3,:3]=Rw;m[:3,3]=B@eye;o.matrix_world=Matrix(m.tolist());S.collection.objects.link(o);S.camera=o;W_,H_=x1-x0,y1-y0;k=640/H_;S.render.resolution_x=int(W_*k);S.render.resolution_y=640;cam.sensor_fit='VERTICAL';cam.angle=2*math.atan(H_/2/c[6]);cam.shift_x=((x0+x1)/2-cx)/H_;cam.shift_y=-((y0+y1)/2-cy)/H_;cam.clip_start=.02
    S.render.filepath=out;bpy.ops.render.render(write_still=True);sys.exit()
fs=[]
if mode in('face','both'):
    for i,a in enumerate((0,ang,1.35)):f=f'/tmp/_l{n}{i}.jpg';shot((0,-.03,ey-.03),1.25,16.5,a,f);fs.append(f)
if mode in('body','both'):f=f'/tmp/_l{n}b.jpg';shot((0,0,.93),4.2,26.5,ang,f);fs.append(f)
import cv2;cv2.imwrite(out,np.hstack([cv2.imread(f) for f in fs]))
