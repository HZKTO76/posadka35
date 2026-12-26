# показ киношной головы в Cycles: python3 cinelook.py имя режим… ; режимы: ph:вид:x0,y0,x1,y1 | yaw:градусы[:мимика[:свет]]
import bpy,sys,pickle,numpy as np,math,cv2,json,os
from mathutils import Matrix,Vector
name=sys.argv[1];jobs=sys.argv[2:];K=pickle.load(open(f'/tmp/{name}.cine.pkl','rb'));P_='/home/claude/game/site/ppl/'+name;F32=np.float32
SP=int(os.environ.get('SP','48'));HH=int(os.environ.get('HH','760'));HAIR_=os.environ.get('NOHAIR')!='1'
lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4);hexc=lambda h:np.array([int(h[i:i+2],16) for i in(1,3,5)])/255
# --- единая карта на всю голову: лицо крупно поверх общей
u0,u1,t0,t1=K['FU'];a0,a1,b0,b1=K['BX'];pu=2048/(u1-u0);W=int((a1-a0)*pu);pv=2048/(t1-t0);H=int((b1-b0)*pv)
rd=lambda f:cv2.imread(f,-1).astype(F32)/255
def comp(fc,base):
    q=rd(fc)[...,:3];q=cv2.resize(q,(2048,2048),interpolation=cv2.INTER_CUBIC);B=cv2.resize(base,(W,H),interpolation=cv2.INTER_CUBIC) if base.ndim==3 and base.shape[0]>1 else np.ones((H,W,3),F32)*base;x0,y0=int((u0-a0)*pu),int((t0-b0)*pv);h,w=min(2048,H-y0),min(2048,W-x0);yy,xx=np.mgrid[0:h,0:w];m=np.clip(np.minimum(np.minimum(xx,yy),h-1-yy)/90.,0,1);m=(m*m*(3-2*m))[...,None]
    if x0+2048<W-4:m*=np.clip((w-1-xx)/90.,0,1)[...,None]
    B[y0:y0+h,x0:x0+w]=B[y0:y0+h,x0:x0+w]*(1-m)+q[:h,:w]*m;return B
AL=comp(P_+'_fc.webp',rd(P_+'_hc.webp')[...,:3]);NM=comp(P_+'_fn.webp',np.array([[[1,.5,.5]]],F32));RG=comp(P_+'_fr.webp',np.array([[[0,0,.5]]],F32))
cv2.imwrite('/tmp/_al.png',(AL*255).clip(0,255).astype(np.uint8));cv2.imwrite('/tmp/_nm.png',(NM*255).clip(0,255).astype(np.uint8));cv2.imwrite('/tmp/_rg.png',(RG*255).clip(0,255).astype(np.uint8))
S1,q1,uvq=K['S1'],K['q1'],K['uvq'];T1=np.concatenate([q1[:,[0,1,2]],q1[:,[0,2,3]]]);EY=np.array(K['EY'])
def shape(st,w={}):
    B=K['st'][st] if st else K['B'];B=B.copy()
    for k,v in w.items():B=B+K['CT'][k]*v/1000
    return S1@B
