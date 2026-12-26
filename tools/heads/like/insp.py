import sys;sys.path.insert(0,'/home/claude/assets/people')
from make import *
it=item('outfits','toigo_suit_with_jacket_and_bowtie');p=Prox(it['file'].split('/')[1][:-5]);k,l=comps(p);V=shape(MS(.5,.42));q=p.fit(V)
im,al=rd(it['material']['diffuse'])
for c in range(k):
    f=l[p.t[:,0]]==c;m=l==c
    if f.sum()<4:continue
    u=p.uv[p.tu[f]].mean(1);px=im[((1-u[:,1])*1023).astype(int).clip(0,1023),(u[:,0]*1023).astype(int).clip(0,1023)];print(c,int(f.sum()),'x %.2f..%.2f y %.2f..%.2f z %.2f..%.2f'%(q[m,0].min(),q[m,0].max(),q[m,1].min(),q[m,1].max(),q[m,2].min(),q[m,2].max()),'цвет',np.median(px,0).round(2),'uv',p.uv[p.tu[f]].reshape(-1,2).min(0).round(2),p.uv[p.tu[f]].reshape(-1,2).max(0).round(2))
print([t for t in T if 'stomach' in t or 'torso' in t or 'buttock' in t or 'hip' in t or 'arm' in t.split('/')[-1]][:70])
cv2.imwrite('/tmp/suit.jpg',(cv2.resize(im,(512,512))[...,::-1]*255).astype(np.uint8))
