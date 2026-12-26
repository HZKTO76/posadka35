from make import *
from scipy.optimize import least_squares
HV=np.where(W2[:13380,4]>.9)[0]
S=dict(H=1.80);base=shape(MS(.5,.52));mid=np.abs(base[:13380,0])<.03
# сагиттальный профиль спереди
c=np.where(mid&(W2[:13380,4]>.9)&(base[:13380,2]>.9))[0];c=c[np.argsort(base[c,1])]
F_=set(BT.reshape(-1).tolist());print(len(c))
def near(p,flt=None):
    q=HV if flt is None else HV[flt(base[HV])];return q[np.argmin(((base[q]-p)**2).sum(1))]
if __name__=='__main__':
    for i in c:print(i,base[i].round(2).tolist(),end=' ')
