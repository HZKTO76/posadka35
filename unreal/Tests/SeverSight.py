"""Sight lines and bracket placement on project P35M, centring the existing MI122 lettering.
Run from unreal after PlaceApproaches, Goal, Pitch and Sever. Coordinates in metres.
Map data © OpenStreetMap contributors, ODbL 1.0. No trees, streaming, or UE rendering.
"""
from pathlib import Path
import argparse
import csv
import json
import numpy as np
from NorthPlants import DATA,check,parts,write
from StationSash import read
from PlaceMounts import read_sign,hit


def model(path,mi):
    _,v,f=next(item for item in read(path) if item[0]==mi)
    xyz=np.frombuffer(v,'<f4').reshape(-1,9)[:,:8].astype(float)
    return xyz[:,:3]*.01,xyz[:,6:8],np.frombuffer(f,'<u4').reshape(-1,3)


def inspect(opt):
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    materials=json.loads((DATA/'materials.json').read_bytes())
    with opt.approaches.open(encoding='utf8') as f:
        eyes=[np.array([float(r[k+'_cm']) for k in 'XYZ'])*.01
              for r in csv.DictReader(f) if r['id']=='25' and r['road']=='69']
    expected=np.array([[-434.3966,-58.4138,-.2917],[-437.525,-39.725,.0841]])
    check(np.asarray(eyes).shape==(2,3) and np.max(abs(eyes-expected))<.001,'use the baseline two eyes')
    out=opt.out
    out.mkdir(exist_ok=True,parents=True)
    shift=np.array(world['tiles'][14]['center'])*.01
    sign='detail_14.p35'
    old,new=opt.before/sign,opt.after/sign
    centre,x,n,width,height=read_sign(new,122,shift)
    start=read_sign(old,122,shift)[0]
    check(np.max(abs(centre-start-[0.,0.,3.63203125]))<.00001,'horizontal shift or sign elevation')
    up=np.array([0.,0.,1.])
    lo=np.minimum(start,[*centre[:2],-3.1])-[5.,3.,.2]
    hi=np.max([*eyes,centre],axis=0)+[1.,1.,1.]
    meshes=[];labels=[]
    for j,tile in enumerate(world['tiles']):
        offset=np.array(tile['center'])*.01
        if max(abs(offset[:2]-centre[:2]))>370.:continue
        for k in ('mesh','deco'):
            name=tile[k]
            if not name or name=='detail_14':continue
            base=opt.before if name in ('city_66','detail_66') else DATA/'meshes'
            for mi,v,f in parts(base/(name+'.p35')):
                if materials[mi]['type']=='Glass':continue
                tri=v[f]+offset
                use=((tri.min(1)<=hi)&(tri.max(1)>=lo)).all(1)
                if use.any():
                    meshes.append(tri[use]);labels.append(np.full(use.sum(),mi))
    rows=[]
    for key,path,origin in [('Before',old,start),('After',new,centre)]:
        tris=list(meshes);tags=list(labels)
        for mi,v,f in parts(path):
            if mi==122:continue
            tri=v[f]+shift
            use=((tri.min(1)<=hi)&(tri.max(1)>=lo)).all(1)
            if use.any():
                tris.append(tri[use]);tags.append(np.full(use.sum(),mi))
        obstacles=np.concatenate(tris),np.concatenate(tags)
        for view,eye in zip('AB',eyes):
            values=[hit(eye,origin+u*width*x+h*height*up-eye,obstacles)
                    for u in np.linspace(-.47,.47,21) for h in np.linspace(-.45,.45,11)]
            mid,distance=values[len(values)//2]
            block=sum(mi!=0 for mi,_ in values)
            dz=origin-eye
            pitch=np.degrees(np.arctan2(dz[2],np.linalg.norm(dz[:2])))
            rows.append((key,view,*eye,round(float(pitch),4),mid or '',round(distance,4) if mid else '',len(values),block))
            print('view',rows[-1])
            check((key=='Before' and mid==78 and block) or (key=='After' and block==0),'review obstruction')
    write(out/'Sight.csv','stage view eye_x_m eye_y_m eye_z_m pitch_deg centre_MI distance_m probes blocked',rows)

    # The broad MI93 face is affine. Recover its plane and the texture V coordinate
    # from exported vertices. The sign should clear top sills and lower window frames.
    v,uv,f=model(DATA/'meshes'/'city_14.p35',93)
    ids=np.unique(f[[40,41]])
    wall=v[ids]+shift
    d=wall@np.stack([x,up],axis=1)
    check(len(ids)==4 and abs(np.ptp(d[:,0])-60)<.0001 and abs(np.ptp(d[:,1])-5.8)<.0001,'wall')
    normal=np.cross(wall[1]-wall[0],wall[2]-wall[0])
    normal/=np.linalg.norm(normal)
    if normal@n<0:normal*=-1.
    check(normal@n>.999999 and abs((centre-wall[0])@normal-.2)<.0001,'mount plane')
    metal,_,_=model(new,71)
    prev,_,_=model(old,71)
    extra=metal[len(prev):]+shift
    feet=extra[84:].reshape(6,240,3)[:,:16]
    pads=[]
    for index,anchors in enumerate(feet):
        gap=(anchors-wall[0])@normal
        points=np.unique(anchors[gap<.001],axis=0)
        check(len(points)==4 and np.max(abs((points-wall[0])@normal))<.0001,'foot contact')
        pads.append((index+1,*np.round(points.mean(0),5),len(points),round(np.max(abs((points-wall[0])@normal))*1000,4)))
    write(out/'Pads.csv','support x_m y_m z_m points max_abs_gap_mm',pads)
    rows=np.interp(extra[:,2],sorted(wall[:,2]),-np.sort(-uv[ids,1])*1024.)
    check(min(rows)>220 and max(rows)<304,'sign outside blank band between window rows')
    print('MI93 atlas rows',min(rows),max(rows),'feet max gap mm',max(r[-1] for r in pads))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--approaches',type=Path,default=Path('Saved/Places/Local/Approaches.csv'))
    parser.add_argument('--before',type=Path,default=Path('Saved/PitchFinal/After'))
    parser.add_argument('--after',type=Path,default=Path('Saved/Sever/After'))
    parser.add_argument('--out',type=Path,default=Path('Saved/Sever/Report'))
    inspect(parser.parse_args())
