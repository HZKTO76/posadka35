# итоговая карта кожи для конвейера: тон + крупный цвет + рисунок с фото; губы, брови, веки, родинки из снимков
import sys,numpy as np,cv2
F32=np.float32;SKN='/home/claude/like/hero4.skin.npz';BASE='/home/claude/hp/skin_base.npz'
import os,shutil
if not os.path.exists(BASE) or os.environ.get('NEWBASE'):shutil.copy(SKN,BASE)
S_=dict(np.load(BASE));Q=np.load('/tmp/tex_merge.npz');T=np.load('/tmp/tex_stage.npz');x,y,z,face=[T[k].astype(F32) for k in('x','y','z','face')];ax=np.abs(x);H_,W_=x.shape;PX=4.4
ss=lambda a,b,q:(lambda t:t*t*(3-2*t))(np.clip((q-a)/(b-a),0,1)).astype(F32);G=lambda q,s:cv2.GaussianBlur(q.astype(F32),(0,0),s);srgb=lambda c:np.where(c<=.0031308,c*12.92,1.055*np.maximum(c,1e-9)**(1/2.4)-.055);lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4);hexc=lambda h:np.array([int(h[i:i+2],16) for i in(1,3,5)])/255
Ym,Cm,Hm,Hc,cov=[Q[k].astype(F32) for k in('Ym','Cm','Hm','Hc','cov')];_xr=np.array([np.median(x[r][(face[r]>.9)&(np.abs(x[r])<.5)]) if ((face[r]>.9)&(np.abs(x[r])<.5)).sum()>40 else np.nan for r in range(H_)]);_rr=np.arange(H_)[~np.isnan(_xr)];_pf=np.polyfit(_xr[~np.isnan(_xr)],_rr,3);RC=float(np.polyval(_pf,0.));_mm=(face>.9)&(ax<.45)&(np.abs(y-8)<.7);_e=lambda q:np.nanmedian(np.abs(x[max(0,q-H_+1):min(H_,q+1)][::4,::4]+x[q-np.arange(max(0,q-H_+1),min(H_,q+1))][::4,::4])[_mm[max(0,q-H_+1):min(H_,q+1)][::4,::4]]);_rc2=min(range(int(2*RC)-240,int(2*RC)+241,4),key=_e);RC=_rc2/2;mir=lambda q:(lambda o:(o.__setitem__(slice(max(0,_rc2-H_+1),min(H_,_rc2+1)),q[np.clip(_rc2-np.arange(max(0,_rc2-H_+1),min(H_,_rc2+1)),0,H_-1)]),o)[1])(np.zeros_like(q));print('ось',RC,'расхождение мм',np.nanmedian(np.abs(x+mir(x))[(face>.9)&(ax<.5)&(np.abs(y-8)<.4)])*100)
lip=G(ss(.30,.72,np.load('/tmp/lipm.npy').astype(F32)),3.5);S_['lip']=lip.astype(np.float16);hair=np.clip(S_['hair'].astype(F32),0,1);hairw=G(cv2.dilate(hair,cv2.getStructuringElement(2,(61,61))),16);brd=np.clip(S_['beard'].astype(F32),0,1);inner=S_['inner'].astype(F32)
brow=G(cv2.dilate(np.clip(S_['brow'].astype(F32),0,1),np.ones((15,15))),6);eyeR=np.exp(-(((ax-.31)/.22)**6))*np.exp(-(((y-8.225)/.13)**6))*(z>1.05);lipw=G(cv2.dilate(lip,np.ones((21,21))),8);bdw=G(cv2.dilate(brd,np.ones((41,41))),14)
_mh=mir(Hm);_bad=G(((Hm<_mh-.22)&(brow<.25)&(lipw<.3)&(bdw<.3)&(ax<.5)&(np.abs(y-8.35)<.22)&(z>1.)).astype(F32),4);_bad=np.clip(_bad*2.5,0,1);_z9=G(((x>.08)&(x<.36)&(y>8.255)&(y<8.41)&(z>.9)).astype(F32),7)*(1-ss(.15,.5,brow));_bad=np.maximum(_bad,_z9);Hm=Hm*(1-_bad)+_mh*_bad;Hc=Hc*(1-_bad[...,None]);Cm=Cm*(1-_bad[...,None])+mir(Cm)*_bad[...,None];Ym=Ym*(1-_bad)+mir(Ym)*_bad
_lk=.5*np.clip(lipw*1.2,0,1);Hm=Hm*(1-_lk)+mir(Hm)*_lk;Cm=Cm*(1-_lk[...,None])+mir(Cm)*_lk[...,None];Ym=Ym*(1-_lk)+mir(Ym)*_lk;Hc=Hc*(1-_lk[...,None])+mir(Hc)*_lk[...,None]
# где крупной яркости верим: черты лица; на щеках и лбу оставляем треть
tr=np.clip(.32+.68*np.maximum.reduce([brow,lipw,bdw*.9,eyeR*.85]),0,1)
Yc=np.clip(Ym,-1.6,.16);L=Yc*tr;C=np.clip(Cm,-.30,.30);_cw=ss(.05,.4,cov)*face+1e-4;_f=lambda q,s:cv2.resize(np.dstack([cv2.GaussianBlur(cv2.resize((q[...,i]*_cw).astype(F32),None,fx=.125,fy=.125,interpolation=cv2.INTER_AREA),(0,0),s/8)/cv2.GaussianBlur(cv2.resize(_cw.astype(F32),None,fx=.125,fy=.125,interpolation=cv2.INTER_AREA),(0,0),s/8) for i in range(3)]),(W_,H_),interpolation=cv2.INTER_LINEAR);_c1=_f(C,11*PX);_k=np.clip(np.maximum(lipw,.5*eyeR),0,1)[...,None];_mid=ss(.62,.40,ax)[...,None];C=C*_k+(1-_k)*(np.clip(_c1,-.10,.10)*(.35+.45*_mid)+(C-_f(C,5*PX))*.5);C=C-np.median(C[(cov>.6)&(face>.9)&(ax<.5)&(y>7.3)&(y<8.9)],0);C=C*np.clip(.72+.25*lipw+.0*brow,0,1)[...,None]
_bh=G(cv2.dilate(brow,np.ones((61,61))),12);H=np.where(Hm>0,np.clip(Hm,0,.35)*(.45*(1-.9*_bh)),np.clip(Hm*(1.18-.18*np.maximum(brow,lipw)),-1.1,0));Yc=np.where(_bh>.05,np.minimum(Yc,.16-.14*_bh),Yc);L=Yc*tr;Hk=np.clip(Hc,-.18,.18)*.7
H=H*(1-.85*ss(.10,.45,hairw)*(1-brow));Hk=Hk*(1-ss(.10,.45,hairw))[...,None];C=C*(1-.8*ss(.10,.45,hairw))[...,None];A=(L+H)[...,None]+C+Hk;_lm=np.median((L+H)[(lip>.8)&(cov>.5)]);_la=np.log(np.array([.80,.50,.52]))[None,None]+(np.clip((L+H)-_lm,-.45,.30)*.75)[...,None]+.35*(C-np.median(C[(lip>.8)&(cov>.5)],0));A=A*(1-lip[...,None])+_la*lip[...,None];A=np.clip(A,-2.4,.22)
_fz=G(((ax>.07)&(ax<.47)&(y>8.268)&(y<8.37)&(z>.85)).astype(F32),7)*(1-ss(.12,.45,G(brow,3)));_b2=G(cv2.dilate(np.clip(S_['bk'].astype(F32),0,1),np.ones((9,9))),4);_fz=G(((ax>.07)&(ax<.47)&(y>8.268)&(y<8.40)&(z>.85)).astype(F32),7)*(1-ss(.10,.40,_b2));_fz=np.clip(_fz*1.25,0,1);_w=((1-_fz)**3*(1-brow)*(cov>.3)*(y<8.75)*(y>8.0)*(1-np.exp(-(((ax-.30)/.17)**6))*np.exp(-(((y-8.205)/.05)**6)))+1e-4).astype(F32);_ab=np.dstack([G(A[...,i]*_w,34)/np.maximum(G(_w,34),1e-5) for i in range(3)]);A=A*(1-_fz[...,None])+(np.clip(_ab,-.25,.05)-.05)*_fz[...,None]
_ld=(np.exp(-(((ax-.31)/.185)**6))*np.exp(-(((y-8.222)/.052)**6))*(z>1.0)).astype(F32);_ld=G(_ld,6)*.85;_al=np.dstack([G(A[...,i],16) for i in range(3)]);A=A*(1-_ld[...,None])+(_al*.8)*_ld[...,None]
# крыло носа с тёмной кромкой (x<0) берём с чистой стороны; виски и край щеки, снятые вскользь, без штрихов
_nz=G(((x<-.09)&(x>-.26)&(y>7.74)&(y<8.00)&(z>1.25)).astype(F32),9);A=A*(1-_nz[...,None])+mir(A)*_nz[...,None];H=H*(1-_nz)+mir(H)*_nz
_sc=G(((ax>.535)&(y<8.50)&(y>7.30)&(brow<.3)).astype(F32),18)*(1-ss(.2,.6,brow));_w5=(cov*(1-ss(.1,.4,hairw))*(1-brow)+1e-3).astype(F32);_a5=np.dstack([G(A[...,i]*_w5,34)/G(_w5,34) for i in range(3)]);A=A*(1-_sc[...,None]*.9)+_a5*_sc[...,None]*.9
_bw=np.clip(bdw*1.6,0,1)[...,None]*(1-lip[...,None]);_bl=A.mean(2,keepdims=True);A=A*(1-_bw)+(_bl*np.array([.80,1.0,1.16]))*_bw;_hm=ss(.55,.75,ax)[...,None];A=A*(1-_hm)+(A.mean(2,keepdims=True)*np.array([.85,1.,1.12]))*_hm
base=np.log(lin(hexc(os.environ.get('TONE','#cf9d86'))))[None,None];alb=base+A
tx=np.load('/home/claude/like/hero4.tex.npz')
for mx,my,mv in tx['moles']:
    X,Y=mx*2-2621,my*2-696;i0,j0=int(Y)-26,int(X)-26
    if i0<0 or j0<0 or i0+52>H_ or j0+52>W_:continue
    if hair[int(Y),int(X)]>.2 or brd[int(Y),int(X)]>.05 or brow[int(Y),int(X)]>.2 or lipw[int(Y),int(X)]>.2 or eyeR[int(Y),int(X)]>.4:continue
    yy,xx=np.mgrid[i0:i0+52,j0:j0+52];alb[i0:i0+52,j0:j0+52]-=(np.exp(-((xx-X)**2+(yy-Y)**2)/(2*(1.7+.16*mv)**2))*np.clip(.10+mv*.06,0,.6))[...,None]*np.array([.55,.95,1.15]);A[i0:i0+52,j0:j0+52]=alb[i0:i0+52,j0:j0+52]-base
