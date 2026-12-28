"""Node 207, road 229. From unreal/, after NorthEnd.cpp:
python3 -B Tests/NorthEndSurface.py Saved/VergeCheck
P35M height fields and seven wheel layouts from world.json, no UE or suspension simulation.
Map data © OpenStreetMap contributors, ODbL 1.0. Heights UE metres unless noted.
"""
from collections import defaultdict
import argparse
import json
from pathlib import Path

import numpy as np

from NorthSurface import parts, check, gaps
from NorthLaneSupport import surface
from NorthPlants import DATA, write


def geometry(file,world,ground,after):
    slots = list(parts(file,world))
    (xyz,raw,faces), = [(p,v,f) for m,p,v,f in slots if m==63]
    cap = faces[1698:-8]
    check(len(cap)==(36 if after else 22),'review end fan')
    tri = xyz[cap]
    normals = np.cross(tri[:,2]-tri[:,0],tri[:,1]-tri[:,0])
    slope = np.linalg.norm(normals[:,:2],axis=1)/normals[:,2]
    check(normals[:,2].min()>.30 and slope.max()<.08,'sliver, flipped or steep')
    check(np.max(abs(raw[cap,6:8]+.31*tri[:,:,1::-1]-[0.,1.]))<3e-5,'road UV drift')
    check(np.max(abs(np.linalg.norm(raw[cap,3:6],axis=2)-1.))<1e-5,'bad normal')
    lengths = np.linalg.norm(tri-np.roll(tri,1,axis=1),axis=2)
    height = np.linalg.norm(normals,axis=1)/lengths.max(1)
    check(lengths.min()>.15 and height.min()>.15,'degenerate verge')
    print(file.parent.name,'minimum edge / altitude m',round(lengths.min(),6),round(height.min(),6))
    # One continuous patch over the former disk and strip. The first five
    # vertices are duplicates of the preceding road row in the source.
    start = [1833,1834,1837,1839,1841]
    check(np.array_equal(raw[start].view('u1'),raw[[1825,1826,1828,1830,1832]].view('u1')),
          'previous cross-section changed')
    seam = {tuple(e) for e in zip(start,start[1:])}
    edges = defaultdict(list)
    for a,b,c in cap:
        for i,j in ((a,b),(b,c),(c,a)):
            edges[min(i,j),max(i,j)].append((i,j))
    boundary = set()
    for e,pair in edges.items():
        if len(pair)==1:
            boundary.add(e)
        else:
            check(len(pair)==2 and pair[1]==pair[0][::-1],'unwelded patch')
    check(seam<=boundary,'lost road joint')
    if after:
        check(len(boundary)==18 and len(np.unique(cap))-len(edges)+len(cap)==1,'topology')
        for a,b in boundary-seam:
            check(min(a,b) not in (1834,1837,1839),'inner edge exposed')
        rim = sorted(boundary-seam)
    else:
        rim = sorted(e for e in boundary if min(e)>=1844)
        check(len(rim)==14,'old rim')
    # Exact intersections with both MI78 surfaces. Between intersections
    # the height difference of the edge and the terrain is linear.
    offsets = gaps(xyz,rim,ground)
    print(file.parent.name,'faces',len(cap),'rim',len(rim),'gap to ground mm',
          np.round([offsets.min(),offsets.max()],6),'max slope %',round(slope.max()*100.,5))
    if after:
        check(offsets.min()>-2.5 and offsets.max()<.01,'exposed or excessively buried rim')
    else:
        check(offsets.min()>54. and offsets.max()<56.,'source changed')
    support = [(63,t) for t in xyz[faces[1690:-8]]]
    return support,tri,offsets,slope


