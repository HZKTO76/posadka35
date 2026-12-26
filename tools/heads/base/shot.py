from base import *
BXS={'dis':(50,310,310,680),'wed':(690,90,940,400),'mar':(90,70,440,520),'cap':(90,150,830,1000),'v10':(110,90,290,300)}
def photo_cam(S,c,c0,box,H):
    """камера Blender по параметрам снимка"""
    x0,y0,x1,y1=box;R=Rot(np.array(c[:3]));T=np.array([c[3],c[4],-c[5]]);ew=(-T)@R+CN_;BB=np.array([[1,0,0],[0,0,-1],[0,1,0]]);mw=np.eye(4);mw[:3,:3]=BB@R.T;mw[:3,3]=BB@ew
    ca=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',ca);o.matrix_world=Matrix(mw.tolist());S.collection.objects.link(o);S.camera=o;ca.sensor_fit='VERTICAL';ca.angle=2*math.atan((y1-y0)/2/c[6]);ca.shift_x=((x0+x1)/2-c0[0])/(y1-y0);ca.shift_y=-((y0+y1)/2-c0[1])/(y1-y0);ca.clip_start=.02;S.render.resolution_x=int((x1-x0)/(y1-y0)*H);S.render.resolution_y=H;return o
def setup(meshes,sp=14,light=(-.4,1.,1.4)):
    bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene
    for V,F,c in meshes:
        me=bpy.data.meshes.new('m');me.from_pydata(YUP(np.asarray(V)).tolist(),[],[list(map(int,f)) for f in F]);me.shade_smooth();o=bpy.data.objects.new('m',me);S.collection.objects.link(o);m=bpy.data.materials.new('m');m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Base Color'].default_value=(*c,1);b.inputs['Roughness'].default_value=.5;me.materials.append(m)
    w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.5,.52,.58,1);w.node_tree.nodes['Background'].inputs[1].default_value=.5
    l=bpy.data.lights.new('s','SUN');l.energy=2.6;l.angle=.3;lo=bpy.data.objects.new('s',l);lo.rotation_euler=Vector((-light[0],light[2],-light[1])).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(lo)
    S.render.engine='CYCLES';S.cycles.samples=sp;S.cycles.use_denoising=True;S.cycles.max_bounces=2;S.view_settings.view_transform='Standard';return S
def go(S,f='/tmp/_s.png'):S.render.filepath=f;bpy.ops.render.render(write_still=True);return cv2.imread(f)
def ictmesh(X):
    q=QF;sk=q[:9230]+q[9230:11144];ey=[f for f in q[21496:22296]]+[f for f in q[23094:23894]];ir=q[22296:23094]+q[23894:24692];us=lambda F:F
    def sub(F):u=np.unique([i for f in F for i in f]);m={int(a):b for b,a in enumerate(u)};return X[u],[[m[i] for i in f] for f in F]
    a,b=sub(sk);c,d=sub(ey);e,g=sub(ir);return [(a,b,(.72,.56,.47)),(c,d,(.75,.75,.75)),(e,g,(.10,.11,.13))]
if __name__=='__main__':
    import ictfit as Ft
    Z=np.load(sys.argv[1] if len(sys.argv)>1 else 'fit.npz');vs=[v for v in('dis','wed','mar','cap','v10')];H=520;rows=[]
    allv=np.arange(26719);ID=Ft.ID_all(allv);EE=Ft.EX_all(allv);base=Ft.B_all+np.tensordot(Z['c'],ID,1);PH=Ft.phi(Ft.B_all);base=base+PH@Z['w0']
    for v in vs:
        X=base+np.tensordot(Z['ex_'+v],EE,1)+PH@Z['w_'+v];S=setup(ictmesh(X));photo_cam(S,Z['cam_'+v],P_[v]['c0'] if 0 else Ft.P[v]['c0'],BXS[v],H);r=go(S);x0,y0,x1,y1=BXS[v];p=cv2.resize(cv2.imread(f'/home/claude/like/ut/im_{v}.png')[y0:y1,x0:x1],(r.shape[1],H),interpolation=cv2.INTER_CUBIC);rows.append(np.vstack([p,r,cv2.addWeighted(p,.5,r,.5,0)]))
    cv2.imwrite('/tmp/s1.jpg',np.hstack(rows),[1,88])
    M=ictmesh(base);np.save('neutral_ict.npy',base);I=clay([m for m in M],[(0,0,(0,7.9,1),2.2),(35,0,(0,7.9,1),2.2),(88,0,(0,7.9,.6),2.6)],'/tmp/s2.jpg')
