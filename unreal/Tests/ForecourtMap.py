"""City side of Kharovskaya. From unreal/ after the station preview:
python3 -B Tests/ForecourtMap.py Saved/Platform/Truss/After Saved/Forecourt/Map
© OpenStreetMap contributors, ODbL 1.0. Coordinates are project metres.
"""
import argparse
import hashlib
from pathlib import Path
import xml.etree.ElementTree as ET

import numpy as np

from KharovskPlaces import SOURCE_SHA
from KharovskScale import OSM, calibration, save
from NorthPlants import check, parts
from PitchSurvey import signed
from SouthPlaces import distance, table

PLATFORM, STOP = 12571217804, 12571217805
PARK, BUILDING = 1358356188, 730217439
ROADS = (151564858, 1358371057)


def closest(p, line):
    a, d = line[:-1], np.diff(line, axis=0)
    t = np.clip(((p-a)*d).sum(1)/(d*d).sum(1), 0., 1.)
    q = a+d*t[:, None]
    delta = np.linalg.norm(q-p, axis=1)
    i = delta.argmin()
    return delta[i], q[i], i


def reference(out):
    check(hashlib.sha256(OSM.read_bytes()).hexdigest() == SOURCE_SHA, 'review OSM snapshot')
    reg, coords, _, _, _, city, world = calibration()

    def xy(i):
        east, south = reg.original(*coords[i])
        return np.array([south, -east])

    root = ET.parse(OSM).getroot()
    nodes = {int(e.get('id')): e for e in root.iter('node')}
    ways = {int(e.get('id')): e for e in root.iter('way')}
    refs = {i: [int(n.get('ref')) for n in e.findall('nd')] for i, e in ways.items()}
    p = xy(PLATFORM)
    targets = [PLATFORM, STOP, PARK, BUILDING, *ROADS]
    tags = {}
    rows, near = [], []
    # The whole segment counts, even when both endpoints are outside the radius.
    for kind, source in [('node', nodes), ('way', ways)]:
        for i, e in source.items():
            tag = {t.get('k'): t.get('v') for t in e.findall('tag')}
            if not tag:
                continue
            ids = refs[i] if kind == 'way' else [i]
            if i in targets:
                tags[i] = tag
                for j, n in enumerate(ids):
                    node = nodes[n]
                    rows.append([kind, i, e.get('timestamp'), e.get('version'), j, n,
                                 node.get('timestamp'), node.get('version'), *coords[n], *xy(n).round(6),
                                 ' '.join(k+'='+v for k, v in sorted(tag.items())),
                                 f"https://www.openstreetmap.org/{kind}/{i}/history/{e.get('version')}"])
            if 'railway' not in tag and any(k in tag for k in ('highway', 'entrance', 'sidewalk', 'footway', 'kerb',
                                      'barrier', 'public_transport', 'amenity')):
                pts = np.array([xy(n) for n in ids])
                d = closest(p, pts)[0] if len(pts)>1 else np.linalg.norm(pts[0]-p)
                if d <= 55.:
                    near.append(i)
    check(set(near) == {PLATFORM, STOP, PARK, *ROADS}, ('review access features', near))
    check(tags[PLATFORM]['public_transport'] == 'platform' and
          tags[STOP]['public_transport'] == 'stop_position' and tags[STOP]['bus'] == 'yes' and
          tags[PARK] == {'amenity': 'parking'} and tags[BUILDING]['building'] == 'train_station',
          'tags')
    controls = [r for r in table('Places/PlaceNodes.csv') if r['id']=='4' and r['role']=='primary']
    check(len(controls)==1 and int(controls[0]['node'])==PLATFORM and
          np.linalg.norm(p-[float(controls[0][k]) for k in ('x_south_m','y_west_m')])<1e-6, 'place 4')
    save(out/'Sources.csv', 'type id utc version order node node_utc node_version lat lon x_m y_m tags history', rows)

    routes = []
    for rel in root.iter('relation'):
        members = [(j, m.get('type'), int(m.get('ref')), m.get('role')) for j, m in enumerate(rel.findall('member'))]
        match = [m for m in members if m[1]=='node' and m[2] in (PLATFORM, STOP)]
        if not match:
            continue
        number = int(rel.get('id'))
        tag = {t.get('k'): t.get('v') for t in rel.findall('tag')}
        role = {18674835:'entry_only', 18674923:'exit_only'}[number]
        via = [m[2] for m in members if m[1]=='way' and m[2] in ROADS]
        check(tag['route']=='bus' and via==[ROADS[0]] and
              [m[2:] for m in match]==[(STOP,'stop_'+role), (PLATFORM,'platform_'+role)], 'route membership')
        for order, _, ref, label in match:
            routes.append([number, tag['name'], rel.get('timestamp'), order, ref, label, via[0],
                           f"https://www.openstreetmap.org/relation/{number}/history/{rel.get('version')}"])
    check(len(routes)==4, 'bus service')
    save(out/'Routes.csv', 'id name utc order node role way history', routes)
    road = np.array(world['roads'][46])*.01
    r1, r2 = (refs[i] for i in ROADS)
    check(r1[-1]==r2[0]==STOP and city['E'][46][4]=='Архангельская ул.', 'street')
    rows = []
    for j, n in enumerate(r1[:-1]+r2):
        err = np.linalg.norm(road[j]-xy(n))
        check(err < .071, ('road 46', j, err))
        rows.append([n, j, *xy(n).round(6), *road[j].round(6), round(err, 6)])
    save(out/'Road.csv', 'node vertex osm_x_m osm_y_m ue_x_m ue_y_m shift_m', rows)
    parking, station = (np.array([xy(i) for i in refs[k][:-1]]) for k in [PARK, BUILDING])
    return world, road, p, xy(STOP), parking, station


