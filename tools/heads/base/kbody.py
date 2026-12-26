# телосложение по снимкам: профиль туловища, плечи, руки, бёдра. Кости те же, плечи и таз чуть шире
import numpy as np
sm=lambda a,b,x:(lambda k:k*k*(3-2*k))(np.clip((x-a)/(b-a),0,1))
#        y    полуширина перёд  спина
PR=np.array([[-.4,2.35,1.55,-1.05],[.3,2.62,1.75,-1.45],[.8,2.86,2.45,-1.62],[1.3,3.06,3.02,-1.60],[2.0,3.18,3.32,-1.48],[2.8,3.12,3.16,-1.40],[3.5,2.95,2.78,-1.38],[4.2,2.80,2.48,-1.36],[4.9,2.66,2.20,-1.30],[5.5,2.52,1.80,-1.16],[6.0,2.35,1.35,-1.00],[6.6,1.9,1.0,-.75]])
def smooth_prof(y,k):
    from scipy.interpolate import PchipInterpolator as P;return P(PR[:,0],PR[:,k])(np.clip(y,PR[0,0],PR[-1,0]))
def body(F0,W2,J,skin,JT=None):
    """F0 все вершины, W2 веса, J(имя)->центр сустава; skin маска кожи"""
    X=F0.copy();x,y,z=F0.T;arm=W2[:,5:13].sum(1)+W2[:,21:25].sum(1);leg=W2[:,13:21].sum(1);tor=np.clip(1-arm-leg,0,1)
    zc=.35;ys=np.arange(-.6,6.8,.1);b=np.zeros((len(ys),3))
    ok=skin&(arm<.25)
    for i,q in enumerate(ys):
        m=ok&(np.abs(y-q)<.17);b[i]=[np.quantile(np.abs(x[m]),.985),np.quantile(z[m],.985),np.quantile(z[m],.015)]
    for k in range(3):b[:,k]=np.convolve(np.pad(b[:,k],3,'edge'),np.ones(7)/7,'valid')
    B=[np.interp(y,ys,b[:,k]) for k in range(3)];T=[smooth_prof(y,k) for k in(1,2,3)]
    sx=T[0]/B[0];szf=(T[1]-zc)/np.maximum(B[1]-zc,.3);szb=(zc-T[2])/np.maximum(zc-B[2],.3)
    t=np.clip((z-zc)/.5*.5+.5,0,1);sz=szb*(1-t)+szf*t
    Tx=np.stack([x*sx,y,zc+(z-zc)*sz],1)
    # круглее в плане: сечение ближе к овалу, без угловатых боков
    r=np.sqrt((Tx[:,0]/np.maximum(T[0],.1))**2+((Tx[:,2]-zc)/np.where(Tx[:,2]>zc,T[1]-zc,zc-T[2]))**2);tgt=np.clip(r,0,1.03);far=sm(.55,.95,r);rn=np.where(r>1e-3,(r*(1-far)+(.985*far+r*0)*1.0)/np.maximum(r,1e-3),1);rn=1+(rn-1)*.75
    To=np.stack([Tx[:,0]*rn,y,zc+(Tx[:,2]-zc)*rn],1)
    fd=sm(6.75,6.05,y)*sm(-.55,.25,y)
    sg=np.sign(x);out=np.zeros_like(X)
    # руки: сдвиг наружу и полнота вокруг кости
    S_,E_,Wr=[np.array(J(n)) for n in('upperarm01.L____head','lowerarm01.L____head','wrist.L____head')];D=np.zeros_like(X);ax=np.abs(x);Q=np.stack([ax,y,z],1)
    def seg(a,b_):
        d=b_-a;L=np.linalg.norm(d);u=d/L;s=np.clip(((Q-a)@u)/L,-.3,1.3);p=a+s[:,None]*(b_-a);return s,Q-p
    s1,r1=seg(S_,E_);s2,r2=seg(E_,Wr);k1=1.62-.34*sm(.35,1.05,s1);k2=1.30-.26*sm(.1,.85,s2);wa=W2[:,5]+W2[:,9];wl=W2[:,6]+W2[:,10];wh=np.clip(arm-wa-wl,0,1)
    da=r1*(k1-1)[:,None]*sm(-.25,.15,s1)[:,None];dl=r2*(k2-1)[:,None];sh=np.array([.50,.02,0.])
    arD=(wa[:,None]*da+wl[:,None]*dl)+arm[:,None]*sh;arD[:,0]*=sg
    # ноги: бедро и голень полнее, стойка шире
    H_,K_,F_=[np.array(J(n)) for n in('upperleg01.L____head','lowerleg01.L____head','foot.L____head')];s3,r3=seg(H_,K_);s4,r4=seg(K_,F_);k3=1.36-.16*sm(.4,1.,s3);k4=1.20-.12*sm(.3,1.,s4);wt=W2[:,13]+W2[:,17];wc=W2[:,14]+W2[:,18]
    lgD=wt[:,None]*r3*(k3-1)[:,None]*np.array([1,.15,1])+wc[:,None]*r4*(k4-1)[:,None]*np.array([1,.1,1])+leg[:,None]*np.array([.30,0,0]);lgD[:,0]*=sg;lgD*=(1-fd*tor)[:,None]
    toD=(To-F0)*(tor*fd)[:,None]
    D=toD+arD+lgD
    if JT: # суставы двигаются только вместе с костью
        for n,ix in JT.items():
            ix=np.asarray(ix);ix=ix[ix>=13380]
            if not len(ix):continue
            c=F0[ix].mean(0);s=np.sign(c[0]) if abs(c[0])>.05 else 0;k=n.split('.')[0]
            if any(q in k for q in('neck','head','eye','jaw','tongue','oris','special','temporalis','risorius','levator','oculi')):continue
            D[ix]=np.array([.50*s,.02,0]) if any(q in k for q in('upperarm','lowerarm','wrist','finger','metacarpal')) else np.array([.30*s,0,0]) if any(q in k for q in('upperleg','lowerleg','foot','toe')) else np.array([.25*s,0,0]) if any(q in k for q in('shoulder','clavicle')) and 'tail' in n else 0.
    return D
