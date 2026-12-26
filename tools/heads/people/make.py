import json
from chars import *
def lr(n,w):return {n%'l':w,n%'r':w}
MS=lambda m,w,h=.5,age='young':macro('male',m,w,h,age=age); FM=lambda m,w,h=.5,age='young':macro('female',m,w,h,age=age)
EX=lambda **k:{X_+a.replace('_','-'):v for a,v in k.items()}
REST=lambda n,v,w:{k:x*w for k,x in json.load(open(f'/home/claude/like/{n}.json'))['cams'][v]['expr'].items() if '/mouth-' in k} # покой: доля своей мимики с фото
SMK=EX(mouth_corner_puller=.35)
JK5=dict(name='male_casualsuit05',comp=[0,1]);TS=dict(name='male_casualsuit06',comp=[0],logo=[(.02,.0,.99,.42)]);LS=dict(name='male_casualsuit02',comp=[1],logo=[(.40,.08,.66,.27)]);SH=dict(name='male_casualsuit03',comp=[0]);JN=dict(name='male_casualsuit06',comp=[1]);FT=dict(name='female_casualsuit01',comp=[0],logo=[(.68,.12,.90,.36)]);FJ=dict(name='female_casualsuit01',comp=[1]);OV=dict(name='male_worksuit01')
BT_=dict(name='toigo_suit_with_jacket_and_bowtie');NIKE='shoes05';BOOT='shoes03';OXF='shoes01'
C={
 'hero':dict(H=1.80,mac=MS(.5,.52),tg={},fit='/home/claude/like/hero4.d.npz',ct='/home/claude/like/hero4.ct.npz',ph='hero4',beardon=1,stub=.72,fpaint=1,fur=1,photo=1e-9,skinp='/home/claude/like/hero4.skin.npz',tone='#cf9d86',skin='young_caucasian_male2',nolash=1,hair='#432d20',scalpc='#4a3223',scalpd='#23160e',scalp=.97,irisc='#533a27',lipc='#b5655d',beardc='#6e4230',brow=('eyebrow012','#4b3223'),eye='grey',sth=dict(scalp=['#1c120c','#503827'],brow=['#2a1c14','#51392a'],lash=['#0d0805','#1d140e'],beard=['#5a3b29','#8d5f44']),cards=[('hs_hero','_sm')],quilt=dict(step=92,puff=1.15),
   wear=[dict(TS,cols='#8f8a9c',front=1,infl=-.02),dict(JK5,comp=[1],cols='#3a2c2a',sub=1,infl=.035,gain=1.5),dict(JN,cols='#2b303c',gain=1.5)],shoes=(NIKE,'#1c1c1f'),collar=dict(c='#1d181a',open=.52),hs=.66,l0=.85,sc=1.),
 'kasper':dict(H=1.80,mac=MS(.38,1.),tg={'stomach/stomach-tone-decr':.7,'stomach/stomach-pregnant-incr':.28,**lr('armslegs/%s-upperarm-fat-incr',.7),**lr('armslegs/%s-lowerarm-fat-incr',.4),'hip/hip-scale-horiz-incr':.15},fit='/home/claude/like/kasper4.d.npz',ct='/home/claude/like/kasper4.ct.npz',ph='kasper4',photo=1e-9,beardon=1,skinp='/home/claude/like/kasper4.skin.npz',tone='#d49a86',skin='young_caucasian_male2',nolash=1,hair='#4a382c',scalpc='#6a5040',irisc='#5a4a35',lipc='#b5605c',beardc='#5e3b28',brow=('eyebrow012','#5f4532'),eye='brownlight',cards=[('hs_kasper','_sm'),('bd_kasper','_bd')],freck=.55,sth=dict(scalp=['#2c1f17','#6e523d'],brow=['#5a4231','#8f6d54'],lash=['#1d1510','#3a2b21'],beard=['#3e2618','#85583a']),
   wear=[dict(TS,cols='#b8301f',gain=1.15,infl=.05,sc=.8),dict(JN,cols='#24262b',gain=1.4)],shoes=(NIKE,'#f2f1ec'),l0=.8,sc=.9),
 'utug':dict(H=1.80,mac=MS(.5,.42),tg={},fit='/home/claude/like/utug4.d.npz',ct='/home/claude/like/utug4.ct.npz',ph='utug4',photo=1e-9,skinp='/home/claude/like/utug4.skin.npz',stub=.10,tone='#d6a493',skin='young_caucasian_male2',nolash=1,hair='#584435',scalpc='#8a6c57',scalp=.94,irisc='#3a3d42',lipc='#b3696a',beardc='#8a6a50',brow=('eyebrow012','#76604f'),eye='grey',fur=1,hs=.58,
   wear=[dict(BT_,comp=[1,5,6,7,8,9,10,11,12],cols='#f4f3ef',use='solid',gain=2.2),dict(BT_,comp=[0],cols='#0d0d10',gain=1.5),dict(BT_,comp=[4,2,3],cols='#0b0b0e',gain=1.5),dict(BT_,comp=[13,14,15],cols='#08080a',use='solid',gain=1.6,kind='leather',flat=1)],shoes=(OXF,'#141416'),l0=.85,sc=.9),
 'dyusha':dict(H=1.77,mac=MS(.6,.72),tg={'head/head-round':.55,'head/head-fat-incr':.3,'nose/nose-volume-incr':.4,'nose/nose-point-up':.3,**lr('cheek/%s-cheek-volume-incr',.4),**SMK},skin='young_caucasian_male',hair='#3a2a20',beard=.45,brow=('eyebrow012','#35261c'),eye='brown',
   wear=[dict(OV,cols=[(None,'#2f4d74'),((.36,.02,.68,.36),'#b9b2a4')],gain=1.7,grime=1)],shoes=(BOOT,'#3a2c22'),sc=.8),
 'roma':dict(H=1.80,mac=MS(.42,.36),tg={'head/head-oval':.4,'nose/nose-hump-incr':.45,'nose/nose-scale-vert-incr':.3,'chin/chin-width-decr':.3,**lr('cheek/%s-cheek-inner-decr',.3)},skin='middleage_caucasian_male',hair='#17120f',beard=.8,brow=('eyebrow009','#120d0a'),eye='darkbrown',hairm=('short02','#1b1512'),
   wear=[dict(LS,cols='#cfcabd',gain=1.7),dict(JN,cols='#23252b',gain=1.5)],shoes=(NIKE,'#d8d6d0'),sc=.8),
 'sasha':dict(H=1.83,mac=MS(.55,.45),tg={'head/head-rectangular':.4,'chin/chin-jaw-drop-incr':.2,'nose/nose-scale-depth-decr':.2,'eyes/l-eye-trans-out':.2,'eyes/r-eye-trans-out':.2},skin='young_caucasian_male2',hair='#6b4a2e',beard=.35,brow=('eyebrow004','#4a3322'),eye='green',hairm=('culturalibre_hair_02','#7a5635'),
   wear=[dict(TS,cols='#2a2c30',front=1,infl=-.02),dict(JK5,cols='#5a6040',infl=.02,gain=1.7),dict(JN,cols='#3b4d66',gain=1.8)],shoes=(OXF,None),sc=.8),
 'vika':dict(H=1.69,mac=FM(.5,.42),tg={'head/head-oval':.3,'mouth/mouth-upperlip-volume-incr':.4,'mouth/mouth-lowerlip-volume-incr':.45,**lr('eyes/%s-eye-scale-incr',.25),**lr('cheek/%s-cheek-bones-incr',.35),'nose/nose-scale-horiz-decr':.3,**EX(mouth_corner_puller=.25)},skin='young_caucasian_female',tint=[1.02,.955,.91],hair='#4a2c1f',brow=('eyebrow001','#3a241a'),eye='brown',hairm=('long01','#3d2117'),lash='eyelashes01',lip=('#a3323a',.75),makeup=1,hcut=.62,
   wear=[dict(FT,cols='#d9d2c8',gain=1.6,front=1,infl=-.02),dict(JK5,cols='#a81c2a',infl=-.045,gain=1.7),dict(FJ,cols='#25272f',gain=1.5)],shoes=(BOOT,'#1c1a1b'),kind2='leather',l0=.7,sc=.9),
 'nadya':dict(H=1.66,mac=FM(.45,.46),tg={'head/head-round':.35,'nose/nose-point-up':.4,'nose/nose-scale-vert-decr':.3,**lr('eyes/%s-eye-scale-incr',.3),**EX(mouth_corner_puller=.3)},skin='young_caucasian_female2',tint=[1.04,1.0,.97],hair='#8a6540',brow=('eyebrow010','#6b4a30'),eye='blue',hairm=('ponytail01','#c39a62'),lash='eyelashes02',lip=('#b5555a',.5),makeup=.5,
   wear=[dict(FT,cols='#1f2024',gain=1.6,front=1,infl=-.02),dict(JK5,cols='#cfc6b5',infl=-.045,gain=1.5),dict(FJ,cols='#3f5878',gain=1.8)],shoes=(NIKE,'#e6e3dc'),sc=.8),
 'yana':dict(H=1.72,mac=FM(.55,.36),tg={'head/head-invertedtriangular':.4,'chin/chin-height-decr':.2,'nose/nose-scale-vert-incr':.15,**lr('eyes/%s-eye-corner2-up',.45),**lr('cheek/%s-cheek-bones-incr',.4)},skin='young_caucasian_female',tint=[.98,.96,.95],hair='#17110f',brow=('eyebrow008','#15100d'),eye='green',hairm=('toigo_blunt_bob_with_bangs','#231a18'),lash='eyelashes01',lip=('#8d2f3a',.55),makeup=.9,
   wear=[dict(OV,cols=[(None,'#c8c2b4'),((.36,.02,.68,.36),'#2c5a63')],gain=1.35,paint=1)],shoes=(BOOT,'#2a2523'),sc=.8),
 'dream':dict(H=1.70,mac=FM(.5,.42),tg={},skin='young_caucasian_female',hair='#4a3224',brow=('eyebrow001','#3a261a'),eye='brown',hairm=('braid01','#33211a'),lash='eyelashes02',wear=[dict(FT,cols='#b79a72',gain=1.6),dict(FJ,cols='#1c1e26',gain=1.5)],shoes=(BOOT,'#2a1f18'),sc=.5),
 'rival':dict(H=1.84,mac=MS(.8,.5),tg={'head/head-square':.5,'chin/chin-prominent-incr':.4,'nose/nose-hump-incr':.3,**lr('eyes/%s-eye-height2-decr',.4),**EX(eyebrows_left_down=.5,eyebrows_right_down=.5)},skin='young_caucasian_male',tint=[.96,.92,.9],hair='#1c1815',beard=.75,brow=('eyebrow012','#15110e'),eye='ice',hairm=('short04','#2a2420'),
   wear=[dict(TS,cols='#e4e4e6',front=1,infl=-.02),dict(JK5,cols='#17181b',infl=.02,gain=1.7,kind='leather'),dict(JN,cols='#1b1c20',gain=1.6)],shoes=(NIKE,'#f0f0f0'),sc=.8),
 'batya':dict(H=1.76,mac=MS(.5,.62,.45,'old'),tg={'nose/nose-volume-incr':.45},skin='old_caucasian_male',tint=[.93,.88,.84],hair='#9a948b',beard=1.05,beardc='#b8b2a8',brow=('eyebrow009','#8a847a'),eye='bluegreen',
   wear=[dict(SH,cols='#5a5348',front=1,infl=-.03,gain=1.7),dict(JK5,cols='#4d4c3a',infl=.03,gain=1.6,grime=1),dict(JN,cols='#33332f',gain=1.6)],shoes=(BOOT,'#241f1b'),sc=.8),
 'cop':dict(H=1.80,mac=MS(.62,.62,.5),tg={'head/head-rectangular':.35,'chin/chin-width-incr':.3,**EX(eyebrows_left_down=.35,eyebrows_right_down=.35)},skin='middleage_caucasian_male',hair='#3a3028',beard=.12,brow=('eyebrow002','#2a211b'),eye='grey',
   wear=[dict(SH,cols='#8fa3bb',front=1,infl=-.03),dict(JK5,cols='#16203c',infl=.035,gain=1.6,strip=1),dict(JN,cols='#141a2c',gain=1.5)],shoes=(BOOT,'#101012'),sc=.7),
 'grom':dict(H=1.82,mac=MS(.6,.7,.5),tg={'head/head-square':.5,'nose/nose-hump-incr':.4,**lr('eyes/%s-eye-bag-incr',.6),'mouth/mouth-angles-down':.5,**EX(eyebrows_left_down=.6,eyebrows_right_down=.6)},skin='middleage_caucasian_male',tint=[.95,.9,.88],hair='#6d6862',beard=.25,beardc='#8a857d',brow=('eyebrow012','#4a453f'),eye='ice',hairm=('short04','#7d7871'),
   wear=[dict(SH,cols='#aab4c2',front=1,infl=-.03),dict(JK5,cols='#131a30',infl=.03,gain=1.7,strip=0),dict(JN,cols='#10141f',gain=1.5)],shoes=(BOOT,'#0e0e10'),sc=.8),
 'm1':dict(H=1.78,mac=MS(.5,.55),tg={'head/head-fat-incr':.2},skin='young_caucasian_male',hair='#3a2c20',beard=.5,brow=('eyebrow012','#3a2c20'),eye='brown',wear=[dict(LS,cols='#c8c4ba',front=1,infl=-.02),dict(JK5,cols='#b9b6ae',infl=.02,gain=1.6,free=1),dict(JN,cols='#33383f',gain=1.6)],shoes=(NIKE,'#55524d'),sc=.5),
 'm2':dict(H=1.75,mac=MS(.4,.35),tg={'head/head-oval':.5},skin='middleage_caucasian_male',hair='#2a1e17',beard=0,brow=('eyebrow004','#2a1e17'),eye='brown',hairm=('short01','#3a2a1e'),wear=[dict(LS,cols='#b9b6ae',gain=1.6,free=1),dict(JN,cols='#3c4c62',gain=1.7)],shoes=(NIKE,'#c8c6c0'),sc=.5),
 'f1':dict(H=1.67,mac=FM(.45,.45),tg={'head/head-round':.3},skin='young_caucasian_female2',hair='#5a4028',brow=('eyebrow008','#4a3422'),eye='grey',hairm=('bob02','#7a5838'),lash='eyelashes02',lip=('#a84a50',.5),makeup=.5,wear=[dict(FT,cols='#3a3c44',front=1,infl=-.02),dict(JK5,cols='#b9b6ae',gain=1.6,free=1,infl=-.045),dict(FJ,cols='#25272f',gain=1.5)],shoes=(BOOT,'#2a2523'),sc=.5),
 'zina':dict(H=1.56,mac=FM(.35,.80,.4,'old'),tg={'head/head-round':.5,'nose/nose-volume-incr':.5,**lr('cheek/%s-cheek-volume-incr',.4),**EX(mouth_corner_puller=.15)},skin='old_caucasian_female',tint=[1.0,.93,.89],hair='#b9b4ac',brow=('eyebrow004','#8d877e'),eye='bluegreen',scarfh=dict(c='#8e2529',sd=4),
   wear=[dict(FT,cols='#6d4a55',gain=1.6,front=1,infl=-.02),dict(JK5,comp=[1],cols='#4a3d52',sub=1,infl=.05,gain=1.35),dict(name='female_elegantsuit01',comp=[0],cols='#4a3f3a',infl=.10,gain=1.3),dict(FJ,cols='#2a2320',gain=1.2)],quilt=dict(step=78,puff=1.0),shoes=(BOOT,'#4a4642'),scalp=.2,sc=.55),
 'galya':dict(H=1.62,mac=FM(.4,.66,.45,'old'),tg={'head/head-oval':.4,'chin/chin-prominent-incr':.3,'nose/nose-hump-incr':.35,**EX(mouth_corner_puller=.2)},skin='old_caucasian_female',tint=[1.02,.96,.92],hair='#a89c8c',brow=('eyebrow001','#6f6152'),eye='brown',hairm=('rehmanpolanski_hair_bun_brown','#a8997f'),lip=('#a34a50',.45),beret=dict(c='#6d4a58'),
   wear=[dict(FT,cols='#cfc6b8',gain=1.5,front=1,infl=-.02),dict(JK5,cols='#4a5a52',infl=.035,gain=1.4),dict(name='female_elegantsuit01',comp=[0],cols='#3a3c46',infl=.08,gain=1.4),dict(FJ,cols='#3b2f2a',gain=1.2)],shoes=(BOOT,'#2a211d'),sc=.55),
 'semen':dict(H=1.73,mac=MS(.45,.42,.45,'old'),tg={'head/head-oval':.3,'nose/nose-volume-incr':.5,'nose/nose-hump-incr':.3},skin='old_caucasian_male',tint=[.95,.88,.83],hair='#a39e96',beard=1.0,beardc='#c2beb6',brow=('eyebrow009','#9a958c'),eye='blue',
   wear=[dict(SH,cols='#4a5a6a',front=1,infl=-.03,gain=1.7),dict(JK5,cols='#c25a22',infl=.03,gain=1.35,strip=1,grime=1),dict(JN,cols='#38414c',gain=1.6,grime=1)],shoes=(BOOT,'#2a2a28'),sc=.55),
 'valera':dict(H=1.79,mac=MS(.6,.62,.5),tg={'head/head-square':.4,'nose/nose-hump-incr':.3,'chin/chin-width-incr':.2},skin='middleage_caucasian_male',tint=[1.,.95,.92],hair='#3a2f26',beard=.8,beardc='#4a3d32',brow=('eyebrow012','#33291f'),eye='green',
   wear=[dict(OV,cols=[(None,'#4a4f42'),((.36,.02,.68,.36),'#6b3a34')],gain=1.5,grime=1)],shoes=(BOOT,'#2b2622'),sc=.55),
 'lyuda':dict(H=1.64,mac=FM(.45,.72,.5),tg={'head/head-round':.45,**lr('cheek/%s-cheek-volume-incr',.35),'mouth/mouth-lowerlip-volume-incr':.3,**EX(mouth_corner_puller=.3)},skin='middleage_caucasian_female',tint=[1.03,.97,.94],hair='#6a2a22',brow=('eyebrow010','#3a2018'),eye='green',hairm=('toigo_curled_under_bob_with_bangs','#6b2a22'),lash='eyelashes01',lip=('#b3283c',.7),makeup=.8,
   wear=[dict(FT,cols='#d9d2c4',gain=1.5,apr='#2c5f73'),dict(name='female_elegantsuit01',comp=[0],cols='#33343c',infl=.06,gain=1.4,apr='#2c5f73'),dict(FJ,cols='#2a2628',gain=1.3)],shoes=(BOOT,'#1c1a1b'),sc=.55),
}
def hue(im,al,c,cat):
    if cat!='hair':return (np.ones_like(im)*hexc(c)*(.75+.5*fbm(im.shape[1],im.shape[0],3,seed=2))[...,None]).astype(F32)
    l=lin(im);a=(al>.5) if al is not None else im.mean(2)>.02;L_=l.mean(2);m=np.median(L_[a]);k=np.clip(L_/max(m,1e-4),.10,3.2)**.85;return np.clip(srgb(lin(hexc(c))*k[...,None]*1.15),0,1).astype(F32)
