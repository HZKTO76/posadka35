"""Last 18 m of the eight open traffic.bin lanes before a stop 6 m short.
From unreal/, after check_north.py. Project data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np
from StationSash import read
from TrafficCornerPlot import DATA, lane_points


def positions(points):
    lane = np.array(points)
    distance = np.r_[0.,np.cumsum(np.linalg.norm(np.diff(lane,axis=0),axis=1))]
    def at(stations):
        return np.stack([np.interp(stations,distance,v) for v in lane.T],axis=1)
    s = distance[-1]-np.linspace(24.,6.,361)
    tangent = at(s+1.32)-at(s-1.32)
    tangent /= np.linalg.norm(tangent,axis=1)[:,None]
    basis = np.stack((tangent,tangent[:,::-1]*(-1,1)),axis=1)
    return at(s),basis


def paving(world,locations,folders):
    # Gather triangles across tile borders and the road and terrain layers.
    parts = [[] for _ in locations]
    bounds = [(points.min(0)-3,points.max(0)+3) for points,_ in locations]
    for tile in world['tiles']:
        if not tile['mesh']:
            continue
        name = tile['mesh']+'.p35'
        file = next(folder/name for folder in folders if (folder/name).is_file())
        for material,v,f in read(file):
            if material not in (63,75,78):
                continue
            p = (np.frombuffer(v,'<f4').reshape(-1,9)[:,:3]+tile['center'])*.01
            idx = np.frombuffer(f,'<u4').reshape(-1,3)
            if not len(idx):
                continue
            lo,hi = p[:,:2].min(0),p[:,:2].max(0)
            for i,(a,b) in enumerate(bounds):
                if (hi<a).any() or (lo>b).any():
                    continue
                tri = p[idx]
                xy = tri[:,:,:2]
                near = ((xy.max(1)>=a)&(xy.min(1)<=b)).all(1)
                parts[i].extend((material,t) for t in tri[near])
    return parts


def support(parts,xy):
    height = np.full(len(xy),-np.inf)
    terrain = height.copy()
    material = np.zeros(len(xy),int)
    for mi,(a,b,c) in parts:
        u,v = b-a,c-a
        det = u[0]*v[1]-u[1]*v[0]
        if det>=-1e-8:
            continue
        x,y = (xy-a[:2]).T
        d,e = (x*v[1]-y*v[0])/det,(y*u[0]-x*u[1])/det
        z = a[2]+d*u[2]+e*v[2]
        hit = (d>=-1e-5)&(e>=-1e-5)&(d+e<=1.00001)
        if mi==78:
            terrain[hit] = np.maximum(terrain[hit],z[hit])
        else:
            top = hit&(z>height)
            material[top] = mi
            height[top] = z[top]
    if not (material==63).all() or (height<terrain).any() or not np.isfinite(terrain).all():
        raise ValueError('review endpoint wheel support')
    return height.reshape(-1,4)


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out',type=Path)
    cli.add_argument('--north',type=Path,default=Path('Saved/North/After'))
    args=cli.parse_args()
    if not (args.north/'city_96.p35').is_file():
        raise ValueError('run check_north.py first')
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    locations=[positions(p) for p in lane_points(range(8)).values()]
    layers=paving(world,locations,[args.north,DATA/'meshes'])
    with args.out.open('w',newline='',encoding='utf-8') as stream:
        table=csv.writer(stream,lineterminator='\n')
        table.writerow(['lane','type','probes','end_x_m','end_y_m','max_wheel_step_mm'])
        for i,(points,basis) in enumerate(locations):
            for vehicle in world['vehicles'][1:6]:
                hubs=np.array([w['position'][:2] for w in vehicle['wheels']])*.01
                xy=points[:,None]+np.einsum('kj,pji->pki',hubs,basis)
                road=support(layers[i],xy.reshape(-1,2))
                step=abs(np.diff(road,axis=0)).max()*1000.
                if step>15. or road.shape!=(361,4):
                    raise ValueError('check wheel heights')
                table.writerow([i,vehicle['type'],road.size,*points[-1].round(5),round(step,4)])


if __name__=='__main__':
    main()
