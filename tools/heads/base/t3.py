import ictfit as F,numpy as np,sys
Z=F.IID;print('моды: средний сдвиг xyz мм на 1 СКО',[(k,(Z[k][:9409].mean(0)*10).round(1).tolist(),round(float((Z[k][F.LM68[45]]-Z[k][F.LM68[36]])[0]*10),2),round(float((Z[k][F.LM68[8]]-Z[k][F.LM68[27]])[1]*10),2)) for k in range(6)])
for lid,lex,mpw in((1.6,1.6,.10),(2.6,1.6,.10),(2.6,1.0,.10),(4.,1.2,.10)):
    c,cam,ex,D,tab=F.solve(['wed','mar','dis','cap','v10'],iters=26,lid=lid,lex=lex,mpw=mpw,log=0);print('=====',lid,lex,'rms',np.sqrt((c**2).mean()).round(2),'макс',np.abs(c).max().round(1),{k:v[:2] for k,v in tab.items()},'дистанции',{v:cam[v][5].round(1) for v in cam})
