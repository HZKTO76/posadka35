import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
OUT='/home/claude/game/site/ppl';TMP='/tmp/lod';os.makedirs(TMP,exist_ok=True);os.makedirs(OUT+'/s',exist_ok=True)
def zz(x):x=x.astype(np.int64);return np.where(x>=0,2*x,-2*x-1)
def planes16(x):x=x.astype(np.uint16);return (x&255).astype(np.uint8).tobytes()+(x>>8).astype(np.uint8).tobytes()
def d16(x):x=np.asarray(x,np.int64);return planes16(zz(np.diff(x,prepend=0))&65535)
def cache_order(ix):return ix
def pack_bin(path,D,lods,info,fur=None,ps=8000,us=16383):
    order=np.concatenate([l.reshape(-1) for l in lods]);u,f=np.unique(order,return_index=True);u=u[np.argsort(f)];mp=np.full(len(D['p']),-1);mp[u]=np.arange(len(u));L=[mp[l] for l in lods];n=len(u)
    p=np.round(D['p'][u]*ps).astype(np.int64);uv=np.round(np.clip(D['u'][u],0,1)*us).astype(np.int64);W=D['w'][u]
    si=np.argsort(-W,1)[:,:4];sw=np.take_along_axis(W,si,1);sw/=sw.sum(1,keepdims=True);q=np.round(sw*255).astype(int);q[:,0]+=255-q.sum(1);si[q==0]=0
    k=np.round(D['p'][u]*4e4).astype(np.int64);kk=k[:,0]*4000037+k[:,1]*2003+k[:,2]+(D['g'][u].astype(np.int64)<<52);_,fi,inv=np.unique(kk,return_index=True,return_inverse=True);weld=fi[inv.reshape(-1)]
    bl=np.clip(np.round(D['b'][u]/.016*127),-127,127).astype(np.int64)
    B=b''
    for c in range(3):B+=d16(p[:,c])
    for c in range(2):B+=d16(uv[:,c])
    for c in range(4):B+=si[:,c].astype(np.uint8).tobytes()
    for c in range(1,4):B+=q[:,c].astype(np.uint8).tobytes()
    B+=D['k'][u].astype(np.uint8).tobytes();B+=planes16(np.arange(n)-weld)
    for c in range(3):B+=(bl[:,c]&255).astype(np.uint8).tobytes()
    for l in L:
        if n<65536:B+=d16(l.reshape(-1))
    h=dict(ps=ps,us=us,n=n,l=[int(l.size) for l in L],**info)
    if fur is not None:
        fp,ft,fa=fur;h['fur']=[len(fp),int(ft.size)];q_=np.round(fp*16000).astype(np.int64)
        for c in range(3):B+=d16(q_[:,c])
        for c in range(fa.shape[1]):B+=d16(np.round(fa[:,c]).astype(np.int64))
        B+=d16(ft.reshape(-1))
    j_=json.dumps(h,separators=(',',':')).encode();j_+=b' '*(-len(j_)%4);raw=len(j_).to_bytes(4,'little')+j_+B;open(path,'wb').write(gzip.compress(raw,9,mtime=0));return n,os.path.getsize(path)
def scalp_fur(o,V,M,info): # участок головы под волосы
    a,b,sm=scalp(o['skin']);sm=o.get('_sm',sm).astype(F32);H,W=sm.shape;P=V[:13380];t,tu=BT,BTU;uvm=sm[((1-BUV[:,1])*H).astype(int).clip(0,H-1),(BUV[:,0]*W).astype(int).clip(0,W-1)];m=np.zeros(len(P));np.maximum.at(m,tu.max(1)*0+t[:,0],uvm[tu[:,0]]);np.maximum.at(m,t[:,1],uvm[tu[:,1]]);np.maximum.at(m,t[:,2],uvm[tu[:,2]])
    k=(m[t].max(1)>.05)&(W2[t][:,:,4].min(1)>.5);t=t[k];tu=tu[k];uv=BUV;W=W2[:13380]
    N_=smoothN(P,BT);t0=t.copy();P,W,m,t,tu,uv=[*subdiv(P,W,m[:,None],t,tu,uv)][:6];m=m[:,0]
    e=np.concatenate([t0[:,[0,1]],t0[:,[1,2]],t0[:,[2,0]]]);e.sort(1);ke=np.unique(e,axis=0);a_,b_=P[ke[:,0]],P[ke[:,1]];na,nb=N_[ke[:,0]],N_[ke[:,1]];d_=b_-a_;P[13380:13380+len(ke)]=(a_+3*((2*a_+b_-(d_*na).sum(1,keepdims=True)*na)/3)+3*((2*b_+a_+(d_*nb).sum(1,keepdims=True)*nb)/3)+b_)/8
    R=lbs2(P,W,M)*1000;u=np.unique(t);mp=np.full(len(R),-1);mp[u]=np.arange(len(u));R=R[u];t=mp[t];
    # точная маска по текстуре
    uvv=np.zeros((len(mp),2));uvv[np.unique(mp>=0)*0]=0;vv=np.zeros((len(u),2));tt=t.reshape(-1);vv[tt]=uv[tu.reshape(-1)];mk=cv2.GaussianBlur(sm,(0,0),4)[((1-vv[:,1])*H).astype(int).clip(0,H-1),(vv[:,0]*sm.shape[1]).astype(int).clip(0,sm.shape[1]-1)]
    ey=info['eye'][0][1]*1000;c=np.array([0,ey+22,28.]);d=R-c;d/=np.linalg.norm(d,axis=1,keepdims=True);cr=np.array([0,.86,-.5]);cr/=np.linalg.norm(cr);th=np.arccos(np.clip(d@cr,-1,1));f=np.array([0,.5,.86]);r_=np.array([1.,0,0]);x=d@r_;y=d@f;ln=np.hypot(x,y)+1e-6;hu=x/ln*th*92;hv=y/ln*th*92
    top=ss(ey+52,ey+88,R[:,1]);fr=ss(60,125,R[:,2])*ss(ey+38,ey+58,R[:,1]);le=(7.6+7.5*top+3.0*fr)*o.get('hs',1);cx=-.22*top*np.sin(x*2+.6);cy=-(1-top)*.75-.42*fr;cz=top*.75+.5*fr
    return R/1000,t,np.stack([hu*50,hv*50,mk*30000,le*1000,cx*10000,cy*10000,cz*10000],1)
