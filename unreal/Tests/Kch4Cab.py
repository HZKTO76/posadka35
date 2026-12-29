"""Check the assembled Kch4-276 cab, in mm, against the previous export.
Usage from unreal/ after KharovskLocomotive.cpp:
python3 -B Tests/Kch4Cab.py Saved/TrainCheck/Independent/Mechanism Saved/Cab/Mechanism
"""
import argparse
from collections import Counter
from pathlib import Path

import numpy as np

from KharovskStation import check
from StationRegression import classify
from StationSash import read

S,C=np.sin(3.131),-np.cos(3.131)
FRAME=np.array([[-C,-S,0],[S,-C,0],[0,0,1]])


def triangles(part):
    _,v,f=part
    vertices=np.frombuffer(v,'<f4').reshape(-1,9)
    idx=np.frombuffer(f,'<u4').reshape(-1,3)
    xyz=(vertices[:,:3]-[7630.,7240.,180.13241])@FRAME.T*10.
    return xyz[idx],vertices[idx].reshape(-1,27).view('V108').ravel().tolist()


def audit(before,after):
    check((before/'detail_18.p35').read_bytes()==(after/'detail_18.p35').read_bytes(),'detail changed')
    parts={}
    for a,b in zip(read(before/'city_18.p35'),read(after/'city_18.p35'),strict=True):
        mi=b[0]
        check(a[0]==mi and mi not in parts,'section order')
        parts[mi]=b
        if mi!=66:
            check(a==b,('unrelated section',mi))
            continue
        old,keys=triangles(a)
        new,fresh=triangles(b)
        shell=((abs(old[:,:,0])<1050.1)&(old[:,:,1]>-3100.1)&(old[:,:,1]<-899.9)&
               (old[:,:,2]>799.9)&(old[:,:,2]<3020.1)).all(1)
        # No new triangle may replace or duplicate a retained one.
        retained=Counter(k for k,drop in zip(keys,shell) if not drop)
        total=Counter(fresh)
        check(shell.sum()==22 and len(fresh)-len(keys)==7484,'unexpected cab budget')
        check(all(total[k]==n for k,n in retained.items()),'modified earlier geometry')
        skin=new[[k not in retained for k in fresh]]
        check(len(skin)==7506 and len(total-retained)==len(skin),'duplicate cab faces')
        print('MI66 retained',retained.total(),'removed',shell.sum(),'added',len(skin))
    glass,_=triangles(parts[84])
    check(len(glass)==4,'review window slots')
    # The stepped reveal should meet both triangles along all four edges.
    for sign in (-1,1):
        pane=glass[(glass[:,:,0]*sign>0).all(1)]
        corners=np.unique(pane.reshape(-1,3),axis=0)
        check(len(corners)==4,'pane vertex count')
        check(np.max(abs(abs(corners-[920*sign,-2000,2150])-[0,400,350]))<.02,'pane size')
        distance=np.linalg.norm(corners[:,None,:]-skin.reshape(1,-1,3),axis=-1).min(axis=1)
        check(distance.max()==0.,'detached window')
        a,b=np.where(((skin.min(1)[:,None]<=pane.max(1)+.02)&
                      (skin.max(1)[:,None]>=pane.min(1)-.02)).all(2))
        hit,cut,cover=classify(skin[a]*.001,pane[b]*.001)
        check(set(b[hit])=={0,1} and not (cut|cover).any(),'reveal interference')
        rim=skin.reshape(-1,3)
        mask=(abs(rim[:,0]-948*sign)<.01)&(abs(rim[:,1]+2000)<452)&(abs(rim[:,2]-2150)<402)
        check(len(np.unique(rim[mask],axis=0))==8,'missing mitres')
        print('side',sign,'frame gap mm',distance.max(),'contacts',hit.sum(),'through 0, overlap 0')
    crown=skin.reshape(-1,3)
    crown=crown[(abs(crown[:,1]+3100)<.01)&(crown[:,2]>2800)]
    x=np.arange(-1050,1051,50)
    profile=3050-x**2/5400
    error=np.max([abs(np.sort(np.unique(crown[abs(crown[:,0]-u)<.01,2]))-[h,h+32])
                  for u,h in zip(x,profile)])
    check(len(crown)>0 and error<.01,'eave profile')
    check(abs(skin[:,:,2].max()-3103.)<.01,'standing seams')
    print('roof sections',len(x)-1,'maximum profile error mm',error)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('before',type=Path)
    cli.add_argument('after',type=Path)
    p=cli.parse_args()
    audit(p.before,p.after)
