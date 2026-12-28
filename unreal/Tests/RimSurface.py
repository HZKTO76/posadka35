"""Check P35M rim bends and tyre seats with the CPU copy of the UE vertex shader.

python Tests/RimSurface.py Saved/Fair/wheels Saved/Arch/rehearse/flex Content/PosadkaData/meshes [frame.csv]
Wheel sections from the factory export, refined tyres, catalogue sources and optional FR stand telemetry.
"""
import csv
from math import pi
from pathlib import Path
import struct
import sys

import numpy as np

from TyreSurface import dot, offset, rim_offset, smooth


def sections(path):
    raw=path.read_bytes()
    magic,version,count=struct.unpack_from("<4sII",raw)
    assert (magic,version)==(b"P35M",1)
    pos=12
    for _ in range(count):
        mat,nv,ni=struct.unpack_from("<III",raw,pos)
        pos+=12
        v=np.frombuffer(raw,np.float32,nv*9,offset=pos).reshape(-1,9)[:,:8].astype(float)
        pos+=nv*36
        ids=np.frombuffer(raw,np.uint32,ni,offset=pos).reshape(-1,3)
        pos+=ni*4
        yield mat,v,ids
    assert pos==len(raw)


def normals(p,ids):
    a,b,c=p[ids].transpose(1,0,2)
    return np.cross(b-a,c-a)


def rim(path,stock):
    # Replicate the metal selection in TyreFlex::StockWheelSections.
    # On separate rims only the RimFace and RimLip families get the WPO.
    side=1 if path.stem.endswith("r") else -1
    pieces=[]
    for mat,v,ids in sections(path):
        if stock:
            assert mat==1
            tyre=(v[:,6]<-12.5)&(abs(v[:,7]+12.)<.01)
            assert not np.any(tyre[ids].any(axis=1)^tyre[ids].all(axis=1))
            ids=ids[~tyre[ids[:,0]]]
        elif mat==1:
            continue
        else:
            assert mat in (14,15,45,46),(path,mat)
        pieces.append(v[ids,:3])
    p,back=np.unique(np.concatenate(pieces).reshape(-1,3),axis=0,return_inverse=True)
    ids=back.reshape(-1,3)
    r=np.hypot(p[:,0],p[:,2])
    flange=round(r.max(),2)
    assert flange in (19.1,20.37,21.5,22.1,23.9),(path,flange)
    lip=(r>flange-.001)&(p[:,1]*side>=7.2)
    fixed=(r<=flange-4.5)|(side*p[:,1]<=5.4)
    n=normals(p,ids)
    angles=np.arctan2(p[:,2],p[:,0])
    assert not rim_offset(p,side,flange).any()
    peak=0.
    for i,a in enumerate(np.linspace(-pi,pi,24,endpoint=False)):
        arc=.42 if i%2 else .8
        d=rim_offset(p,side,flange,1.8,a,arc)
        gap=abs((angles-a+pi)%(2.*pi)-pi)
        assert not d[fixed|(gap>arc+1.e-6)].any(),path
        radial=np.linalg.norm(d,axis=1)
        assert np.allclose(radial[lip],1.8*smooth(0.,1.,1.-gap[lip]/arc),atol=1.e-6),path
        assert radial.max()<=1.800001 and ((n*normals(p+d,ids)).sum(axis=1)>=-1.e-11).all(),(path,a)
        peak=max(peak,radial.max())
    assert peak>1.78,(path,peak)
    return 24,len(ids),peak*34.32/28.08


