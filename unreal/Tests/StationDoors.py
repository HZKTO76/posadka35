"""Run from unreal/ with matching bake exports from PR49 and the door revision.
Uses NumPy. Check triangles in both tiles, including unchanged neighbouring geometry.
© OpenStreetMap contributors, ODbL 1.0. Does not exercise cooked UE collision.
"""
import argparse
from pathlib import Path
import numpy as np

from StationRegression import check_pairs, nav
from StationSash import read, points, faces
from KharovskStation import check
from KharovskScale import calibration


def changed(before, after):
    old = list(read(before/'city_39.p35'))
    new = list(read(after/'city_39.p35'))
    check(len(old)==len(new) and (before/'detail_39.p35').read_bytes()==(after/'detail_39.p35').read_bytes(),
          'section count or detail changed')
    # MI66 includes 54 vertices emitted at the end by StreetNormals. Account
    # for this relocation by comparing actual attribute records per corner.
    ranges = {68: (312,324), 66: (1356,1390), 84: ()}
    delta = {68: (3840,5264), 66: (1032,516), 84: (32,16)}
    geometry, environment, jambs = [], [], []
    for (mi,x,y),(material,v,f) in zip(old,new):
        check(material==mi, 'material order')
        fs = np.array(faces(f))
        selected = np.zeros(len(fs),dtype=bool)
        if mi in ranges:
            dv,df = delta.pop(mi)
            check(len(v)-len(x)==36*dv and len(f)-len(y)==12*df, ('cost changed',mi))
            selected[len(fs)-df:] = True
            for start in ranges[mi]:
                selected[start:start+12] = True
            for j,prev in enumerate(faces(y)):
                eq = all(x[i*36:i*36+36]==v[k*36:k*36+36] for i,k in zip(prev,fs[j]))
                check(eq!=selected[j], ('wrong replacement',mi,j))
            print('MI',mi,'added vertices',dv,'triangles',df,'replaced triangles',selected.sum()-df)
        else:
            check(x==v and y==f, ('changed outside entrance',mi))
        triangles = np.array(points(v))[fs]*.001
        geometry.append(triangles[selected])
        environment.append(triangles[~selected])
        jambs.extend(mi==86 and (404<=j<412 or 420<=j<428) for j in np.flatnonzero(~selected))
    check(not delta, 'missing door material')
    for _,v,f in read(after/'detail_39.p35'):
        env = np.array(points(v))[np.array(faces(f))]*.001
        environment.append(env)
        jambs.extend([False]*len(env))
    return np.concatenate(geometry),np.concatenate(environment),np.array(jambs)


def verify(before, after):
    new, old, allowed = changed(before, after)
    check(len(new)==5844, 'door budget')
    for half in np.array_split(np.sort(new.mean(1)[:,0]),2):
        group = new[(new.mean(1)[:,0]>=half[0]) & (new.mean(1)[:,0]<=half[-1])]
        check(len(group)==2922, 'unequal doors')
        # AABB rejection before the pairwise separating axis test.
        lo,hi = group.min((0,1))-.001, group.max((0,1))+.001
        near = np.all((old.min(1)<=hi)&(old.max(1)>=lo),axis=1)
        check_pairs(group,group)
        check_pairs(group,old[near],allowed[near])
    print('door triangles',len(new),'other triangles',len(old))


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('before',type=Path)
    cli.add_argument('after',type=Path)
    cli.add_argument('--porches',type=Path)
    args = cli.parse_args()
    verify(args.before,args.after)
    if args.porches:
        tiles = {t['mesh']:t for t in calibration()[-1]['tiles'] if t.get('mesh')}
        nav(tiles,args.after,args.porches)
        print('2468 unchanged CityWalls contacts')
