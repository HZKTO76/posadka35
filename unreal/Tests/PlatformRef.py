"""Finite OSM platform ways and actual P35M track axes near Kharovskaya.
From unreal/ after KharovskStation.cpp, python3 -B Tests/PlatformRef.py
© OpenStreetMap contributors, ODbL 1.0. Horizontal project metres, not survey data.
"""
import argparse
import csv
from pathlib import Path
import xml.etree.ElementTree as ET

import numpy as np

from KharovskScale import DATA, OSM, ROOT, calibration
from NorthPlants import check, parts, write

PLACES=ROOT/'Docs/Handoff/Kharovsk/Places'
WAYS=('1131208679','1131208680')
COUNTS={10:[42,42,10,10,10],39:[44]*5,40:[44,44,41,41,41]}


def lines(reg):
    """Keep the OSM node order. The two ways have opposite directions."""
    tree=ET.parse(OSM).getroot()
    nodes={n.get('id'):n for n in tree.iter('node')}
    with (PLACES/'PlaceNodes.csv').open(encoding='utf8') as stream:
        records=list(csv.DictReader(stream))
    result={}
    for way,n in zip(WAYS,[2,4]):
        w=tree.find(f"way[@id='{way}']")
        tags={t.get('k'):t.get('v') for t in w.findall('tag')}
        check(w.get('version')=='1' and w.get('timestamp')=='2023-01-12T17:23:58Z' and
              tags.get('railway')=='platform' and 'width' not in tags, 'review '+way)
        refs=[p.get('ref') for p in w.findall('nd')]
        rows=[r for r in records if r['source']=='w'+way and r['role']=='primary']
        check(refs==[r['node'] for r in rows] and len(refs)==n, 'platform nodes')
        points=[]
        for num,r in zip(refs,rows):
            node=nodes[num]
            east,x=reg.original(float(node.get('lat')),float(node.get('lon')))
            check(abs(x-float(r['x_south_m']))<1.e-6 and abs(east+float(r['y_west_m']))<1.e-6,
                  'registration drift')
            points.append([x,-east])
        result[way]=np.array(points)
    return result


def deck(v,f):
    # The 50 top strips of MI70 have their own vertices. Coincident corners
    # must yield two ordered chains of 51 points in the local S,T frame.
    tri=v[f]
    normal=np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
    mask=((tri[:,:,:2]>[-26.689,4.799]) & (tri[:,:,:2]<[123.313,9.601])).all((1,2))&(normal[:,2]>1.e-4)
    check(mask.sum()==100 and abs(normal[mask,2].sum()*.5-720)<.01,'platform footprint')
    pts=np.unique(tri[mask].reshape(-1,3),axis=0)
    a,b=pts[pts[:,1]<7.2],pts[pts[:,1]>7.2]
    check(len(a)==len(b)==51 and np.max(abs(b-a-[0,4.8,0]))<.0001 and
          np.max(abs(np.diff(a[:,0])-3))<.0001, 'platform profile')
    return a[:,:2],b[:,:2]