def rubber(path,stamped,stand):
    _,v,ids=next(sections(path))
    side=1 if path.stem.endswith("r") else -1
    p,back=np.unique(v[:,:3],axis=0,return_inverse=True)
    ids=back.reshape(-1)[ids]
    xz=p[:,[0,2]]
    r=np.linalg.norm(xz,axis=1)
    flange=round(r.min()+.2,2)
    heel=(r<flange-.199)&(p[:,1]*side>7.2)
    assert heel.any(),path
    cases=[]
    for a in np.linspace(-pi,pi,6,endpoint=False):
        for shift,arc in ((0.,.42),(side,.8)):
            args=(28.08-flange-.35,1.,a+.35,side,flange,(0.,-1.),stamped,shift,a,.45)
            cases.append((args,(1.8,a,arc)))
    if path.stem=="stock_samara_tyre_r":
        for row in stand:
            t=row["spin"]
            assert flange==row["flange_cm"]
            args=(row["drop_cm"],row["tear"],row["tear_angle_rad"],side,flange,
                  (np.sin(t),-np.cos(t)),stamped,row["bead_shift"],row["bead_angle_rad"],row["bead_half_arc_rad"])
            cases.append((args,(row["rim_cm"],row["rim_angle"],row["rim_arc"])))
    peak=0.
    for args,(dent,a,arc) in cases:
        base=offset(p,*args)
        now=offset(p,*args,rim_dent=dent,rim_angle=a,rim_arc=arc)
        n=normals(p+base,ids)
        assert ((n*normals(p+now,ids)).sum(axis=1)>=-1.e-11).all(),(path,a)
        diff=now-base
        assert not diff[(r>flange+.26)|(p[:,1]*side<0.)].any(),path
        support=p[heel].copy()
        initial=offset(support,*args[:7])
        support[:,1]+=base[heel,1]-initial[:,1]
        assert np.allclose(diff[heel],rim_offset(support,side,flange,dent,a,arc)),path
        assert abs(dot((p+now)[:,[0,2]],args[5]).max()-dot((p+base)[:,[0,2]],args[5]).max())<1.e-6,path
        peak=max(peak,np.linalg.norm(now*(34.32/28.08,1.,34.32/28.08),axis=1).max())
    assert peak<=12.,path
    return len(cases),len(ids),peak


def stand_rim(path,rows):
    # A positive Unreal spin sends the local +X axis towards -Z.
    data={m:v[:,:3] for m,v,_ in sections(path)}
    hardware,front,lip=data[1],data[14],data[15]
    valve=hardware[np.linalg.norm(hardware[:,[0,2]],axis=1)>17.1]
    assert len(valve)>0
    for row in rows:
        f,d,a,b=(row[k] for k in ("flange_cm","rim_cm","rim_angle","rim_arc"))
        assert not rim_offset(front,1,f,d,a,b).any()
        assert not rim_offset(valve,1,f,d,a,b).any()
        moved=np.linalg.norm(rim_offset(lip,1,f,d,a,b),axis=1)
        if d==0.:
            assert not moved.any()
            continue
        centre=lip[moved.argmax()]
        assert d-.04<moved.max()<=d
        for spin in np.linspace(row["spin"],row["spin"]+2.*pi,49):
            start=np.arctan2(centre[2],centre[0])
            err=abs((start-spin-(a-spin)+pi)%(2.*pi)-pi)
            assert err<=pi/48.,err
            down=(np.sin(spin),-np.cos(spin))
            assert abs(dot(centre[[0,2]],down)+f*np.sin(start-spin))<1.e-5
        print(f"FR lip = {10.*moved.max():.5f} mm, nominal = {10.*d:.5f} mm, phase error = {err:.6f} rad",file=sys.stderr)


if __name__=="__main__":
    wheels,flex,catalogue=map(Path,sys.argv[1:4])
    stand=[]
    if len(sys.argv)>4:
        with Path(sys.argv[4]).open() as source:
            stand=[{k:float(v) for k,v in row.items() if k!="stage"} for row in csv.DictReader(source)]
        assert stand and max(row["rim_cm"] for row in stand)>0.
        stand_rim(wheels/"stock_samara_rim2_r.p35",stand)
    print("group,meshes,states,triangles_checked,conservative_wpo_cm")
    for label,folder,mask in (("whole",wheels,"*_wheel_??.p35"),("stock",wheels,"stock_*_rim*_[lr].p35"),
                              ("catalogue",catalogue,"mod_rims_*.p35"),("stamped",flex,"stock_*_tyre_[lr].p35"),
                              ("rubber",catalogue,"mod_tyre_*.p35")):
        files=[p for p in sorted(folder.glob(mask)) if not p.name.startswith("saray_")]
        assert files,(folder,mask)
        tyres=label in ("stamped","rubber")
        stats=[rubber(p,label=="stamped",stand) if tyres else rim(p,label=="whole") for p in files]
        print(label,len(stats),sum(n for n,_,_ in stats),sum(n*tri for n,tri,_ in stats),
              round(max(d for _,_,d in stats),6),sep=",",flush=True)
