"""№92. Разведка площадки по мешам P35M, метры UE. Без движущегося трафика.
Дороги © участники OpenStreetMap, ODbL 1.0. Из unreal после RestoreData.
python3 -B Tests/BendSite.py Content/PosadkaData Saved/Bend
"""
import csv
import json
from pathlib import Path
import sys

import numpy as np
from CafeRoute import right, unit
from RiverRoute import clear
from ShrubSearch import heights
from StationRoad import triangles
from StationSash import read
from WestRoute import around


def check(data, dest):
    dest.mkdir(exist_ok=True, parents=True)
    world = json.loads((data/'runtime/world.json').read_text(encoding='utf8'))
    # Длинная прямая перед съездом №81. Идём в том же направлении.
    start, end = np.array(world['roads'][22], float)[::-1]*.01
    f = unit(end-start)
    r = right(f)
    road = np.arange(15., np.linalg.norm(end-start)-15., .5)
    axis = start+road[:, None]*f
    tiles = [t for t in world["tiles"] if t["mesh"] and
             np.linalg.norm(np.array(t["center"][:2])*.01-axis.mean(0)) < 500.]
    bounds = np.array([axis.min(0)-10., axis.max(0)+10.])
    floor, _ = triangles(data/'meshes', tiles, bounds)
    paving = np.array([tri for mi, tri in floor if mi == 63])
    ground = np.array([tri for mi, tri in floor if mi == 78])
    support = np.array([tri for mi, tri in floor])
    blocks = []
    for tri, _ in around(data, tiles, np.vstack([axis+i*r for i in (-5.,0.,5.)])):
        local = (tri[:, :, :2]-start)@r
        use = (local.min(1)<=8.) & (local.max(1)>=-8.)
        if use.any():
            blocks.append(tri[use])
    scene = np.concatenate(blocks)
    lo, hi = scene[:, :, :2].min(1), scene[:, :, :2].max(1)

    def lane(side, box, hubs=None):
        xy = axis+side*r
        on_road = hubs is not None
        probes = [(s, d) for s in (-1.75, 1.75) for d in (-.88, .88)]+hubs if on_road else [(0, 0)]
        points = np.vstack([xy+s*f+d*r for s, d in probes])
        z = heights(paving if on_road else support, points).reshape(len(probes), -1)
        ok = np.isfinite(z).all(0)
        if on_road:
            terrain = heights(ground, points).reshape(z.shape)
            ok &= (z >= terrain).all(0)
            ok &= (np.ptp(z, axis=0) < .24)
        z = z.mean(0)
        for i in np.flatnonzero(ok):
            p = xy[i]
            candidates = ((hi >= p-4.) & (lo <= p+4.)).all(1)
            try:
                clear(scene[candidates], p, f, z[i], box)
            except AssertionError:
                ok[i] = False
        return ok, z

    # Штатная машина ДПС вместе с зеркалами и колёсами.
    patrol = next(v for v in world["vehicles"] if v["type"] == "dps")
    wheels = [(w["model"], w["position"]) for w in patrol["wheels"]]
    assert len(wheels) == 4
    for model, offset in [(patrol["body"], [0., 0., 0.])] + wheels:
        points = np.vstack([np.frombuffer(v, '<f4').reshape(-1, 9)[:, :3]
                            for _, v, _ in read(data/'meshes'/(model+'.p35'))]) + offset
        assert np.all(np.abs(points) <= [242., 106., 178.])
    # Центры ступиц до переоборудования фургона. Маршрут проверен
    # по пятнам колёс и четырём дополнительным точкам у краёв машины.
    hubs = [(x, y) for x in (-1.15, 1.15) for y in (-.73, .73)]
    truck, surface = lane(1.55, (2.95, 1.14, 1.43), hubs)
    car, _ = lane(-1.55, (2.42, 1.06, .89), [(x*.01, y*.01) for _, (x, y, _) in wheels])
    near, _ = lane(3.35, (.40, .40, .97))
    far, _ = lane(4.20, (.40, .40, .97))
    # Контрольная полоса пересекает перепад у края проезжей части.
    curb, _ = lane(4.65, (.40, .40, .97))
    both = truck & car
    out = near & far
    def spans(ok):
        changes = np.diff(np.r_[0, ok, 0].astype(int))
        return [(i, j-1) for i, j in zip(np.flatnonzero(changes == 1), np.flatnonzero(changes == -1))]
    for name, ok in [('truck', truck), ('car', car), ('both', both), ('curb', curb), ('exit', out), ('all', both & out)]:
        pieces = sorted(spans(ok), key=lambda x: x[0]-x[1])[:3]
        print(name, int(ok.sum()), [(float(road[i]), float(road[j])) for i, j in pieces])
    # Участок с запасом до поворота. Координаты сечений не включают
    # ширину дверей в движении или возможный разворот после удара.
    stage = (road >= 90.) & (road <= 210.)
    assert stage.sum() == 241 and (both & out)[stage].all()
    assert np.isclose(np.linalg.norm(f), 1.) and np.dot(f, r) < 1.e-9
    i, = np.flatnonzero(road == 150.)
    print('axis 150 m', np.round(axis[i], 3), 'yaw', round(np.degrees(np.arctan2(f[1], f[0])), 2))
    with (dest/'bend-site.csv').open('w', encoding='utf8', newline='') as log:
        writer = csv.writer(log,lineterminator='\n')
        writer.writerow(('s_m','axis_x_m','axis_y_m','truck_z_m','truck','car','near','far','curb'))
        for i, p in enumerate(axis):
            writer.writerow([road[i], *np.round(p, 4), round(surface[i], 4) if truck[i] else '',
                             int(truck[i]), int(car[i]), int(near[i]), int(far[i]), int(curb[i])])


if __name__ == '__main__':
    check(*map(Path, sys.argv[1:3]))
