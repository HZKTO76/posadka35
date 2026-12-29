"""View-ray QA of the engineer window on the real entrance-side city and decor P35M."""
from pathlib import Path
import json,csv,sys
import numpy as np
from StationSash import read

def load(path):
    for material,v,t in read(path):
        p=np.frombuffer(v,dtype='<f4').reshape(-1,9)[:,:3]*np.array([-.01,.01,.01])+[76.3,-72.4,0]
        f=np.frombuffer(t,dtype='<u4').reshape(-1,3)
        yield material,p[f]

def run(src,camera):
    eye=np.array(camera['eye'])
    p=[]
    for mesh in ['city_18','detail_18']:
        for mi,tri in load(src/(mesh+'.p35')):
            if mi==84 and mesh=='city_18':
                glass=tri[tri[:,:,0].min(axis=1)>.72].reshape(-1,3)
                corners=np.unique(glass,axis=0)
                corners=corners[np.lexsort((corners[:,1],corners[:,2]))]
                if corners.shape!=(4,3):raise ValueError('unexpected side pane')
            mask=((tri.max(axis=1)>[.7,1.1,3.5])&(tri.min(axis=1)<[4.1,2.65,4.5])).all(axis=1)
            if mask.any():p.append((mi,tri[mask]))
    details=np.concatenate([np.full(len(t),mi) for mi,t in p])
    tr=np.concatenate([t for _,t in p])
    a,b,c=tr.transpose(1,0,2)
    delta=eye-a;e1=b-a;e2=c-a;q=np.cross(delta,e1)
    def dot(x,y):return np.sum(x*y,axis=1)
    data=[]
    for i in range(9):
        for j in range(7):
            u,v=.05+i*.9/8,.05+j*.9/6
            point=((corners[0]*(1-u)+corners[1]*u)*(1-v)+(corners[2]*(1-u)+corners[3]*u)*v)
            d=point-eye;cross=np.cross(d,e2)
            det=dot(e1,cross);valid=abs(det)>1.e-10
            inv=np.divide(1.,det,out=np.zeros_like(det),where=valid)
            x=dot(delta,cross)*inv;y=dot(q,d)*inv;z=dot(e2,q)*inv
            hit=valid&(x>=-1.e-7)&(y>=-1.e-7)&(x+y<=1.+1.e-7)&(z>0)
            if not hit.any():raise ValueError('window ray missed')
            k=np.argmin(np.where(hit,z,np.inf))
            data.append((round(u,4),round(v,4),int(details[k]),round((z[k]-1.)*np.linalg.norm(d)*1000.,4)))
    return data

if __name__=='__main__':
    d,before,after=map(Path,sys.argv[1:])
    camera=json.loads((d/'Before/manifest.json').read_bytes())['views']['window']
    with (d/'Window.csv').open('w',newline='') as f:
        writer=csv.writer(f,lineterminator='\n');writer.writerow(('stage','horizontal','vertical','first_hit_material','distance_from_glass_mm'))
        for stage,folder in [('before',before),('after',after)]:
            rows=run(folder,camera)
            if len(rows)!=63 or any(r[2]!=84 or abs(r[3])>.02 for r in rows):
                raise ValueError('obstructed pane')
            if len(rows)!=63 or any(r[2]!=84 or abs(r[3])>.0001 for r in rows):
                raise ValueError('window glass obscured or displaced')
            writer.writerows((stage,)+r for r in rows)
            print(stage,len(rows),'rays, MI84 hits',sum(r[2]==84 for r in rows),'max abs distance mm',max(abs(r[3]) for r in rows))