Y=lambda P:np.stack([P[:,0],-P[:,2],P[:,1]],1)
EXPR=dict(n={},smile=dict(smileL=1,smileR=1),blink=dict(blinkL=1,blinkR=1),half=dict(smileL=.5,smileR=.5),talk=dict(jaw=.35,smileL=.2,smileR=.2),brow=dict(browUpL=1,browUpR=1))
def scene(P,light,gaze=None,jaw=0.,tz=0.):
    bpy.ops.wm.read_factory_settings(use_empty=True);S=bpy.context.scene
    img=lambda f,nc:(lambda i:(setattr(i.colorspace_settings,'name','Non-Color') if nc else None,i)[1])(bpy.data.images.load(f))
    m=bpy.data.materials.new('skin');m.use_nodes=True;t=m.node_tree;b=t.nodes['Principled BSDF'];tx=t.nodes.new('ShaderNodeTexImage');tx.image=img('/tmp/_al.png',0);t.links.new(tx.outputs[0],b.inputs['Base Color']);nt=t.nodes.new('ShaderNodeTexImage');nt.image=img('/tmp/_nm.png',1);nm=t.nodes.new('ShaderNodeNormalMap');nm.inputs['Strength'].default_value=.85;t.links.new(nt.outputs[0],nm.inputs['Color']);t.links.new(nm.outputs[0],b.inputs['Normal']);rt=t.nodes.new('ShaderNodeTexImage');rt.image=img('/tmp/_rg.png',1);sp=t.nodes.new('ShaderNodeSeparateColor');t.links.new(rt.outputs[0],sp.inputs[0]);t.links.new(sp.outputs[0],b.inputs['Roughness'])
    b.inputs['Subsurface Weight'].default_value=.22;b.inputs['Subsurface Radius'].default_value=(1.,.35,.18);b.inputs['Subsurface Scale'].default_value=.0045;b.inputs['Specular IOR Level'].default_value=.42
    me=bpy.data.meshes.new('h');me.from_pydata(Y(P).tolist(),[],q1.tolist());uv=me.uv_layers.new();q=uvq.reshape(-1,2);uv.data.foreach_set('uv',np.stack([(q[:,0]-a0)/(a1-a0),1-((1-q[:,1])-b0)/(b1-b0)],1).astype(F32).ravel());me.shade_smooth();o=bpy.data.objects.new('h',me);me.materials.append(m);m2=m.copy();n2=m2.node_tree;b2=n2.nodes['Principled BSDF'];[n2.links.remove(l) for l in list(n2.links) if l.to_node==b2];tn=lin(hexc(os.environ.get('TONE','#d6a493')));b2.inputs['Base Color'].default_value=(*tn,1);b2.inputs['Roughness'].default_value=.5;me.materials.append(m2);bad=(uvq[...,0].min(1)<a0+.002)|((1-uvq[...,1]).max(1)>b1-.002)|((1-uvq[...,1]).min(1)<b0+.002);me.polygons.foreach_set('material_index',bad.astype(np.int32));S.collection.objects.link(o);md=o.modifiers.new('s','SUBSURF');md.levels=md.render_levels=1
    def em(n,c,r,coat=0):
        m=bpy.data.materials.new(n);m.use_nodes=True;b=m.node_tree.nodes['Principled BSDF'];b.inputs['Roughness'].default_value=r;b.inputs['Coat Weight'].default_value=coat;b.inputs['Coat Roughness'].default_value=.02;b.inputs['Specular IOR Level'].default_value=.04 if n=='eye' else .5
        if isinstance(c,str):a=m.node_tree.nodes.new('ShaderNodeVertexColor');a.layer_name=c;m.node_tree.links.new(a.outputs[0],b.inputs['Base Color'])
        else:b.inputs['Base Color'].default_value=(*lin(np.array(c)),1)
        return m
    # глаза: радужка своего цвета, волокна, ободок, зрачок
    for j,e in enumerate(K['eyes']):
        c=np.array(e[:3]);R=e[3];n,mm=180,240;th=np.linspace(0,np.pi*.62,n);ph=np.linspace(0,2*np.pi,mm,endpoint=False);TH,PH=np.meshgrid(th,ph,indexing='ij');d=np.stack([np.sin(TH)*np.cos(PH),np.sin(TH)*np.sin(PH),np.cos(TH)],-1).reshape(-1,3);r=np.sin(TH).ravel()*R;fi=PH.ravel()
        Ri=5.95;rng=np.random.default_rng(4+j);fb=np.interp(fi,np.linspace(0,2*np.pi,361),np.convolve(np.tile(rng.random(360),3),np.ones(3)/3,'same')[360:721]);fb2=np.interp(fi,np.linspace(0,2*np.pi,121),np.r_[(z:=rng.random(120)),z[0]]);ir=lin(hexc(K['iris']))*np.array([1.15,.95,.75])*.8;q_=np.clip(r/Ri,0,1);col=np.where((r<Ri)[:,None],ir*(.5+.8*(fb*.6+fb2*.4))[:,None]*(1+.35*np.exp(-((q_-.42)/.12)**2))[:,None],np.array([.33,.30,.285]));ring=np.exp(-((r-Ri)/.55)**2);col=col*(1-.86*ring[:,None]);pp=1/(1+np.exp((r-2.05)/.10));col=col*(1-pp[:,None])+.004*pp[:,None];col=col*(1-.35*np.clip((r-8)/4,0,1)[:,None]*np.array([.2,.9,1.]))
        bulge=np.clip(1-(r/6.4)**2,0,1);X=d*(R-.03+.62*bulge[:,None]**1.0)
        if gaze is not None:
            g=np.array(gaze[j]);z_=g/np.linalg.norm(g);x_=np.cross([0,1,0],z_);x_/=np.linalg.norm(x_);y_=np.cross(z_,x_);X=X@np.stack([x_,y_,z_])
        X=(X+c)/1000;ii=np.arange(n*mm).reshape(n,mm);f=np.stack([ii[:-1],ii[1:],np.roll(ii[1:],-1,1),np.roll(ii[:-1],-1,1)],-1).reshape(-1,4);me=bpy.data.meshes.new('e');me.from_pydata(Y(X).tolist(),[],f.tolist());ca=me.color_attributes.new('c','FLOAT_COLOR','POINT');ca.data.foreach_set('color',np.c_[col,np.ones(len(col))].astype(F32).ravel());me.shade_smooth();o=bpy.data.objects.new('e',me);me.materials.append(em('eye','c',.32,.02));S.collection.objects.link(o)
    for nm_,c,r in(('teeth',(.80,.76,.68),.25),('tongue',(.62,.32,.30),.4)):
        TB,tt=np.array(K[nm_][0]),K[nm_][1];lo_=np.asarray(K['teeth'][4]) if nm_=='teeth' else np.full(len(TB),.75);y_,z_=TB[:,1]-K['JR'][0],TB[:,2]-K['JR'][1];th=K['JR'][2]*jaw*lo_;TB[:,1]=K['JR'][0]+y_*np.cos(th)-z_*np.sin(th);TB[:,2]=K['JR'][1]+y_*np.sin(th)+z_*np.cos(th)+tz*lo_;me=bpy.data.meshes.new(nm_);me.from_pydata(Y(TB/1000).tolist(),[],tt.tolist());me.shade_smooth();o=bpy.data.objects.new(nm_,me);me.materials.append(em(nm_,c,r));S.collection.objects.link(o)
    # пряди
    A=P[T1]*1000;fn=np.cross(A[:,1]-A[:,0],A[:,2]-A[:,0]);fn/=np.maximum(np.linalg.norm(fn,axis=1,keepdims=True),1e-9)
    for k,(ti,bc,d,le,cl) in K['HAIR'].items():
        if k=='lash':le=np.asarray(le)*.55
        if k=='brow':le=np.asarray(le)*.8
        if not HAIR_ or k=='beard':continue
        ti,bc,d,le=map(np.asarray,(ti,bc,d,le));T=A[ti];root=T[:,0]+(T[:,1]-T[:,0])*bc[:,:1]+(T[:,2]-T[:,0])*bc[:,1:2];n_=fn[ti];M=5;s=np.linspace(0,1,M);dr={'scalp':.10,'brow':.30,'lash':-.38}[k];pts=np.stack([root+d*le[:,None]*x-n_*le[:,None]*dr*x*x*(1 if k!='lash' else 0)+(np.array([0,1,0])*le[:,None]*.42*x*x*np.sign(d[:,1:2]) if k=='lash' else 0) for x in s],1)/1000
        cu=bpy.data.hair_curves.new(k);cu.add_curves([M]*len(ti));cu.attributes['position'].data.foreach_set('vector',Y(pts.reshape(-1,3)).astype(F32).ravel());ra=cu.attributes.get('radius') or cu.attributes.new('radius','FLOAT','POINT');w0={'scalp':.045,'brow':.036,'lash':.017}[k]/1000;ra.data.foreach_set('value',np.tile(w0*(1-.85*s**1.5),len(ti)).astype(F32))
        m=bpy.data.materials.new(k);m.use_nodes=True;nt_=m.node_tree;nt_.nodes.clear();hb=nt_.nodes.new('ShaderNodeBsdfHairPrincipled');hb.parametrization='COLOR';hc=K['HC'].get(k,['#1a120d','#2a1d15']);c=(lin(hexc(hc[0]))*.4+lin(hexc(hc[1]))*.6)*(.38 if name=='hero' else 1.);hb.inputs['Color'].default_value=(*c,1);hb.inputs['Roughness'].default_value=.42;hb.inputs['Random Color' if 'Random Color' in hb.inputs else 'Random Roughness'].default_value=.25;ou=nt_.nodes.new('ShaderNodeOutputMaterial');nt_.links.new(hb.outputs[0],ou.inputs[0]);cu.materials.append(m);o=bpy.data.objects.new(k,cu);S.collection.objects.link(o)
    SKC=bpy.data.collections.new('receive_skin');EYC=bpy.data.collections.new('receive_eyes')
    for ob in S.objects:(EYC if ob.name.startswith('e') and ob.type=='MESH' else SKC).objects.link(ob)
    def area(p,tg,s,e,c=(1,1,1)):
        area_(p,tg,s,e,c,SKC);area_(p,tg,s*.13,e*.62,c,EYC)
    def area_(p,tg,s,e,c,rc):
        l=bpy.data.lights.new('a','AREA');l.energy=e;l.size=s;l.color=c;o=bpy.data.objects.new('a',l);o.location=p;o.light_linking.receiver_collection=rc;o.rotation_euler=(Vector(tg)-Vector(p)).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(o)
    ey=EY[1]/1000;bg=(.36,.38,.42);bs=.55
    if light=='soft':area((.5,-1.6,ey+.55),(0,0,ey),1.4,26,(1,.97,.93));area((-1.4,-1.1,ey+.1),(0,0,ey),1.6,9,(.88,.94,1));area((.3,1.2,ey+.8),(0,0,ey),.8,5)
    if light=='side':area((1.5,-.7,ey+.15),(0,0,ey),.9,34,(.93,.96,1));area((-1.2,-1.2,ey-.1),(0,0,ey),1.8,3.2,(1,.85,.6));bs=.18
    if light=='game': # пасмурный полдень, как в игре: солнце сквозь облака и холодное небо
        l=bpy.data.lights.new('s','SUN');l.energy=2.6;l.angle=.12;l.color=(1,.93,.84);o=bpy.data.objects.new('s',l);o.rotation_euler=(Vector((-.55,.55,-.72))).to_track_quat('-Z','Y').to_euler();S.collection.objects.link(o);bg=(.50,.58,.70);bs=.95
    if light=='night':area((.9,-.6,ey+1.6),(0,0,ey),.35,34,(1,.66,.34));area((-1.6,-.9,ey-.4),(0,0,ey),.5,10,(.55,.70,1));bg=(.02,.03,.05);bs=.6
    w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(*bg,1);w.node_tree.nodes['Background'].inputs[1].default_value=bs
    S.render.engine='CYCLES';S.cycles.device='CPU';S.cycles.samples=SP;S.cycles.use_denoising=True;S.cycles.max_bounces=5;S.cycles.transparent_max_bounces=8;S.view_settings.view_transform=os.environ.get('VT','AgX');S.view_settings.exposure=float(os.environ.get('EXPO','.35'));S.view_settings.look='AgX - Medium High Contrast' if os.environ.get('VT','AgX')=='AgX' else 'None';S.render.image_settings.file_format='PNG';return S