def run(n):
    o=C[n];ps,AT,G,P,W,info,V,M,rest=write(n,o);D=dict(p=P,n=np.concatenate(G['n']),u=np.concatenate(G['u']),w=W,k=np.concatenate(G['k']),b=np.concatenate(G['b']));D['g']=np.concatenate([np.full(len(q),i) for i,q in enumerate(G['p'])]);ix=np.concatenate(G['i']).astype(np.uint32)
    ai=np.argmax(W,1);attr=np.concatenate([D['n'],D['u'],np.stack([W[:,[5,6]].sum(1),W[:,[9,10]].sum(1),W[:,[3,4]].sum(1)],1)],1).astype(F32);f=f'{TMP}/{n}';open(f+'.json','w').write(json.dumps(dict(n=len(P),m=int(ix.size),lock=0)));open(f+'.raw','wb').write(P.astype(F32).tobytes()+attr.tobytes()+ix.tobytes())
    big=o['sc']>=.7;print(subprocess.run(['node','/home/claude/lod/lod.mjs',f]+([str(o.get('l0',.6)),'.26','.10']),capture_output=True,text=True).stdout.strip().replace('\n',' | '))
    q_=rest[W2[:13380,4]>.9];q_=q_[np.abs(q_[:,1]-info['eye'][0][1])<.02];info['ear']=[float(q_[np.argmax(q_[:,0]),2])];_B=shape(MS_())[:13380];_k=(np.abs(_B[:,0])>.79)&(_B[:,2]<.80)&(_B[:,1]>7.45)&(_B[:,1]<8.6)&(W2[:13380,4]>.5);info['ear'].append(float(rest[_k][:,1].max()))
    L=[np.fromfile(f'{f}.l{i}',np.uint32) for i in range(3)];fur=scalp_fur(o,V,M,info) if o.get('fur') else None;kp={k:info[k] for k in('sh','fL','gL','tL','fR','gR','tR','eye','top','male','H','mouth','band','ear','gz','gy')};kp=json.loads(json.dumps(kp,default=float));kp={k:(np.round(v,4).tolist() if isinstance(v,list) else {a:np.round(b,4).tolist() for a,b in v.items()} if isinstance(v,dict) else v) for k,v in kp.items()}
    a=pack_bin(f'{OUT}/{n}.bin',D,L if big else L[1:],kp,fur);b=pack_bin(f'{OUT}/s/{n}.bin',D,[L[1],L[2]],kp,fur,4000,4095)
    c,al,nm=AT;im=(np.dstack([c[...,::-1],np.maximum(al,.035)])*255+.5).astype(np.uint8);ni=((nm[...,::-1]*.5+.5)*255+.5).astype(np.uint8);sz=[]
    for d,s,q in((OUT,1,82),(OUT+'/s',.42,74)):
        r=im if s==1 else cv2.resize(im,None,fx=s,fy=s,interpolation=cv2.INTER_AREA);cv2.imwrite(f'{d}/{n}c.webp',r,[cv2.IMWRITE_WEBP_QUALITY,q]);r=cv2.resize(ni,None,fx=s*.5,fy=s*.5,interpolation=cv2.INTER_AREA);cv2.imwrite(f'{d}/{n}n.webp',r,[cv2.IMWRITE_WEBP_QUALITY,q]);sz.append([os.path.getsize(f'{d}/{n}{x}.webp')//1024 for x in 'cn'])
    print(n,'полный',a,'мал',b,'текст КБ',sz,im.shape[:2]);return im
if __name__=='__main__':
    for n in(sys.argv[1].split(',') if len(sys.argv)>1 else C):run(n)