def area(q):
    return .5*abs(q[:, 0]@np.roll(q[:, 1], -1)-q[:, 1]@np.roll(q[:, 0], -1))


def clip(poly, mask):
    """Clip a triangle to the convex, counterclockwise source parking outline."""
    for a, b in zip(mask, np.roll(mask, -1, axis=0)):
        h = (poly[:, 1]-a[1])*(b[0]-a[0])-(poly[:, 0]-a[0])*(b[1]-a[1])
        if h.max() < 0:
            return np.empty((0, 2))
        if h.min() >= 0:
            continue
        keep = []
        for i, p in enumerate(poly):
            if (h[i-1]<0) != (h[i]<0):
                keep.append(p+(poly[i-1]-p)*(h[i]/(h[i]-h[i-1])))
            if h[i]>=0:
                keep.append(p)
        poly = np.array(keep)
    return poly


def top(t, p):
    a = t[:, :, :2]-p
    b = np.roll(a, -1, axis=1)
    h = np.roll(a[:, :, 0]*b[:, :, 1]-a[:, :, 1]*b[:, :, 0], -1, axis=1)
    hits = np.flatnonzero(((h.min(1)>=-1e-10)|(h.max(1)<=1e-10)) & (abs(h.sum(1))>1e-9))
    if not len(hits):
        return np.nan, -1
    z = (h[hits]*t[hits, :, 2]).sum(1)/h[hits].sum(1)
    return z.max(), hits[z.argmax()]


