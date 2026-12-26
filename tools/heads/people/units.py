from cine import *
o,V0,V,M,info=person('hero');rest=lambda v:lbs2(v,W2,M)
R0=rest(V);hw=W2[:,3]+W2[:,4];F=FQ[(FQ<13380).all(1)&(hw[FQ].min(1)>.0)&(R0[FQ][:,:,1].min(1)>1.40)];print('грани головы',len(F),info['eye'],info['s'])
u,inv=np.unique(F,return_inverse=True);Q=inv.reshape(-1,4);n=len(u);q1,S1=cc(Q,n);print('после',S1.shape,len(q1),abs(S1.sum(1)-1).max())
P0_=S1@R0[u];t=tri(q1);ey=np.array(info['eye']).mean(0);c=np.array([0,ey[1]-.035,.05]);col=np.array([[.62,.42,.34]])
ims=[draw(P0_,t,col,300,330,c,.85),draw(P0_,t,col,300,330,c,.85,.6)]
for U in UNITS:
    ix,d=target(X_+U);D=np.zeros((len(P0),3));D[ix]=d;D=D*float(info['s']);im=draw(S1@(R0[u]+D[u]),t,col,300,330,c,.85);cv2.putText(im,U,(4,14),0,.42,(255,255,255),1);ims.append(im)
while len(ims)%9:ims.append(ims[0]*0)
cv2.imwrite('/tmp/units.jpg',np.vstack([np.hstack(ims[i:i+9]) for i in range(0,len(ims),9)]),[1,85])
