from prevlib import *
import cv2
ms=[];Vm=shape(macro('male'));Vf=shape(macro('female'));k=0
def tint(f,rgb):
    im=cv2.imread(A+'textures/'+f,-1);n='t_'+f;g=im[...,:3].astype(float)/255 if im.ndim==3 else np.repeat(im[...,None],3,2)/255.;c=np.array(rgb[::-1]);o=np.clip(g*c*255*1.6,0,255).astype(np.uint8);cv2.imwrite('/home/claude/game/site/ptex/'+n,np.dstack([o,im[...,3]]) if im.ndim==3 and im.shape[2]==4 else o);return n
for V,sx,L in ((Vm,'male',['short01','short02','short03','short04','culturalibre_hair_01','culturalibre_hair_02','culturalibre_hair_05']),(Vf,'female',['bob01','bob02','long01','ponytail01','braid01','toigo_blunt_bob_with_bangs','rehmanpolanski_hair_bun_brown'])):
    for i,n in enumerate(L):
        s=.1;o=[i*.34,0 if sx=='male' else -.42,0];hd=(V[BT].mean(1)[:,1]>5.7);ms.append(mesh(V*s,BT[hd],BTU[hd],BUV,t=tex('skin_young_caucasian_%s.jpg'%sx),r=.5,o=o))
        it=item('hair',n);p=Prox(it['file'].split('/')[1][:-5]);ms.append(mesh(p.fit(V)*s,p.t,p.tu,p.uv,t=tint(it['material'].get('dye',it['material']['diffuse']),(.42,.30,.2)),r=.6,o=o,a=1))
        it=item('eyebrows','eyebrow006' if sx=='male' else 'eyebrow001');p=Prox(it['file'].split('/')[1][:-5]);ms.append(mesh(p.fit(V)*s,p.t,p.tu,p.uv,t=tex(it['material']['diffuse']),r=.6,o=o,a=1))
        p=Prox(CAT['eyeMesh'].split('/')[-1][:-5]);ms.append(mesh(p.fit(V)*s,p.t,p.tu,p.uv,t=tex('eyes_brown.png'),r=.1,o=o))
        it=item('eyelashes','eyelashes01' if sx=='female' else 'eyelashes02');p=Prox(it['file'].split('/')[1][:-5]);ms.append(mesh(p.fit(V)*s,p.t,p.tu,p.uv,t=tex(it['material']['diffuse']),r=.6,o=o,a=1))
dump(ms)
