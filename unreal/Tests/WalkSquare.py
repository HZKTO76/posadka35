"""From unreal/ after ForestCells and WalkRoots:
python3 -B Tests/WalkSquare.py --out Saved/Walk
XY distances in UE metres. Negative polygon gaps are inside.
This uses the project's OSM registration, without new field survey.
© OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
from pathlib import Path
from xml.etree import ElementTree as ET

import numpy as np

from ForestCells import coordinates
from KharovskPoints import cell
from KharovskScale import calibration,OSM
from NorthPlants import DATA,parts,write,check
from PitchSurvey import signed
from RootSurvey import capsule

SQUARE=[1454421051,1454421052,1454421063,1454421064]
REV='2025-11-28T12:59:45Z'


def line_distance(points,line):
    edge=np.diff(line,axis=0)
    v=points[:,None]-line[:-1]
    t=np.clip((v*edge).sum(2)/np.maximum(1.e-12,(edge*edge).sum(1)),0.,1.)
    return np.linalg.norm(v-t[:,:,None]*edge,axis=2).min(1)


def reference(reg,points,xy):
    positions={k:(s,-e) for k,ll in points.items() for e,s in [reg.original(*ll)]}
    lanes,areas=[],{}
    for way in ET.parse(OSM).getroot().iter('way'):
        uid=int(way.get('id'))
        tags={t.get('k'):t.get('v') for t in way.iter('tag')}
        if uid not in SQUARE and 'highway' not in tags:continue
        date=way.get('timestamp')
        nodes=[int(n.get('ref')) for n in way.iter('nd')]
        if any(k not in positions for k in nodes):continue
        line=np.array([positions[k] for k in nodes])
        if uid in SQUARE:
            check(date==REV and nodes[0]==nodes[-1],'review square registration')
            areas[uid]=signed(xy,line[:-1])
        elif len(nodes)>1 and nodes[0]!=nodes[-1]:
            lanes.append((uid,date,tags['highway'],line_distance(xy,line)))
    check(set(areas)==set(SQUARE),'missing OSM areas')
    nearest=[]
    for i in range(len(xy)):
        uid,date,kind,gap=min(lanes,key=lambda v:v[3][i])
        nearest.append((gap[i],uid,date,kind))
    return nearest,areas


def audit(folder):
    reg,points,*_,world=calibration()
    sites=coordinates(folder/'Sites.csv')
    with Path('Docs/Handoff/Kharovsk/Pitch/Before.csv').open(encoding='utf-8') as stream:
        rows=[r for r in csv.DictReader(stream) if r['file'] in ('city_4','city_15') and r['mi']=='70']
    def key(r):return int(r['tile']),r['name'],int(r['instance'])
    moved=[]
    with (folder/'WalkMoves.csv').open(encoding='utf-8') as stream:
        for r in csv.DictReader(stream):moved.append(key(r))
    check(len(rows)==13 and moved==[key(r) for r in rows if r['tile']=='4']+
          [(4,'nature_9',50),(4,'nature_10',54)],'review sites')
    meshes={}
    positions=[]
    for r in rows:
        j,name,i=key(r)
        t=world['tiles'][j]
        prop=next(g for g in t['foliage'] if g['mesh']==name)
        p=np.array(prop['instances'][i][:3])*.01
        cur=sites[t['deco'],name,i]
        check(np.array_equal(p,cur)==(j==15),'unexpected site movement')
        positions.append([*p,prop['instances'][i][-1]])
        if j not in meshes:
            _,v,f=next(row for row in parts(DATA/'meshes'/(r['file']+'.p35')) if row[0]==70)
            meshes[j]=v[f]+np.array(t['center'])*.01
    lanes,areas=reference(reg,points,np.array(positions)[:,:2])
    result=[]
    for k,r in enumerate(rows):
        j,name,i=key(r)
        x,y,z,scale=positions[k]
        p=np.array([x,y,z])
        ids=[int(n) for n in r['faces'].split()]
        tri=meshes[j][2*(ids[0]//2)]
        width=np.linalg.norm(tri[2,:2]-tri[1,:2])
        normal=(tri[2,:2]-tri[1,:2])/width
        offset=(p[:2]-tri[1,:2])@normal
        edge=min(offset,width-offset)
        gap=min(capsule(meshes[j][m],p,scale) for m in ids)
        zone=cell(x,y)
        check(zone==('C3' if j==4 else 'C2') and edge>0. and gap<0.,'unexpected contact')
        result.append([*key(r),zone,'moved' if j==4 else 'retained',x,y,.22*scale,width,edge,gap,
                       *lanes[k],REV,*[areas[m][k] for m in SQUARE]])
    write(folder/'WalkSquare.csv','tile name instance cell action old_x_m old_y_m capsule_m MI70_width_m '
          'center_to_edge_m capsule_gap_m highway_gap_m highway_way highway_date highway_type area_date '
          'square_1454421051_m pedestrian_1454421052_m skate_1454421063_m parking_1454421064_m',result)
    print('C2 retained. Inside square, pedestrian, skateboard, parking',*[int(sum(areas[m][4:]<0.)) for m in SQUARE])
    print('C3 moved. Nearest highway in m',[round(float(r[11]),3) for r in result[:4]])


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/Walk'))
    audit(cli.parse_args().out)