def main(folder):
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    prev,end = np.array(world['roads'][229][-2:])*.01
    axis = (end-prev)/np.linalg.norm(end-prev)
    right = np.array([-axis[1],axis[0]])
    ground = np.vstack([p[f] for tile in ('city_95','city_228')
                        for m,p,v,f in parts(DATA/'meshes'/(tile+'.p35'),world) if m==78])
    keep = (abs(ground[:,:,:2]-end).min(1)<30.).all(1)
    ground = ground[keep]
    terrain = [(78,t) for t in ground]
    before,after = [geometry(folder/stage/'city_95.p35',world,ground,stage=='After')
                    for stage in ('Before','After')]
    # Fixed grid of centres (20 mm pitch) spanning both footprints in XY.
    xy = end+np.column_stack([g.ravel() for g in np.meshgrid(np.arange(-6.51,6.52,.02),
                                                           np.arange(-6.51,6.52,.02))])
    def span(tri):
        return surface([(63,t) for t in tri],xy)[0]
    strip,fan = span(before[1][:8]),span(before[1][8:])
    current = span(after[1])
    old = np.maximum(strip,fan)
    mask = np.isfinite(old)
    changed = np.count_nonzero(mask!=np.isfinite(current))
    both = np.isfinite(strip)&np.isfinite(fan)
    near = np.abs(strip[both]-fan[both])<.001
    print('20 mm grid, footprint disagreements',changed,'old overlap m²',round(both.sum()*.0004,4),
          'within 1 mm',round(near.sum()*.0004,4))
    check(changed==0 and both.sum()>60000,'footprint')
    # Reject pairwise triangle overlap directly by the six edge normals.
    # Shared edges and vertices can touch with zero projected overlap.
    for i,t in enumerate(after[1][:,:,:2]):
        for u in after[1][:i,:,:2]:
            axes = np.vstack([np.roll(v,1,0)-v for v in (t,u)])[:,::-1]*[1.,-1.]
            a,b = t@axes.T,u@axes.T
            check(np.minimum(a.max(0)-b.min(0),b.max(0)-a.min(0)).min()<1.e-9,'overlap')
    areas = []
    for label,(paving,tri,offsets,slope) in zip(('Before','After'),(before,after)):
        a,b,c = tri.transpose(1,0,2)
        area = np.cross(c-a,b-a)[:,2].sum()*.5
        covered = np.isfinite(span(tri)).sum()*.0004
        areas.append([label,len(tri),area,covered,offsets.min(),offsets.max(),slope.max()*100.])
    write(folder/'EndGeometry.csv','stage faces projected_sum_m2 sampled_union_m2 rim_min_mm rim_max_mm max_grade_pct',areas)
    # Include a tread band of +/- 10 cm. Longitudinal cut through the
    # approach, roll-off and beyond the turn-around. Both travel directions.
    wheels = np.array([[v['position'][:2] for v in car['wheels']] for car in world['vehicles']])*.01
    check(wheels.shape==(7,4,2),'review wheel data')
    station = np.linspace(-6.,6.,601)
    results = []
    for label,(paving,_,_,_) in zip(('Before','After'),(before,after)):
        for offset in (-1.3,0.,1.3):
            # Same rays in the opposite direction have identical height jumps.
            s = station[:,None,None,None]+wheels[None,:,:,None,0]
            y = offset+wheels[None,:,:,None,1]+np.array([-.10,0.,.10])
            points = end+s[...,None]*axis+y[...,None]*right
            a,_,z = surface(paving+terrain,points.reshape(-1,2))
            top = np.maximum(a,z)
            check(np.isfinite(top).all(),'unsupported wheel')
            step = np.abs(np.diff(top.reshape(points.shape[:-1]),axis=0))*1000.
            results.append([label,offset,len(top),step[:,:,:,1].max(),step.max(),
                            np.count_nonzero(step>3.)])
            print(label,offset,'m',len(top),'rays, max tread step mm',round(step.max(),6))
            if label=='After':
                check(step.max()<1.7,'discontinuous contact')
    write(folder/'EndWheels.csv','stage offset_m rays max_hub_step_mm max_band_step_mm steps_above_3mm',results)
    # Section 1.50 m beyond node 207, along the road's local right axis.
    # Front-left tyre of world.json vehicle 5 follows the centre trajectory.
    for key,t,xy in (
            ('Cross',station,end+1.5*axis+station[:,None]*right),
            ('Wheel',station,end+station[:,None]*axis+wheels[5,0,1]*right)):
        a,_,z = surface(before[0]+terrain,xy)
        b,_,_ = surface(after[0],xy)
        check(np.isfinite(z).all(),'missing profile substrate')
        write(folder/('End'+key+'.csv'),'distance_m x_m y_m terrain_z before_z after_z',
              zip(t,*xy.T,z,np.maximum(a,z),np.maximum(b,z)))
    profiles = []
    for offset in (-4.,-2.8,-1.3,0.,1.3,2.8,4.):
        xy = end+station[:,None]*axis+offset*right
        a,_,z = surface(before[0]+terrain,xy)
        b,_,_ = surface(after[0],xy)
        check(np.isfinite(z).all(),'ground missing')
        profiles.extend(zip(station,[offset]*len(z),*xy.T,z,np.maximum(a,z),np.maximum(b,z)))
    write(folder/'EndProfiles.csv','station_m offset_m x_m y_m terrain_z before_z after_z',profiles)


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('folder',type=Path)
    main(cli.parse_args().folder)