# под челюстью и на краях, где только острые углы, цвет не из фото
under=ss(7.13,7.26,y+(1.3-np.minimum(z,1.3))*-.10);cv_=cov*face*(1-ss(.25,.7,hair))*np.where(ax>.74,.0,1)*G(under,10)
cv_=G(cv2.erode(cv_.astype(F32),np.ones((9,9))),5)*np.minimum(1,cv_*1.5)
# дыры: ноздри, щель рта, край век -> плавно из соседей
ok=(Q['cov']>.05).astype(F32)*(1-np.clip(inner,0,1));a4=cv2.resize(A*ok[...,None],None,fx=.25,fy=.25,interpolation=cv2.INTER_AREA);o4=cv2.resize(ok,None,fx=.25,fy=.25,interpolation=cv2.INTER_AREA);f=0;wt=0
for s in(3,9,27,70):w=G(o4,s);k=np.clip(w*4,0,1)*(1-wt);f=f+(G(a4,s)/np.maximum(w,1e-4)[...,None])*k[...,None];wt=wt+k
f=cv2.resize(f.astype(F32),(W_,H_),interpolation=cv2.INTER_LINEAR);ko=G(ok,3)*ok;ko=np.maximum(ko,ss(.2,.6,lip)*0);f=f*(1-lip[...,None])+_la*lip[...,None]*1.;A=A*ko[...,None]+f*(1-ko[...,None]);alb=base+A
fc=(np.exp(-((ax/.62)**8))*np.exp(-(((y-8.0)/.78)**8))*(z>.7)).astype(F32);cv_=np.maximum(cv_,G((1-ok)*fc,3)*fc*(1-ss(.25,.7,hair)))
S_['alb']=srgb(np.exp(alb)).astype(np.float16);S_['cov']=np.clip(cv_,0,1).astype(np.float16);S_['det']=((H-G(H,8))*(1-.9*_sc)*(1-.6*_ld)).astype(np.float16);np.savez_compressed(SKN,**S_)
view=lambda q:np.rot90((np.clip(q,0,1)*255).astype(np.uint8)[560:2380,:,::-1],-1);b_=np.ones((H_,W_,1))*hexc('#cf9d86');o=S_['alb']*S_['cov'][...,None]+b_*(1-S_['cov'][...,None]);cv2.imwrite('/home/claude/hp/o/t_zoom.jpg',view(o)[430:1300,330:1560],[1,92]);cv2.imwrite('/home/claude/hp/o/t_final.jpg',cv2.resize(view(o),None,fx=.72,fy=.72,interpolation=cv2.INTER_AREA),[1,92])
