from prevlib import *
ms=[];k=0
Vm=shape(macro('male'));Vf=shape(macro('female',height=.5));
for V,sx,L in ((Vm,'male',['male_casualsuit01','male_casualsuit02','male_casualsuit03','male_casualsuit04','male_casualsuit05','male_casualsuit06','male_worksuit01','male_elegantsuit01']),(Vf,'female',['female_casualsuit01','female_casualsuit02','female_elegantsuit01','female_sportsuit01','toigo_female_suit','toigo_female_double-breasted_suit'])):
    M=torest(V,1.772 if sx=='male' else 1.70)
    for n in L:
        it=item('outfits',n);p=Prox(it['file'].split('/')[1][:-5]);o=[(k%14)*.75,0,0];dl=np.zeros(len(V),bool);dl[p.dele]=1;kk=~dl[BT].any(1);B=lbs(V,W0,M);ms.append(mesh(B,BT[kk],BTU[kk],BUV,t=tex(item('skins','young_caucasian_'+sx)['material']['diffuse']),r=.55,o=o))
        Q=lbs(p.fit(V),p.weights(W0),M);m=it['material'];ms.append(mesh(Q,p.t,p.tu,p.uv,t=tex(m['diffuse']),nm=tex(m['normal']) if 'normal' in m else None,o=o,d=1));k+=1
dump(ms);print(k)
