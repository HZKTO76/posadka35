"""Стык №50 и №51. Разворот Читырки у кафе на Базарной.
  python3 -B Tests/StudioTurn.py Content/PosadkaData Saved/Studio [--ground Saved/TrafficGround]
Вне UE. Кинематика задней оси на статических P35M, без потока машин.
Метры и радианы UE. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from BoxRoute import contacts
from CafeRoute import right
from DawnRoad import checks
from GateRoute import table
from StationRoad import HUBS
from StudioRoad import route as departure
from WindowRoad import route as arrival


RADIUS = 4.5
HZ = 120


def turn(back, f):
    # Если бы метка приходилась на центр задней оси, хватило бы трёх
    # поворотов по 60°. Здесь при развороте на месте заднюю ось нужно
    # переместить на две длины её выноса h вдоль исходного курса.
    # Для углов остановки a,b сумма перемещений трёх дуг даёт
    # sin(a) - sin(b) = h/R, cos(a) - cos(b) = 1.
    h = -HUBS[2, 0]
    middle = np.pi*.5+np.arctan(h/RADIUS)
    half = np.arcsin(.5*np.hypot(1., h/RADIUS))
    a, b = middle-half, middle+half
    assert 0.<a<b<np.pi
    segments = []
    stops = [0]
    for start, end, gear in ((0., a, 1), (a, b, -1), (b, np.pi, 1)):
        # Фронт машины вращается влево. На второй дуге сдаём назад
        # с рулём вправо. По секунде стоянки на смену руля и передачи.
        length = (end-start)*RADIUS
        cap = 1.5 if gear<0 else 1.9
        duration = np.ceil(10.*max(1.5*length/cap, np.sqrt(6.*length/1.5)))*.1
        count = round(duration*HZ)
        u = np.linspace(0., 1., count+1)
        theta = start+(end-start)*u*u*(3.-2.*u)
        speed = gear*length*6.*u*(1.-u)/duration
        assert np.abs(speed).max()<=cap and 6.*length/duration**2<=1.5
        assert np.max(speed**2)/RADIUS<2.1
        axis = np.cos(theta[:, None])*f-np.sin(theta[:, None])*right(f)
        rear = back-gear*RADIUS*right(axis[0]-axis)
        xy = rear+h*axis
        assert np.max(np.abs(np.linalg.norm(rear+gear*RADIUS*right(axis[0])-back, axis=1)-RADIUS))<1.e-9
        # Смещение задней оси параллельно средней касательной на каждом шаге.
        tangent = axis[1:]+axis[:-1]
        delta = np.diff(rear, axis=0)
        assert np.min(gear*(delta*tangent).sum(axis=1))>0.
        assert np.max(np.abs((delta*right(tangent)).sum(axis=1)))<1.e-10
        block = np.c_[xy, axis, speed]
        if segments:
            assert np.allclose(segments[-1][-1], block[0], atol=1.e-10, rtol=0.)
            segments.append(np.repeat(block[:1], HZ, axis=0))
            stops.append(stops[-1]+HZ)
            block = block[1:]
        stops.append(stops[-1]+count)
        segments.append(block)
        back = rear[-1]
    return np.vstack(segments), np.array(stops)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    car = world["vehicles"][3]
    assert car["body"]=="torp" and "localOverride" not in car
    roads = [np.array(r)*.01 for r in world["roads"]]
    dk = next(np.array(p["position"][:2])*.01 for p in world["poi"] if p["id"]=="дк")
    prev, facing = arrival(roads)
    after, forward = departure(roads, dk)
    trace, stops = turn(prev[-1], facing[-1])
    xy, fw, speed = trace[:, :2], trace[:, 2:4], trace[:, 4]
    rear = xy+HUBS[2, 0]*fw
    assert np.allclose(rear[[0,-1]], [prev[-1], after[0]], atol=1.e-8, rtol=0.)
    assert np.allclose(fw[[0,-1]], [facing[-1], forward[0]], atol=1.e-8, rtol=0.)
    assert np.linalg.norm(xy[-1]-xy[0])<1.e-8 and np.all(speed[stops]==0.)
    assert stops[-1]==len(trace)-1
    _, gap, wheels = checks(args.data, world, args.ground, trace[:, :4])
    points = contacts(xy, fw)
    assert points.shape==(len(trace), 4, 2) and wheels.shape==(len(trace), 4)
    rows = []
    for hz in (30, 60, 120):
        k = np.arange(0, len(trace), HZ//hz)
        assert np.isin(stops, k).all()
        heights = np.abs(np.diff(wheels[k], axis=0)).max(axis=0)
        assert np.max(heights)<.05
        angle = np.unwrap(np.arctan2(fw[k,1], fw[k,0]))
        assert np.abs(np.diff(angle)).max()*hz<.43
        assert np.abs(np.diff(speed[k])).max()*hz<=1.5
        assert np.count_nonzero(np.diff((speed[k]<0.).astype(int)))==2
        travel = np.linalg.norm(np.diff(xy[k], axis=0), axis=1).sum()
        rows.append([hz, len(k), 4*len(k), RADIUS, stops[-1]/HZ,
                     *np.round([travel, gap[k].min(), 3.6*speed[k].max(), -3.6*speed[k].min(),
                                *heights*1000.], 6)])
    args.out.mkdir(exist_ok=True, parents=True)
    table(args.out/"studio-turn.csv", "hz frames contacts rear_radius_m total_s centre_m building_gap_m "
          "forward_kph reverse_kph fl_mm fr_mm rl_mm rr_mm", rows)
    # Вся сетка 30 Гц, включая каждый момент остановки. XYZ четырёх опор.
    track = np.c_[np.arange(len(trace))/HZ, trace, gap,
                  np.dstack([points, wheels]).reshape(len(trace), 12)]
    table(args.out/"studio-turn-path.csv", "s x_m y_m fx fy rear_m_s gap_m "
          "fl_x fl_y fl_z fr_x fr_y fr_z rl_x rl_y rl_z rr_x rr_y rr_z", np.round(track[::4], 9))
    print(f"StudioTurn: {stops/HZ} s, R={RADIUS} m, building gap {gap.min():.3f} m")


if __name__=="__main__":
    main()
