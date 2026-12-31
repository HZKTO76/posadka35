"""№67 «Ниже некуда». От бокса Антона к сходке на Ворошилова.
  python3 -B Tests/MeetRoad.py Content/PosadkaData Saved/Meet [--ground Saved/TrafficGround]
За основу взяты дороги проекта © участники OpenStreetMap, ODbL 1.0.
Статические P35M и Читырка, метры UE. Без движущегося трафика и подвески.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import path
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table
from RiverRoute import clear, height, site
from ScoreRoad import surface
from SoundcheckRoad import guide
from StationRoad import HUBS, project
from WindowRoad import sample

SITE = np.array([-28., -286.])


def journey(roads):
    # Старт в точности как в последнем кадре подхода №66. Дуга
    # задней оси радиусом 4,5 м, затем с обочины в правую полосу.
    street = roads[52]
    g = unit(street[0]-street[1])
    rear = guide(street)[1] + HUBS[2, 0]*g
    for t in np.linspace(0., np.pi, 58):
        f = g*np.cos(t) + right(g)*np.sin(t)
        p = rear + 4.5*right(g-f)
        yield p, f
    # Каменная, Ленина, Калинина, Октябрьская, Советская, Ворошилова.
    line = chain(roads, [52, 61, 93, -83, 16, 17, 18, -96])
    line[1:5] += 2.12*right(unit(street[4]-street[1]))
    line[5:7] += 2.35*right(unit(street[6]-street[5]))
    line[17] += [1.1, 1.4]  # у водоотвода Калинина, как в №50
    # Короткий путь прямо к месту сходки пересёк бы высокий бордюр.
    # Пониженный съезд в 11 м от угла Советской. Заезд вдоль поляны.
    yield from drive([p, p+8.*f, *line[1:-1], np.array([35.93, -303.72]),
                      np.array([35.93, SITE[1]]), SITE-[HUBS[2, 0], 0.]])


def map_nodes(xy):
    # Сохраняем узлы в порядке движения и сверяем с массивом HUD.
    line = xy.round(6)
    keep, tasks = [0], [(0, len(xy)-1)]
    while tasks:
        i, j = tasks.pop()
        if j > i+1:
            v, q = line[j]-line[i], line[i+1:j]-line[i]
            deviation = np.linalg.norm(q-np.clip(q@v/(v@v),0.,1.)[:,None]*v, axis=1)
            k = deviation.argmax()
            if deviation[k] > .06:
                pivot = i+k+1
                tasks.extend([(pivot,j), (i,pivot)])
                continue
        keep.append(j)
    return line[keep]


def playback(rear, fw, s, yaw, radius, gear):
    # На грунте перед зрителями тестовый водитель держит до 10 км/ч.
    # Тот же путь и ограничение ускорений, меняем только шкалу времени.
    t, speed, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
    ds = np.diff(t)*(speed[1:]+speed[:-1])*.5
    u = speed**2
    remaining = s[-1]-np.r_[0., np.cumsum(ds)]
    limit = np.where(remaining>84., 50., np.where(remaining>68., 6., 10.))
    u = np.minimum(u, (limit/3.6)**2)
    for i in range(len(ds)):
        u[i+1] = min(u[i+1], u[i]+3.6*ds[i])
    for i in range(len(ds)-1,-1,-1):
        u[i] = min(u[i], u[i+1]+5.6*ds[i])
    v = np.sqrt(u)
    clock = np.r_[0., np.cumsum(2.*ds/(v[1:]+v[:-1]))]
    ts = np.r_[np.arange(0., clock[-1], 1./120), clock[-1]]
    angle = np.interp(ts, clock, alpha)
    xy = np.column_stack([np.interp(ts,clock,p) for p in poses[:,:2].T])
    return ts, np.interp(ts, clock, v), angle, np.c_[xy, np.cos(angle), np.sin(angle)]


def navigation(xy, poses):
    # Проверяем реальные вызовы HUD по каждому кадру. На дальних улицах
    # направление прямо на площадку даёт игроку свободу своего маршрута.
    src = r"""