def shoot(S,mw,ang,sx,sy,w,h,out):
    cam=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',cam);o.matrix_world=Matrix(np.asarray(mw).tolist());S.collection.objects.link(o);S.camera=o;S.render.resolution_x=w;S.render.resolution_y=h;cam.sensor_fit='VERTICAL';cam.angle=ang;cam.shift_x=sx;cam.shift_y=sy;cam.clip_start=.02;S.render.filepath=out;bpy.ops.render.render(write_still=True)
BB=np.array([[1,0,0],[0,0,-1],[0,1,0]])
def shenv(v,mw,S): # свет снимка: карта окружения, дающая на коже ту же освещённость, что найдена по фото
    from scipy.optimize import nnls
    C=np.load('/home/claude/hp/light.npz')[v];fib=lambda n:(lambda i,g:np.stack([np.cos(2*np.pi*i/g)*np.sqrt(1-(1-2*(i+.5)/n)**2),np.sin(2*np.pi*i/g)*np.sqrt(1-(1-2*(i+.5)/n)**2),1-2*(i+.5)/n],1))(np.arange(n),(1+5**.5)/2)
    w=fib(260);n=fib(500);n=n[n[:,2]>.12];x,y,z=n.T;B=np.stack([np.ones_like(x),x,y,z,x*y,x*z,y*z,x*x-y*y,3*z*z-1],1);tn=lin(hexc('#cf9d86'));E=np.exp(np.clip(B@C,-3.2,1.2))/tn;A=np.clip(n@w.T,0,None)*4/len(w);gw=np.exp(8*(w@w.T-1));gw/=gw.sum(1,keepdims=True);Lp=(np.eye(len(w))-gw)*.10;Lb=np.diag(.05+.30*np.clip(.15-w[:,2],0,1));L=np.stack([nnls(np.vstack([A*(.4+z)[:,None],Lp,Lb*.25]),np.r_[E[:,k]*(.4+z),np.zeros(2*len(w))])[0] for k in range(3)],1)
    H_,W_=128,256;yy,xx=np.mgrid[0:H_,0:W_];lo=(xx+.5)/W_*2*np.pi-np.pi;la=np.pi/2-(yy+.5)/H_*np.pi;D=np.stack([-np.sin(lo)*np.cos(la)*-1,-np.cos(lo)*np.cos(la)*1,np.sin(la)],-1);D=np.stack([np.cos(la)*np.cos(lo),-np.cos(la)*np.sin(lo),np.sin(la)],-1)
    Dc=D.reshape(-1,3)@np.asarray(mw)[:3,:3];k=np.exp(38*(Dc@w.T-1));k/=np.maximum(k.sum(1,keepdims=True),1e-9);im=(k@L).reshape(H_,W_,3);px=np.ones((H_,W_,4),np.float32);px[...,:3]=im;i_=bpy.data.images.new('env',W_,H_,float_buffer=True);i_.colorspace_settings.name='Linear Rec.709' if 'Linear Rec.709' in [q.name for q in bpy.types.ColorManagedInputColorspaceSettings.bl_rna.properties['name'].enum_items] else 'Non-Color';i_.pixels.foreach_set(px[::-1].ravel());wd=S.world;t=wd.node_tree;e=t.nodes.new('ShaderNodeTexEnvironment');e.image=i_;b=t.nodes['Background'];t.links.new(e.outputs[0],b.inputs[0]);b.inputs[1].default_value=1.
    [bpy.data.objects.remove(o,do_unlink=True) for o in list(S.objects) if o.type=='LIGHT'];S.view_settings.view_transform='Standard';S.view_settings.look='None';S.view_settings.exposure=0.;S.render.film_transparent=True;print('свет',v,'невязка',float(np.abs(A@L-E).mean()/E.mean()))