def iris_(im,c,rp): # радужка своего цвета: рисунок волокон остаётся, тон, тёмный ободок и зрачок свои
    im=im.copy();k=im.shape[0]/1024;yy,xx=np.mgrid[0:im.shape[0],0:im.shape[1]]
    for cx,cy in((721,307),(301,717)):
        r=np.hypot(xx-cx*k,yy-cy*k)/k;m=r<124;g=im.mean(2);l=g/np.median(g[(r<105)&(r>40)]);f=hexc(c)*np.clip(l,.35,1.7)[...,None]**1.15*(1-.62*ss(88,118,r))[...,None]*(1+.18*ss(70,40,r)[...,None]);p=ss(rp+3,rp-3,r)[...,None];f=f*(1-p)+.012*p;a=ss(121,115,r)[...,None];im=np.where(m[...,None],im*(1-a)+f*a,im)
    return im.astype(F32)
# лица без фото: естественная форма и мимика (bl/natural.py)
for _n in('vika','nadya','yana','dream','roma','sasha','dyusha','batya','grom','rival','cop'):
    if _n in C and os.path.exists(f'/home/claude/like/n_{_n}.d.npz') and not os.environ.get('NAT0'):C[_n]['tg']={a_:v_ for a_,v_ in C[_n]['tg'].items() if 'expression' not in a_};C[_n].update(fit=f'/home/claude/like/n_{_n}.d.npz',ct=f'/home/claude/like/n_{_n}.ct.npz')