#include "PosadkaMeetGuide.h"
#include "PosadkaScoreGuide.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace PosadkaMeet;
    static_assert(Route[0].X==PosadkaScore::Venue.X && Route[0].Y==PosadkaScore::Venue.Y);
    static_assert(Radius==2.5);
    for (const auto& P:Route) std::printf("%.9f %.9f\n",P.X,P.Y);
    for (const Point D : {Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        for (double R : {Radius+.01,Radius-.01,0.})
        {
            const double X=Venue.X+D.X*R,Y=Venue.Y+D.Y*R;
            assert((Distance(X,Y)<=Radius)==(R<=Radius));
            const auto H=Guide(X,Y,D.X,D.Y);
            assert(!H.Reverse && H.OnRoute==(R>Radius));
            assert(std::hypot(H.Ahead.X-Venue.X,H.Ahead.Y-Venue.Y)<=std::max(0.,R-Radius)+1.e-6);
        }
    }
    assert(!Guide(0.,0.).OnRoute && Guide(0.,0.).Ahead.X==Venue.X);
    double X,Y,F,G;
    while (std::scanf("%lf%lf%lf%lf",&X,&Y,&F,&G)==4)
    {
        const auto H=Guide(X,Y,F,G);
        assert(!H.Reverse && !H.BackMetres && H.Metres==Guide(X,Y).Metres);
        std::printf("%.10f %.10f %.10f %d %.10f\n",
                    H.Ahead.X,H.Ahead.Y,H.Metres,int(H.OnRoute),Distance(X,Y));
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'MeetGuide'
        subprocess.run([os.environ.get('CXX','c++'), '-O2', '-pipe', '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=src, text=True, check=True)
        feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in poses)
        lines = subprocess.check_output([binary],input=feed,text=True).splitlines()
    line = np.array([row.split() for row in lines[:-len(poses)]],dtype=float)
    hint = np.array([row.split() for row in lines[-len(poses):]],dtype=float)
    assert hint.shape == (len(poses),5) and np.isfinite(hint).all()
    assert np.allclose(line,map_nodes(xy),atol=1.e-7,rtol=0.)
    arc = distance(line)
    gap, along = np.array([project(line,p) for p in poses[:,:2]]).T
    assert np.diff(arc).min()>0. and gap.max()<.1
    direct = np.linalg.norm(poses[:,:2]-SITE,axis=1)
    visible = direct>2.5
    assert np.all(hint[:,3]==visible) and abs(hint[:,4]-direct).max()<1.e-6
    lead = along+np.clip(.30*direct,2.5,8.)
    aim = np.column_stack([np.interp(lead,arc,axis) for axis in line.T])
    aim[~visible] = SITE
    remaining = np.where(visible,arc[-1]-along+gap,direct)
    assert abs(hint[:,:2]-aim).max()<1.e-5 and abs(hint[:,2]-remaining).max()<1.e-5
    return hint, gap, len(line), arc[-1]


def survey(data, world):
    # На поляне отдельно проверяем габариты площадки и парковки,
    # включая стены, P35M декораций и растительность. Роли условны.
    rows = []
    axis = np.array([-1.,0.])
    traffic = list(lanes(data/'runtime/traffic.bin'))
    for name, p, bounds in [('parking', SITE, (5.,3.8,1.15)),
                            ('show', np.array([-15.,-286.]), (7.,4.,1.65))]:
        terrain, scene = site(data,world,p)
        z = height(terrain,p)
        clear(scene,p,axis,z,bounds)
        gap = min(project(l,p)[0] for l in traffic)
        assert gap>bounds[0]+2.
        rows.append([name, *p, *np.round([z,2*bounds[0],2*bounds[1],gap],6)])
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    cli.add_argument('--ground',type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    car = world['vehicles'][3]
    assert car['body']=='torp' and 'localOverride' not in car
    roads = [np.array(r)*.01 for r in world['roads']]
    plots = survey(args.data,world)
    xy, fw, s, yaw, radius, rear, gear = path(journey(roads))
    assert np.all(gear==1.) and abs(radius).min()>=4.5-1.e-7
    assert np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    assert np.allclose(xy[-1], SITE) and np.allclose(fw[-1],[-1.,0.])
    t, speed, alpha, poses = playback(rear, fw, s, yaw, radius, gear)
    assert speed.max()*3.6<=50.+1.e-5 and abs(speed[0])+abs(speed[-1])<1.e-7
    assert np.allclose(poses[[0,-1],:2],xy[[0,-1]],atol=1.e-6,rtol=0.)
    hints, error, count, length = navigation(xy, poses)
    tilt, gap, wheel = checks(args.data,world,args.ground,poses)
    mat = surface(args.data,world,poses,wheel)
    assert gap.min()>7. and (mat[-1]==78).all()
    off = (mat!=63).any(axis=1)
    dist = np.linalg.norm(poses[off,:2]-SITE,axis=1)
    assert np.all((dist<76.) | (np.linalg.norm(poses[off,:2]-xy[0],axis=1)<21.))
    rows, arrows = [], []
    for hz in (30,60,120):
        ids = np.r_[np.arange(0,len(t)-1,120//hz),len(t)-1]
        assert np.diff(t[ids]).max()<1./hz+1.e-7 and abs(np.diff(alpha[ids])).max()<.7/hz
        p, f = poses[ids,:2], poses[ids,2:]
        step = np.linalg.norm(np.diff(p,axis=0),axis=1)
        assert 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        h = hints[ids]
        visible = h[:,3].astype(bool)
        assert np.count_nonzero(np.diff(visible))==1 and not visible[-1]
        delta = np.diff(h[:,2])
        d = h[visible,:2]-p[visible]
        f = f[visible]
        dot = (d*f).sum(axis=1)
        turn = abs(np.diff(np.unwrap(np.arctan2(f[:,0]*d[:,1]-f[:,1]*d[:,0],dot))))
        assert delta.max()<0. and delta.min()>-15./hz and dot.min()>0. and turn.max()<1./hz
        arrows.append([hz,count,len(ids),*np.round([length,error[ids].max(),np.degrees(turn.max())],6)])
        heights_mm = 1000.*abs(np.diff(wheel[ids],axis=0)).max(axis=0)
        assert heights_mm.max()<50., (hz,heights_mm,p[abs(np.diff(wheel[ids],axis=0)).max(1).argmax()])
        counts = [int((mat[ids]==mi).sum()) for mi in (63,75,78)]
        assert sum(counts)==4*len(ids)
        rows.append([hz,len(xy),len(ids),4*len(ids),*counts,*np.round([s[-1],t[-1],step.max(),
                     gap[ids].min(),*heights_mm],6)])
    args.out.mkdir(parents=True,exist_ok=True)
    table(args.out/'meet-site.csv','area x_m y_m z_m length_m width_m lane_gap_m',plots)
    table(args.out/'meet-road.csv','hz nodes frames contacts mi63 mi75 mi78 total_m moving_s '
          'max_step_m house_gap_m fl_mm fr_mm rl_mm rr_mm',rows)
    table(args.out/'meet-guide.csv','hz markers frames map_m map_error_m arrow_step_deg',arrows)
    for name in ('meet-site.csv','meet-road.csv','meet-guide.csv'):
        print((args.out/name).read_text(),end='')


if __name__=='__main__':
    main()