def run(meshes, out):
    out.mkdir(parents=True, exist_ok=True)
    world, road, p, stop, park, station = reference(out)
    center = np.array(world['tiles'][39]['center'])*.01
    city, near = {}, []
    for model in ['city_39', 'detail_39']:
        for section, (m, v, f) in enumerate(parts(meshes/(model+'.p35'))):
            tri = v[f]+center
            d = distance(tri, p)
            near.append([model, section, m, d.argmin(), round(d.min(), 6), int((d<=9.).sum())])
            if model=='city_39':
                city.setdefault(m, tri)
    save(out/'Nearby.csv', 'model section material face nearest_xy_m faces_within_9m', near)
    check({(name, m) for name, _, m, _, _, count in near if count}=={('city_39',63),('city_39',78)},
          'review platform surroundings')

    # Geometric strips in the road mesh, independent of their legal or walking use.
    rows = []
    for j, offset in [(1, -20.), (2, 20.)]:
        tangent = road[j+1]-road[j]
        tangent /= np.linalg.norm(tangent)
        q = road[2]+offset*tangent
        region = city[63][:1100, :, :2]-q
        s, t = region@tangent, region@[-tangent[1], tangent[0]]
        use = (s.min(1)<0.) & (s.max(1)>0.) & (abs(t).max(1)<10.)
        edges = np.unique(t[use].round(3))+0.
        check(use.sum()==8 and np.array_equal(edges, [-4.,-2.8,0.,2.8,4.]), 'road profile')
        rows.append([j, offset, *q.round(6), ' '.join(map(str, np.flatnonzero(use))), *edges])
    save(out/'Sections.csv', 'segment chain_from_vertex2_m x_m y_m faces t0_m t1_m t2_m t3_m t4_m', rows)
    # StreetNormals splits two faces at the end of MI63. Verify all pavement area.
    all63 = city[63][:, :, :2]
    apron = np.r_[2068:2688, 2871:2873]
    paving = all63[apron]
    corners = all63[[2068,2398,2687,2652],[0,1,1,2]]
    full = .5*abs(np.linalg.det(paving[:,1:]-paving[:,:1])).sum()
    edges = np.roll(park, -1, axis=0)-park
    check((np.linalg.det(np.stack((edges, np.roll(edges, -1, axis=0)), axis=1))>0).all(), 'OSM outline')
    check(abs(full-1350.)<.005 and abs(area(corners)-full)<.005, ('city apron', corners, full))
    covered = sum(area(clip(t, park)) for t in paving)
    check(abs(covered-area(clip(corners, park)))<.002, 'clipping closure')
    # Every other projected asphalt triangle that reaches the parking lot
    # must already be within the covered area. Do not count these twice.
    redundant = 0.
    for i in np.setdiff1d(np.arange(len(all63)), apron):
        part = clip(all63[i], park)
        if area(part) < 1e-8:
            continue
        check(2688<=i<2738 and signed(part, corners).max()<.0001, ('other asphalt', i))
        redundant += area(part)
    check(848.92<covered<848.93 and 115.95<redundant<115.96, 'parking coverage')
    points = dict(platform=p, stop=stop, **{f'park{i}': q for i, q in enumerate(park)})
    points['poi'] = np.array(next(r['position'] for r in world['poi'] if r['id']=='привокзал'))[:2]*.01
    points['toe'] = city[70][890,:2,:2].mean(0)
    points['landing'] = city[70][840,:2,:2].mean(0)
    door = city[84][48]
    points['glass'] = door[:2,:2].mean(0)
    check(abs(np.linalg.norm(door[1]-door[0])-2.)<.0001 and abs(np.ptp(door[:,2])-2.6)<.0001,
          'street side opening')
    points['axis'] = closest(p, road)[1]
    check(np.linalg.norm(points['toe']-p)<10. and signed(p[None], park)[0]<-6.7, 'street alignment')
    rows = []
    for k, q in points.items():
        d, _, i = closest(q, road)
        z, j = top(city[63], q)
        ground, _ = top(city[78], q)
        t, _ = top(city[70], q)
        delta = [np.linalg.norm(q-p), np.linalg.norm(q-stop), d, signed(q[None],park)[0],
                 signed(q[None], corners)[0], signed(q[None],station)[0], z, ground, t]
        rows.append([k, *q.round(6), i, j, *[round(x, 6) if np.isfinite(x) else '' for x in delta]])
    save(out/'Positions.csv', 'point x_m y_m road46_segment mi63_face to_platform_m to_stop_m to_axis_m '
         'parking_signed_m paving_signed_m station_signed_m mi63_z_m mi78_z_m mi70_z_m', rows)
    sizes = np.linalg.norm(edges, axis=1)
    save(out/'Parking.csv', 'north_south_m across_m osm_m2 apron_m2 overlap_m2 outside_apron_m2 redundant_m2',
         [np.round([sizes[::2].mean(), sizes[1::2].mean(), area(park), full, covered, area(park)-covered, redundant], 6)])
    print('parking', area(park), 'apron', full, 'overlap', covered)
    # Two straight probes only. The map does not define a walking route.
    rows=[]
    for target in ('toe', 'stop'):
        d = points[target]-p
        length = np.linalg.norm(d)
        for u in np.linspace(0., 1., int(np.ceil(length/.10))+1):
            q = p+u*d
            z, j = top(city[63], q)
            ground, _ = top(city[78], q)
            check(np.isfinite(z+ground), ('surface gap', target, u))
            rows.append([target, round(length*u,6), *q.round(6), j, round(z,6), round(ground,6), round(z-ground,6)])
    save(out/'Profiles.csv', 'to chain_m x_m y_m mi63_face mi63_z_m mi78_z_m clear_m', rows)
    check(min(r[-1] for r in rows)>.06, 'surface below terrain')
    print('sampled MI63 minus MI78', min(r[-1] for r in rows), max(r[-1] for r in rows))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('meshes', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    run(args.meshes, args.out)