def rails(v,f,tile):
    # Every 12 consecutive faces contain two adjacent rail heads.
    tri=v[f]
    ids=np.flatnonzero((np.ptp(tri[:,:,0],axis=1)>2.35)&(np.ptp(tri[:,:,1],axis=1)<.3))
    counts=COUNTS[tile]
    check(len(ids)==12*sum(counts) and np.all(np.diff(ids)==1), 'MI71 strips')
    heads=tri[ids.reshape(-1,12)[:,[0,1,6,7]]]
    # Pairs of triangles (a,b,c),(a,c,d) at the top of each rail.
    check(np.array_equal(heads[:,::2,0],heads[:,1::2,0]) and
          np.array_equal(heads[:,::2,2],heads[:,1::2,1]),'MI71 winding')
    ends=np.stack((heads[:,::2,:2],heads[:,1::2,2:0:-1]),axis=1)
    widths=np.linalg.norm(ends[:,:,:,1]-ends[:,:,:,0],axis=3)
    check(np.max(abs(widths-.07))<.0001, 'rail widths')
    centre=ends.mean((2,3))
    gauge=np.linalg.norm(ends[:,:,1,0]-ends[:,:,0,1],axis=2)
    check(gauge.min()>1.4499 and gauge.max()<1.5201, 'inside width')
    if tile==39:
        use=(centre[:,:,0]>-27)&(centre[:,:,0]<124)
        check(np.max(abs(gauge[use]-1.52))<.0001, 'expected adjusted gauge at station')
    # Keep each head edge for plan clearance. Adjacent end coordinates agree
    # inside each tile. Never extrapolate beyond a siding's actual endpoints.
    chains=np.concatenate((centre[:,:,None,:],ends.reshape(len(ids)//12,2,4,3)),axis=2)
    for row in np.split(chains,np.cumsum(counts)[:-1]):
        check(np.max(abs(row[1:,0]-row[:-1,1]))<.0001, 'internal rail gap')
        yield np.concatenate((row[:,0],row[-1:,1]))[:,:,:2]


def extract(folder,world,origin,frame):
    tracks=[[] for _ in range(5)]
    for j in COUNTS:
        tile=world['tiles'][j]
        path=(folder if j==39 else DATA/'meshes')/(tile['mesh']+'.p35')
        check(path.stem==f'city_{j}','tile order')
        for mi,v,f in parts(path):
            if mi not in (70,71):continue
            v[:,:2]=(v[:,:2]+np.asarray(tile['center'][:2])*.01-origin)@frame
            if mi==70 and j==39:sides=deck(v,f)
            if mi==71:
                for row,piece in zip(tracks,rails(v,f,j)):
                    if row:
                        check(np.max(abs(row[-1][-1]-piece[0]))<.0001, 'rail seam')
                        piece=piece[1:]
                    row.append(piece)
    joined=[np.concatenate(row,axis=0) for row in tracks]
    check(all(len(row)==3 for row in tracks) and all(np.all(np.diff(p[:,:,0],axis=0)>0) for p in joined),
          'coverage or orientation')
    check(np.allclose([np.interp(0,t[:,0,0],t[:,0,1]) for t in joined],[-2.4,2.4,-9,-14,-19],atol=.0001),
          'review P35 track indexing')
    return sides,joined


def projected(points,curve):
    """Distance to the nearest point of a finite polyline in the XY plane."""
    a,d=curve[:-1],np.diff(curve,axis=0)
    t=np.sum((points[:,None]-a)*d,axis=2)/np.sum(d*d,axis=1)
    return np.linalg.norm(points[:,None]-a-d*t.clip(0,1)[:,:,None],axis=2).min(axis=1)


def offsets(a,b):
    """Exact bounds of transverse offset at equal S for piecewise linear paths."""
    a=a[np.argsort(a[:,0])]
    check(np.min(np.diff(a[:,0]))>0 and np.min(np.diff(b[:,0]))>0,'nonmonotonic')
    lo=max(a[0,0],b[0,0])
    hi=min(a[-1,0],b[-1,0])
    check(lo<hi,'no common interval')
    s=np.unique(np.clip(np.r_[a[:,0],b[:,0]],lo,hi))
    delta=np.interp(s,*a.T)-np.interp(s,*b.T)
    check(delta.min()*delta.max()>0,'map line intersects candidate')
    # No crossing. Segment minima occur at projections of one endpoint
    # on the other segment, including the parallel case.
    gap=min(projected(a,b).min(),projected(b,a).min())
    return gap,lo,hi,delta.min(),delta.max()


def angle(d):
    return np.degrees(np.arctan2(d[...,1],d[...,0]))


def main(opt):
    reg,_,_,_,_,city,world=calibration()
    rail=np.array(city['rail'])[:,::-1]*[1,-1]
    origin=rail[33]
    u=rail[34]-origin
    u/=np.linalg.norm(u)
    frame=np.array([[u[0],-u[1]],[u[1],u[0]]])
    (front,rear),tracks=extract(opt.meshes,world,origin,frame)
    axes=[t[:,0] for t in tracks]
    check(np.allclose(origin,[364,315.3]),'station origin')
    outline=np.vstack((front,rear[::-1],front[0]))
    print('Local S and T in UE',origin,frame,'angle',angle(u))
    results=[]
    sections=[]
    local={}
    for way,xy in lines(reg).items():
        p=local[way]=(xy-origin)@frame
        seg=np.linalg.norm(np.diff(p,axis=0),axis=1)
        length=seg.sum()
        # Vertices in the reference and both deck ends, plus intervals ≤1 m.
        t=np.r_[0,np.cumsum(seg)]
        order=np.argsort(p[:,0])
        ends=np.interp([front[0,0],front[-1,0]],p[order,0],t[order])
        along=np.unique(np.r_[np.arange(0,length),t,ends])
        samples=np.column_stack([np.interp(along,t,j) for j in p.T])
        segment=np.searchsorted(t,along,side='right').clip(1,len(t)-1)-1
        directions=angle(np.diff(xy,axis=0))[segment]
        feet=projected(samples,outline)
        nearby=np.array([projected(samples,axis) for axis in axes]).T
        print(way,'length',length,'yaw range',min(directions),max(directions))
        print('ends and closest deck',feet[0],feet[-1],feet.min())
        twists=[]
        for axis in axes:
            # Smallest unsigned angle to the track direction. Use the increasing-S
            # segment at a joint and leave gaps beyond the actual track ends.
            index=np.searchsorted(axis[:,0],samples[:,0],side='right').clip(1,len(axis)-1)-1
            yaw=angle(np.diff(axis,axis=0)[index]@frame.T)
            twists.append(np.abs((directions-yaw+90)%180-90))
        for i,(s,y) in enumerate(samples):
            signed=[y-np.interp(s,*a.T) if a[0,0]<=s<=a[-1,0] else '' for a in axes]
            angles=[theta[i] if dt!='' else '' for theta,dt in zip(twists,signed)]
            kind='node' if along[i] in t else ('deck' if along[i] in ends else 'sample')
            sections.append([way,kind,along[i],int(segment[i]),directions[i],*(samples[i]@frame.T+origin),
                             s,y,feet[i],*nearby[i],*signed,*angles])
        for i,a in enumerate([*axes,front,rear]):
            gap,lo,hi,dmin,dmax=offsets(p,a)
            head=''
            if i<5:
                edges=[offsets(p,path) for path in tracks[i][:,1:].transpose(1,0,2)]
                check(all(item[3]*dmin>0 for item in edges),'platform inside rail envelope')
                head=min(item[0] for item in edges)
            label=f'axis{i}' if i<5 else ['deck_front','deck_rear'][i-5]
            d0,d1=projected(p[[0,-1]],a)
            results.append([way,label,length,d0,d1,gap,lo,hi,dmin,dmax,head])
            print(label, *(round(v,4) if v!='' else '-' for v in [d0,d1,gap,lo,hi,dmin,dmax,head]))
    opt.out.mkdir(exist_ok=True,parents=True)
    def save(name,fields,rows):
        write(opt.out/(name+'.csv'),fields,([round(x,6) if isinstance(x,float) else x for x in r] for r in rows))
    save('PlatformGaps','way candidate length_m first_m last_m nearest_m from_s_m to_s_m '
         'smallest_delta_t_m largest_delta_t_m nearest_head_edge_m',results)
    save('PlatformSections','way point chain_m segment yaw_deg x_south_m y_west_m s_m t_m deck_m '
         'axis0_m axis1_m axis2_m axis3_m axis4_m dt0_m dt1_m dt2_m dt3_m dt4_m '
         'angle0_deg angle1_deg angle2_deg angle3_deg angle4_deg',sections)
    return local,front,rear,tracks


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--meshes',type=Path,default=Path('Saved/DoorKit/Combined/After'))
    cli.add_argument('--out',type=Path,default=Path('Saved/PlatformRef'))
    main(cli.parse_args())