def tuck(V,o): # полость рта и глазницы внутри головы: отодвинуть от кожи, чтобы не просвечивали сквозь неё
    import scipy.sparse as sp,scipy.sparse.csgraph as cg
    a,b,sm=scalp(o['skin']);H,Wd=a.shape[:2];uc=BUV[BTU].mean(1);c=a[((1-uc[:,1])*(H-1)).astype(int).clip(0,H-1),(uc[:,0]*(Wd-1)).astype(int).clip(0,Wd-1)];red=(W2[BT][:,:,3:5].sum(2).min(1)>.5)&(c[:,0]-c[:,1]>.28)
    f=BT[red];n=13380;A=sp.coo_matrix((np.ones(len(f)*3),(np.r_[f[:,0],f[:,1],f[:,2]],np.r_[f[:,1],f[:,2],f[:,0]])),(n,n));A=((A+A.T)>0).tocsr();k,l=cg.connected_components(A,directed=False);V=V.copy()
    for i in np.unique(l[f[:,0]]):
        q=np.where(l==i)[0]
        if (l[f[:,0]]==i).sum()<500:continue
        out=np.zeros(n,bool);out[np.unique(BT[~red])]=1;d=np.full(n,99);cur=out&(l==i);d[cur]=0
        for r in range(1,11):cur=(A@cur.astype(float)>0)&(l==i)&(d==99);d[cur]=r
        w=np.clip((d[q]-(1.1 if abs(V[q].mean(0)[0])<.1 else 0.))/2.6,0,1)[:,None];cen=V[q].mean(0);P=V[q]
        if abs(cen[0])<.1:t=cen+(P-cen)*np.array([.80,.80,.86])+np.array([0,0,-.06]) # рот
        else:t=cen+(P-cen)*np.array([.90,.90,.92])+np.array([0,0,-.035])
        V[q]=P+(t-P)*w
    return V
