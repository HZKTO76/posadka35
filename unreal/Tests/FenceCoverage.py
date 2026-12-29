"""Inventory the provenance gap at the two rendered yards. Run from unreal/ after
the fence exports and shrub search. No independent survey or matching photos.
Map © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
from pathlib import Path
import xml.etree.ElementTree as XML

import numpy as np

from FenceProfile import section
from KharovskPoints import cell
from KharovskScale import calibration, OSM
from NorthPlants import check, write


def ways(reg):
    root = XML.parse(OSM).getroot()
    refs = {node.get('id'):node for node in root.findall('node')}
    for way in root.findall('way'):
        tags = {t.get('k'):t.get('v') for t in way.findall('tag')}
        if tags.get('barrier')!='fence':
            continue
        line = []
        for n in way.findall('nd'):
            node = refs[n.get('ref')]
            east,south = reg.original(float(node.get('lat')),float(node.get('lon')))
            line.append((south,-east))
        yield way.get('id'),way.get('timestamp'),np.array(line)


def distance(p,line):
    a,d = line[:-1],np.diff(line,axis=0)
    den = np.sum(d*d,axis=1)
    check(len(d) and den.min()>0,'broken OSM polyline')
    t = np.clip(((p-a)*d).sum(1)/den,0.,1.)
    return np.linalg.norm(p-a-t[:,None]*d,axis=1).min()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,default=Path('Saved/FenceShrub'))
    parser.add_argument('--fences',type=Path,default=Path('Saved/Fences'))
    parser.add_argument('--trees',type=Path,default=Path('Saved/FenceFinal4/BranchMoves.csv'))
    opt = parser.parse_args()
    reg,*_,world = calibration()
    lines = list(ways(reg))
    check(len(lines)==7,'review the updated OSM source')
    rows = []
    def record(j,name,idx,p,shift):
        dist,way,stamp = min((distance(p,line),key,stamp) for key,stamp,line in lines)
        rows.append([j,name,idx,cell(*p),*p,shift,way,stamp,dist,'unverified'])
    for j,count in ((15,57),(34,26)):
        v,_,_ = section(opt.fences/'Before'/f'detail_{j}.p35')
        origin = np.array(world['tiles'][j]['center'][:2])*.01
        quads = v[:,:2].reshape(-1,4,2)*.01+origin
        check(len(quads)==count,'panel count')
        for i,quad in enumerate(quads):
            record(j,'MI79',i,quad[:2].mean(0),0.)
    for path,number in ((opt.trees,4),(opt.out/'ShrubMoves.csv',6)):
        with path.open(encoding='utf8') as stream:
            moves = list(csv.DictReader(stream))
        check(len(moves)==number,'check placements')
        for r in moves:
            j,k = int(r['tile']),int(r['instance'])
            group, = [g for g in world['tiles'][j]['foliage'] if g['mesh']==r['name']]
            old = np.array(group['instances'][k][:2])*.01
            p = np.array([float(r['new_'+s+'_cm']) for s in 'xy'])*.01
            shift = np.linalg.norm(p-old)
            check(abs(shift-float(r['shift_m']))<1.e-5,'mismatched original point')
            record(j,r['name'],k,p,shift)
    write(opt.out/'FenceSites.csv','tile model instance cell ue_x_m ue_y_m move_m nearest_fence_way '
          'way_edit_utc point_to_line_m field_status',rows)
    summary = []
    for j,c in sorted(set((r[0],r[3]) for r in rows)):
        subset = [r for r in rows if r[0]==j and r[3]==c]
        panels = [r for r in subset if r[1]=='MI79']
        mindist = min((r[-2] for r in panels),default=None)
        summary.append([j,c,len(panels),len(subset)-len(panels),mindist,
                        'Проверить трассу, материал и растительность по снимкам с земли'])
        print(*summary[-1][:-1])
    write(opt.out/'FenceCells.csv','tile cell panels plants nearest_panel_center_to_osm_fence_m gap',summary)


if __name__=='__main__':
    main()
