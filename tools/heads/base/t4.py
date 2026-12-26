import ictfit as F,numpy as np,collections
Z=np.load('fit.npz');R=collections.defaultdict(dict)
for v in ['wed','mar','dis','cap','v10']:
    d=F.build(v);nm=[k for k in F.P[v]['pts'] if not ((k[:-1] if k[-1] in '+-' else k) in F.ONC) and (k in F.FIX or F.mh(F.sid(k)) is not None)]
    x=F.pj(d['pt'].at(Z['c'],Z['ex_'+v],w=Z['w0']+Z['w_'+v]),Z['cam_'+v],d['c0'])[0]
    for n,a,b in zip(nm,x,d['T']):R[n][v]=((a-b)/d['px']).round(1).tolist()
for n in sorted(R):print(n,R[n])
