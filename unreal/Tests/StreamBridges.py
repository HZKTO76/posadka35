"""Из unreal/ после StreamCross — python3 -B Tests/StreamBridges.py Saved/StreamCross
Даты относятся к объектам OSM. Только сравнение плана, отметки высоты неизвестны.
© участники OpenStreetMap, ODbL 1.0.
"""
import csv
from pathlib import Path
import sys
import numpy as np

from KharovskReference import OSM,XML
from KharovskScale import calibration
from NorthPlants import check,write
from RootWater import distances,segments
from StreamCross import axis_cross


def main(folder):
    reg,coords,_,_,_,_,_=calibration()
    ways={}
    for way in XML.parse(OSM).getroot().iter('way'):
        tags={s.get('k'):s.get('v') for s in way.iter('tag')}
        ident=int(way.get('id'))
        if ident!=480863746 and tags.get('bridge')!='yes':continue
        nodes=[int(nd.get('ref')) for nd in way.iter('nd')]
        metric=np.array([reg.metric(*coords[n]) for n in nodes])
        local=np.array([reg.original(*coords[n]) for n in nodes])[:,::-1]*[1.,-1.]
        ways[ident]=(way.get('timestamp'),nodes,tags,metric,local)
    axis=ways.pop(480863746)
    with (folder/'StreamAxes.csv').open(encoding='utf8') as fp:
        rows=list(csv.DictReader(fp))
    result=[]
    for row in rows:
        choices=[]
        pos=np.array([float(row['x']),float(row['y'])])
        for i,(date,nodes,t,m,l) in ways.items():
            if t.get('layer')!='1' or ('highway' not in t and 'railway' not in t):continue
            if ('railway' in t)!=(row['kind']=='rail'):continue
            a=axis_cross(axis[3],m)
            b=axis_cross(axis[4],l)
            for (k,p),(j,q) in zip(a,b):
                check(j==k,'matching map projection')
                choices.append((np.linalg.norm(pos-p),i,date,nodes,m,l,k,p,q))
        dist,ident,date,nodes,m,l,k,p,q=min(choices,key=lambda x:x[0])
        check(dist<15. and len(nodes)==2,'review pairing')
        nearest=distances(pos[None],segments(m))[0]
        result.append([row['kind'],row['i'],row['name'],ident,date,*nodes,*axis[1][k:k+2],
                       *np.round([*pos,*p,*q,np.linalg.norm(m[1]-m[0]),nearest,dist,np.linalg.norm(pos-q)],4)])
    check({r[3] for r in result}=={722838460,722838462,722838457},'unexpected bridges')
    write(folder/'StreamBridges.csv','kind road name bridge date from_id to_id stream_a stream_b game_x game_y '
          'wgs_x wgs_y local_x local_y way_length_m way_distance_m crossing_wgs_m crossing_local_m',result)


if __name__=='__main__':
    main(Path(sys.argv[1]))