def write(name,o,OUT='/home/claude/game/site/ppl'):
    os.makedirs(OUT+'/s',exist_ok=True);male='male_' in o['skin'] or o['skin'].endswith('_male') or 'caucasian_male' in o['skin'];tg=dict(o['mac'])
    for k,v in o['tg'].items():
        assert k in T,k;tg[k]=tg.get(k,0)+v
    V0=shape(tg)
    if o.get('fit'):_f=np.load(o['fit']);V0=V0+_f['d']+(_f['r_'+o['fitr']] if 'fitr' in o else 0)
    if o.get('rbf'):r_=np.load(o['rbf']);V0=V0+np.exp(-(np.linalg.norm(V0[:,None]-r_['C'][None],axis=2)/(float(r_['s']) if 's' in r_ else .42))**2)@r_['cf']
    if o.get('fpaint'):
        V0=tuck(V0,o);_c=np.load(o['ct']);V0[_c['use']]+=.20*(_c['blinkL']+_c['blinkR'])+.26*(_c['squintL']+_c['squintR'])+.10*(_c['browDnL']+_c['browDnR']) # обычный спокойный взгляд, как в кадрах крупно
    V=slope(V0);tb=dict(tg)
    for s in('left','right'):tb[X_+f'eye-{s}-closure']=tb.get(X_+f'eye-{s}-closure',0)+1
    Vb0=shape(tb)+(V0-shape(tg));Vb=slope(Vb0);M,info=torest2(V,o['H']);hd=lambda n:((V[JT[n+'____tail']]@M[4][0].T+M[4][1]).mean(0)*1000)
    o['_mo']=(hd('oris05')+hd('oris01'))/2;o['_ch']=np.array([0,hd('jaw')[1]+3,0]);o['_jw']=60;dele=[];ps=[]
    lay=o['wear'];over=any(w['name']=='male_casualsuit05' for w in lay)
    for w in lay:
        w=dict(w);w.pop('keep',0);fr=w.pop('front',0);gr=w.pop('grime',0);pt=w.pop('paint',0);st=w.pop('strip',None);fre=w.pop('free',0);ap=w.pop('apr',None);kd=w.pop('kind','cloth');p,d=garment(V0,Vb0,kind=kd,**{'cols':w.pop('cols'),**w});p.free=fre
        if over and w['name'].endswith('05'):dele.append(Prox('outfit_male_casualsuit05').dele) # куртка закрывает руки
        elif w['name']!='male_casualsuit05':dele.append(d)
        if fr: # под курткой: без рукавов и спины
            q=smoothN(p.P,p.t);k=(p.W[:,[5,6,9,10]].sum(1)<.35);
            keep=k[p.t].all(1)&~((q[p.t][:,:,2].mean(1)<-.15)&(p.P[p.t][:,:,1].mean(1)<V[JT['neck01____head']].mean(0)[1]-.55));p.t=p.t[keep];p.tu=p.tu[keep]
        if name=='hero' and w['name'].endswith('06') and w['comp']==[0]:heather(p,'#6f6a80','#aaa5b4')
        if w['name'].endswith('05') and o.get('quilt'):quilt(p,V,M,o['quilt']);p.kind='quilt'
        if gr or pt or ap or st is not None:
            H,W=p.img.shape[:2];R=lbs2(p.P,p.W,M);a,_=rast((p.uv*[W,-H]+[0,H])[p.tu],p.t,np.concatenate([R,p.W[:,[5,6,9,10]].sum(1,keepdims=True)],1),W,H);y=a[...,1];n=fbm(W,H,70,seed=21)
            if gr:p.img=np.clip(p.img*(1-(ss(.42,.8,n)*.45+ss(.5,.9,fbm(W,H,160,seed=22))*.4)[...,None]*np.array([.42,.46,.52])*(.5+.5*ss(1.3,.7,y))[...,None]),0,1).astype(F32)
            if ap: # фартук: рисуется по форме, край ровный
                x_=np.abs(a[...,0]);arm=a[...,3];z_=a[...,2];wd=.075+.075*ss(1.36,1.10,y)+.02*ss(1.0,.8,y);sd=np.minimum.reduce([wd-x_,1.335-y,z_+.012,.3-arm]);strp=np.minimum.reduce([.013-np.abs(x_-.068),y-1.30,.3-arm]);belt=np.minimum.reduce([.016-np.abs(y-1.075),.4-arm]);m_=lambda d,e=.0025:ss(-e,e,d);k=np.maximum.reduce([m_(sd),m_(strp),m_(belt)])[...,None];edge=(np.exp(-((sd-.008)/.0022)**2)*(np.minimum.reduce([wd-x_,1.335-y])<.02))[...,None];pk=np.exp(-((np.maximum(np.abs(x_-.0)-.07,np.abs(y-.96)-.05))/.002)**2)[...,None]*(z_>0)[...,None];lum=p.img.mean(2,keepdims=True);lum=lum/max(.05,float(np.median(lum)));p.img=(p.img*(1-k)+np.clip(hexc(ap)*np.clip(lum,.35,1.25)*(1-.35*edge-.35*pk),0,1)*k).astype(F32)
            if pt:
                for i,(cc,sd) in enumerate([('#c22a2a',31),('#1f5fa8',32),('#e0b020',33),('#f2f2ee',34)]):f_=fbm(W,H,30,seed=sd);q_=np.quantile(f_[::7,::7],.985);k=ss(q_,q_+.02,f_)[...,None];p.img=(p.img*(1-k)+hexc(cc)*k).astype(F32)
            if st is not None:
                if st:
                    k=((np.abs(y-1.16)<.026)*(a[...,3]<.5)+(np.abs(y-1.15)<.024)*(a[...,3]>=.5)).clip(0,1)[...,None];p.img=(p.img*(1-k)+np.array([.80,.84,.86])*k).astype(F32)
                k=((np.abs(y-1.405)<.02)&(np.abs(np.abs(a[...,0])-.13)<.035)&(a[...,2]>-.1))[...,None]*1.;gd=np.array([.75,.62,.25]);p.img=(p.img*(1-k*.0)+gd*k*0).astype(F32)
        if o.get('kind2') and w['name'].endswith('05'):p.kind=o['kind2']
        ps.append(p)
    sn,sc_=o['shoes'];p,d=garment(V0,Vb0,sn,sc_ or '#ffffff',cat='shoes',keepcol=0 if sc_ else 1,gain=1.8 if sn!=BOOT else 3.,sc=.26,kind='leather');dele.append(d);ps.append(p)
    skin,rest=body(V,Vb,dele,o['skin'],o,M);ps=skin+ps
    pe=Prox(CAT['eyeMesh'].split('/')[-1][:-5]);k,l=comps(pe);f=np.isin(l[pe.t[:,0]],[1,3]);im,_=rd(f"eyes_{o['eye']}.png");im=iris_(im,o['irisc'],o.get('pupil',44)) if 'irisc' in o else im;P=pe.fit(V);WH=np.zeros((len(P),25));WH[:,4]=1;ps.append(Part(P,WH,pe.t[f],pe.tu[f],pe.uv,im,None,None,'eye',sc=.14))
    def cards(cat,n,c,gain,sc,kind='hair',cut=None,flip=0):
        it=item(cat,n);p=Prox(it['file'].split('/')[1][:-5]);mt=it['material'];im,al=rd(mt['diffuse']);im=hue(im,al,c,cat);P=p.fit(V);t,tu=p.t,p.tu
        W=np.zeros((len(P),25));ny=V[JT['neck01____head']].mean(0)[1];k=ss(ny+.9,ny-.9,P[:,1]);W[:,4]=1-k;W[:,2]=k
        if cut: # укоротить длинные
            y0=P[:,1].max();L=(y0-P[:,1]);P=P.copy();P[:,1]=y0-np.where(L>2.6,2.6+(L-2.6)*cut,L)
        q=Part(P,W,t,tu,p.uv,im,nmap(im.mean(2)*255,.035),al,kind,sc=sc,bl=p.fit(Vb)-p.fit(V));return q
    (None if o.get('fpaint') else ps.append(cards('eyebrows',o['brow'][0],o['brow'][1],1.5,.30)));lash='eyelashes'
    q=cards('eyelashes',o.get('lash','eyelashes04'),'#0a0706' if o.get('lash') else '#2a1d16',1.,.22);q.alpha=q.alpha*(1 if o.get('lash') else .62)
    if not o.get('nolash'):ps.append(q)
    if o.get('hairm'):ps.append(cards('hair',o['hairm'][0],o['hairm'][1],1.9,.36 if male else .42,cut=o.get('hcut')))
    if o.get('cards'):
        for sp,mk in o['cards']:q=cardhair(o,rest,V,M,globals()[sp],cv2.GaussianBlur(np.asarray(o[mk],F32),(0,0),3));ps.append(q)
    if o.get('scarfh'):cp=scarf(o['scarfh'],V,M);cp.rest=1;ps.append(cp)
    if o.get('beret'):
        cp,yr=beret(o['beret'],V,M);cp.rest=1
        for q in ps:
            if q.kind=='hair' and len(q.P)>900:y_=lbs2(q.P,q.W,M)[:,1];k_=~(y_[q.t]>yr).any(1);q.t=q.t[k_];q.tu=q.tu[k_]
        ps.append(cp)
    if o.get('collar'):
        cp=collar(o['collar'],V,M,info);cp.rest=1;ps.append(cp)
    ps=[used(p) for p in ps];AT=pack_atlas(ps,o['sc']*.5 if False else o['sc']);sm=o['sc']*.42
    G=dict(p=[],n=[],u=[],w=[],k=[],b=[],i=[]);nv=0
    for p in ps:
        R=p.P if getattr(p,'rest',0) else lbs2(p.P,p.W,M);nn=p.nv if getattr(p,'nv',None) is not None else smoothN(R,p.t);bl=warp(p.bl,p.W,M) if p.bl is not None else np.zeros_like(R);key=p.t.reshape(-1).astype(np.int64)*200000+p.tu.reshape(-1);uq,inv=np.unique(key,return_inverse=True);v=uq//200000;w=uq%200000
        G['p'].append(R[v]);G['n'].append(nn[v]);G['u'].append(p.auv[w]);G['w'].append(p.W[v]);G['b'].append(bl[v]);G['k'].append(np.full(len(v),KIND[p.kind]+(16 if getattr(p,'free',0) else 0)));G['i'].append(inv.reshape(-1,3)+nv);nv+=len(v)
    P=np.concatenate(G['p']);W=np.concatenate(G['w']);mn=min(0,P[W[:,[I['ftL'],I['toL'],I['ftR'],I['toR']]].sum(1)>.5][:,1].min());fw=W[:,[I['ftL'],I['toL'],I['ftR'],I['toR']]].sum(1);P[:,1]-=mn*fw
    info.update(eye=[((V[JT[f'eye.{s}____head']]@M[4][0].T+M[4][1]).mean(0)).round(4).tolist() for s in 'LR'],top=float(P[(W[:,4]>.9)][:,1].max()),male=bool(male),H=o['H'],mouth=(o['_mo']/1000).round(4).tolist(),s=float(info['s']))
    sk=rest[W2[:13380,4]>.9];
    def band(y):q=sk[np.abs(sk[:,1]-y)<.008];return [float(q[:,0].max()),float(q[:,2].min()),float(q[:,2].max())]
    ey=info['eye'][0][1];info['band']={str(d):band(ey+d/1000) for d in(0,20,40,55,70,85)}
    # очки: насколько близко к лицу встаёт оправа (упор — переносица, скаты носа, бровь)
    _f=rest[:13380];_t=np.asarray(BT);_t=_t[(_t<13380).all(1)];_t=_t[(W2[_t,4]>.9).all(1)];_e=(info['eye'][0][1]+info['eye'][1][1])/2+.0213;_b=np.array([[1,0,0],[0,1,0],[0,0,1],[.5,.5,0],[.5,0,.5],[0,.5,.5],[1/3,1/3,1/3]]);_q=np.einsum('bk,tkc->tbc',_b,_f[_t]).reshape(-1,3);_q=_q[(_q[:,2]>info['eye'][0][2])];_x=np.abs(_q[:,0])*1e3;_c=None
    for _d in range(0,8): # чуть ниже по носу оправа встаёт глубже: берём лучшую посадку
        _y=(_e-_d*1e-3-_q[:,1])*1e3;_xi=np.interp(_y,[0,2.4,8,15.5,22.5,29.8,36.7,40.6],[16,6.2,5,5.3,6.7,9.4,13.9,21]);_m=(_x<57)&(_y>.0)&(_y<41)&((_x>=_xi)|((_x<7)&(_y>3)&(_y<13.5)));_n=_q[:,2]+.0012+_x**2*3.2e-6-_y*3e-5+np.where((_y+_d<8)&(_x>12),.0006,.0004);_z=float(_n[_m].max());_k=np.where(_m)[0][_n[_m].argmax()];print('очки: ниже на',_d,'оправа z',round(_z,4),'упор x,y мм',_x[_k].round(1),_y[_k].round(1),'глаз z',info['eye'][0][2])
        if _c is None or _z+_d*.2e-3<_c[0]:_c=(_z+_d*.2e-3,_z,_d*1e-3)
    info['gz']=_c[1];info['gy']=_c[2]
    return ps,AT,G,P,W,info,V,M,rest
