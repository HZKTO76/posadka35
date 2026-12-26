import cv2,numpy as np,json,math
from skimage.morphology import skeletonize
I=cv2.imread('map.png')[:2382,:2912].astype(int); b,g,r=I[...,0],I[...,1],I[...,2]; H,W=b.shape; S=1.2229
def near(c,t): return (abs(r-c[0])<=t)&(abs(g-c[1])<=t)&(abs(b-c[2])<=t)
u=lambda m:(m*255).astype(np.uint8)
K=lambda n:cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(n,n))
# здания
bm=near((217,208,201),5); bm=cv2.morphologyEx(u(bm),cv2.MORPH_CLOSE,K(3)); bm=cv2.morphologyEx(bm,cv2.MORPH_OPEN,K(3))
n,l,st,_=cv2.connectedComponentsWithStats(bm,connectivity=4); B=[]
def rects(m,ox,oy,depth=0):
    cs,_=cv2.findContours(m,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_NONE); out=[]
    for c in cs:
        a=cv2.contourArea(c)
        if a<10: continue
        (cx,cy),(w,h),an=cv2.minAreaRect(c)
        if depth<4 and a/(max(w*h,1))<.74 and a>90: # разрезать невыпуклые
            M=cv2.getRotationMatrix2D((cx,cy),an,1); R=cv2.warpAffine(m,M,(m.shape[1],m.shape[0]),flags=cv2.INTER_NEAREST); 
            x0,x1,y0,y1=int(cx-w/2),int(cx+w/2)+1,int(cy-h/2),int(cy+h/2)+1; x0=max(x0,0);y0=max(y0,0); sub=R[y0:y1,x0:x1]>0
            best=None
            for ax in(0,1):
                pr=sub.sum(ax).astype(float); L=len(pr)
                if L<8: continue
                for i in range(3,L-3):
                    d=abs(pr[max(0,i-3):i].mean()-pr[i:i+3].mean())
                    if best is None or d>best[0]: best=(d,ax,i)
            if best and best[0]>2:
                p=np.zeros_like(R);q=np.zeros_like(R)
                if best[1]==0: p[:,:x0+best[2]]=R[:,:x0+best[2]];q[:,x0+best[2]:]=R[:,x0+best[2]:]
                else: p[:y0+best[2]]=R[:y0+best[2]];q[y0+best[2]:]=R[y0+best[2]:]
                Mi=cv2.invertAffineTransform(M)
                for z in(p,q): out+=rects(cv2.warpAffine(z,Mi,(m.shape[1],m.shape[0]),flags=cv2.INTER_NEAREST),ox,oy,depth+1)
                continue
        out.append((cx+ox+.5,cy+oy+.5,w+2,h+2,an))
    return out
for i in range(1,n):
    x,y,w,h,a=st[i]
    if a<12: continue
    p=6; m=np.zeros((h+2*p,w+2*p),np.uint8); m[p:-p,p:-p]=(l[y:y+h,x:x+w]==i)*255
    B+=rects(m,x-p,y-p)
print('зданий',len(B))
# вода, лес
wt=cv2.morphologyEx(u(near((170,211,223),6)),cv2.MORPH_CLOSE,K(15))
def polys(m,eps,mina):
    cs,_=cv2.findContours(m,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_NONE); return [cv2.approxPolyDP(c,eps,True)[:,0].tolist() for c in cs if cv2.contourArea(c)>mina]
riv=polys(cv2.morphologyEx(wt,cv2.MORPH_OPEN,K(9)),1.5,3000)
fo=cv2.morphologyEx(u(near((173,209,158),8)|near((150,185,137),30)&(g>r+15)&(g>b+15)),cv2.MORPH_CLOSE,K(11)); fo=cv2.morphologyEx(fo,cv2.MORPH_OPEN,K(9)); forest=polys(fo,3,2500)
stream=u((cv2.morphologyEx(wt,cv2.MORPH_OPEN,K(9))==0)&(wt>0))
# дороги: белые и жёлтые, подписи поверх закрываются
rd=near((255,255,255),2)|near((247,250,191),6); rd=u(rd)
n,l,st,_=cv2.connectedComponentsWithStats(rd); 
rd2=np.zeros_like(rd)
for i in range(1,n):
    if st[i,4]>25: rd2[l==i]=255
rd2=cv2.morphologyEx(rd2,cv2.MORPH_CLOSE,K(9)); rd2=cv2.morphologyEx(rd2,cv2.MORPH_OPEN,K(3))
yel=cv2.dilate(u(near((247,250,191),6)),K(5))
sk=skeletonize(rd2>0); dt=cv2.distanceTransform(rd2,cv2.DIST_L2,5)
np.save('sk.npy',sk)
v=I.astype(np.uint8)*0+30; v[bm>0]=(90,90,160); v[wt>0]=(160,120,40); v[fo>0]=(40,80,40); v[rd2>0]=(120,120,120); v[sk]=(0,255,255)
for x,y,w,h,a in B: cv2.polylines(v,[cv2.boxPoints(((x,y),(w,h),a)).astype(int)],True,(255,200,120),1)
cv2.imwrite('dbg.png',cv2.resize(v,None,fx=.62,fy=.62,interpolation=cv2.INTER_AREA))
json.dump(dict(B=B,riv=riv,forest=forest),open('raw.json','w')); cv2.imwrite('rd.png',rd2); cv2.imwrite('yel.png',yel); cv2.imwrite('stream.png',stream)
print('река',[len(p) for p in riv],'лес',[len(p) for p in forest])