for jb in jobs:
    a=jb.split(':');out='/tmp/cl_'+jb.replace(':','_').replace(',','-')+'.png'
    if a[0]=='ph':
        ref=json.load(open(os.environ['REF']));J=ref['cams'][a[1]];c=np.array(J['cam']);cx,cy=J['c0'];x0,y0,x1,y1=[float(v) for v in a[2].split(',')];s=float(K['s']);oy=float(K['oy']);r=c[:3]
        Cx,Sx,Cy,Sy,Cz,Sz=np.cos(r[0]),np.sin(r[0]),np.cos(r[1]),np.sin(r[1]),np.cos(r[2]),np.sin(r[2]);R=np.array([[Cz,-Sz,0],[Sz,Cz,0],[0,0,1]])@np.array([[1,0,0],[0,Cx,-Sx],[0,Sx,Cx]])@np.array([[Cy,0,Sy],[0,1,0],[-Sy,0,Cy]]);CN=np.array([0,7.9,.6]);T=np.array([c[3],c[4],-c[5]]);ew=(-T)@R+CN;ew=ew*s+np.array([0,oy,0]);mw=np.eye(4);mw[:3,:3]=BB@R.T;mw[:3,3]=BB@ew
        # взгляд: радужка туда, где она на снимке
        gz=None
        if 'iris' in ref and a[1] in ref['iris']:
            gz=[]
            for e in K['eyes']:
                C=np.array(e[:3])/1000;L=e[0]>0;ipx=ref['iris'][a[1]][1 if L else 0];ray=np.array([(ipx[0]-cx)/c[6],-(ipx[1]-cy)/c[6],-1.])@R;ray/=np.linalg.norm(ray);oc=ew-C;b_=oc@ray;rr=(e[3]+.3)/1000;D_=b_*b_-(oc@oc-rr*rr);t_=-b_-math.sqrt(max(D_,0));g=(ew+ray*t_-C);gz.append(g/np.linalg.norm(g))
        _n0=K['B'];_nv=K['st']['v_'+a[1]];_ci=np.where((np.abs(_n0[:,0])<.008)&(np.abs(_n0[:,1]*1000-(EY[1]-103))<9)&(_n0[:,2]>.10))[0];_dy=float((_nv[_ci]-_n0[_ci])[:,1].mean()*1000) if len(_ci) else 0.;_lev=float(_n0[_ci][:,2].mean()*1000-K['JR'][1]) if len(_ci) else 80.;jw_=float(np.clip(abs(min(_dy,0.))/max(_lev,40.)/abs(K['JR'][2]),0,1));_u=np.load('/home/claude/hp/mesh.npz')['u'];_iu=np.zeros(13380,int);_iu[_u]=np.arange(len(_u));_lp=np.load('/home/claude/hp/lips.npz');_l1=lambda B_:min(B_[_iu[_lp['ln']]][:,2][5:-5].mean(),B_[_iu[_lp['ll']]][:,2][5:-5].mean())*1000;_tz=min(0.,_l1(_nv)-_l1(_n0)+abs(_dy)*.15)-(1.5 if _dy<-7 else 0);print('челюсть',a[1],round(_dy,1),round(jw_,3));S=scene(shape('v_'+a[1]),a[3] if len(a)>3 else 'soft',gz,jw_,_tz);(shenv(a[1],mw,S) if len(a)>3 and a[3]=='sh' else None);shoot(S,mw,2*math.atan((y1-y0)/2/c[6]),((x0+x1)/2-cx)/(y1-y0),-((y0+y1)/2-cy)/(y1-y0),int((x1-x0)/(y1-y0)*HH),HH,out)
    else:
        yw=math.radians(float(a[1]));fv=17.5 if abs(float(a[1]))<60 else 20.;ex=EXPR[a[2] if len(a)>2 else 'n'];S=scene(shape(None,ex),a[3] if len(a)>3 else 'soft',None,ex.get('jaw',0.));ey=EY/1000;tg=Vector((0,-.02 if abs(yw)<1 else -.045,ey[1]-.012));ds=1.05;p=Vector((math.sin(yw)*ds,-math.cos(yw)*ds+tg.y+.02,ey[1]+.0));o=(tg-p).to_track_quat('-Z','Y').to_matrix().to_4x4();o.translation=p;shoot(S,np.array(o),math.radians(fv),0,0,int(HH*.82),HH,out)
    print('ГОТОВО',out,flush=True)
