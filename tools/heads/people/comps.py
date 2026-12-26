from prevlib import *
import cv2
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components as cc
def comps(p):
    n=len(p.r);e=np.concatenate([p.t[:,[0,1]],p.t[:,[1,2]]]);k,l=cc(coo_matrix((np.ones(len(e)),(e[:,0],e[:,1])),(n,n)),directed=False);return k,l
if __name__=='__main__':
    tiles=[]
    for g,n in [('outfits','male_casualsuit01'),('outfits','male_casualsuit02'),('outfits','male_casualsuit03'),('outfits','male_casualsuit05'),('outfits','male_casualsuit06'),('outfits','male_worksuit01'),('outfits','female_casualsuit01'),('outfits','female_sportsuit01'),('shoes','shoes01'),('shoes','shoes03'),('shoes','shoes05'),('hair','short02'),('hair','short03'),('hair','short04'),('hair','ponytail01'),('hair','long01')]:
        it=item(g,n);p=Prox(it['file'].split('/')[1][:-5]);k,l=comps(p);uv=p.uv
        V=shape(macro('female' if g=='hair' and n in('long01','ponytail01') or 'female' in n else 'male'));q=p.fit(V);out=[]
        for c in range(k):
            m=l==c;f=l[p.t[:,0]]==c
            if f.sum()<60:continue
            u=uv[p.tu[f].reshape(-1)];out.append((c,int(f.sum()),'y %.1f..%.1f'%(q[m,1].min(),q[m,1].max()),'uv %.2f %.2f %.2f %.2f'%(u[:,0].min(),u[:,1].min(),u[:,0].max(),u[:,1].max())))
        print(n,len(p.t),len(p.r),'del',len(p.dele),out[:8],len(out)); im=cv2.imread(A+'textures/'+it['material']['diffuse'],-1)
        if im.shape[2]==4: a=im[...,3:]/255.;im=(im[...,:3]*a+np.array([200,80,200])*(1-a)).astype(np.uint8)
        im=cv2.resize(im,(480,480),interpolation=cv2.INTER_AREA);cv2.putText(im,n,(5,20),0,.6,(0,255,0),2);tiles.append(im)
    cv2.imwrite('/tmp/ot.jpg',np.vstack([np.hstack(tiles[i:i+6]+[tiles[0]*0]*(6-len(tiles[i:i+6]))) for i in range(0,len(tiles),6)]),[1,82])
