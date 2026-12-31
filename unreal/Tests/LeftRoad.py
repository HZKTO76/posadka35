"""№68 «Левый канал». С поляны на Ворошилова к студии БПАН в ДК.
  python3 -B Tests/LeftRoad.py Content/PosadkaData Saved/Left [--ground Saved/TrafficGround]
Дороги проекта © участники OpenStreetMap, ODbL 1.0. Метры UE.
Кинематика Читырки по статическим P35M, без дорожной подвески и живого трафика.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import path
from CafeRoute import drive, project as snap, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance, lanes
from GateRoute import table
from MeetRoad import SITE, map_nodes
from RiverRoute import clear, height, site
from ScoreRoad import surface
from StationRoad import HUBS, project
from WindowRoad import sample


def journey(roads, dk):
    # На старте №68 машина стоит как на финише №67. Если повернуть
    # сразу, кромка машины заденет дерево. Разворот через 8 м.
    facing = np.array([-1., 0.])
    rear = SITE+HUBS[2, 0]*facing
    arc = rear+8.*facing
    yield from drive([rear, arc])
    for a in np.linspace(0., np.pi, 58):
        f = facing*np.cos(a)+right(facing)*np.sin(a)
        p = arc+4.5*right(facing-f)
        yield p, f
    # Выезжаем через пониженный бордюр из №67. До ДК общий путь
    # с №51 по Энергетиков, включая объезд стыка у Y=−519.
    main = chain(roads, [96, 283, -19, -20])
    g = unit(main[-1]-main[-2])
    stop = snap(dk, *roads[20][:2])-3.96*right(g)-9.*g

    def seam(y, shift):
        b, c = main[-3:-1] if y < -509. else main[-4:-2]
        assert c[1] < y < b[1]
        return b+(c-b)*((y-b[1])/(c[1]-b[1]))-[shift, 0.]

    curb = snap(np.array([35.93, -303.72]), *roads[96])
    start = stop-32.*g+3.96*right(g)
    approach = [p, p+[4., 0.], np.array([-22., -289.]), np.array([35.93, -286.]), curb,
                *main[1:-3], seam(-493., 0.), main[-3]-[1., 0.], seam(-514., 1.),
                seam(-530., 1.), seam(-552., 0.), start]
    yield from drive(approach)
    # Заезд по кубической кривой от последней касательной, как в №36.
    # При коротком повороте переднее левое колесо задевает бордюр.
    end = stop+HUBS[2, 0]*g
    b = start+10.*unit(start-approach[-2])
    c = end-11.*g
    for v in np.linspace(0., 1., 181)[1:]:
        u = 1.-v
        back = u**3*start+3.*u*u*v*b+3.*u*v*v*c+v**3*end
        tangent = u*u*(b-start)+2.*u*v*(c-b)+v*v*(end-c)
        yield back, unit(tangent)


def playback(rear, fw, s, yaw, radius, gear):
    # На поляне до 10 км/ч, на съезде до 6 км/ч. Накладываем ограничения
    # на кинематическую пробу №50, сохраняя её геометрию и плавный разгон.
    t, speed, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
    ds = np.diff(t)*(speed[1:]+speed[:-1])*.5
    along = np.r_[0., np.cumsum(ds)]
    limit = np.where(along < 92., 10., np.where(along < 124., 6., 50.))
    u = np.minimum(speed**2, (limit/3.6)**2)
    for i in range(len(ds)):
        u[i+1] = min(u[i+1], u[i]+3.2*ds[i])
    for i in range(len(ds)-1, -1, -1):
        u[i] = min(u[i], u[i+1]+5.6*ds[i])
    v = np.sqrt(u)
    clock = np.r_[0., np.cumsum(2.*ds/(v[1:]+v[:-1]))]
    ts = np.r_[np.arange(0., clock[-1], 1./120), clock[-1]]
    angle = np.interp(ts, clock, alpha)
    xy = np.column_stack([np.interp(ts, clock, p) for p in poses[:, :2].T])
    return ts, np.interp(ts, clock, v), angle, np.c_[xy, np.cos(angle), np.sin(angle)]


def navigation(xy, poses):
    # Компилируем именно игровой указатель. Точное совпадение с финишем №67
    # и сдвиг точки парковки №51 проверяем до округления до метров HUD.
    source = r"""
#include "PosadkaLeftGuide.h"
#include "PosadkaMeetGuide.h"
#include "PosadkaStudioRun.h"
#include "PosadkaLineup.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace PosadkaLeft;
    static_assert(Route[0].X==PosadkaMeet::Venue.X && Route[0].Y==PosadkaMeet::Venue.Y);
    assert(std::abs(Distance(PosadkaStudio::Venue.X,PosadkaStudio::Venue.Y)-.20)<1.e-6);
    static_assert(Radius==PosadkaStudio::Radius && Radius==2.2);
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",Car.TrafficLength,Car.TrafficWidth);
    for (const auto& P:Route) std::printf("%.9f %.9f\n",P.X,P.Y);
    for (const Point D:{Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        const auto Start=Guide(Route[0].X+2.49*D.X,Route[0].Y+2.49*D.Y,-1.,0.);
        assert(Start.OnRoute && Start.Ahead.X<Route[0].X);
        for (double R:{Radius+.01,Radius-.01,0.})
        {
            const double X=Venue.X+D.X*R,Y=Venue.Y+D.Y*R;
            assert((Distance(X,Y)<=Radius)==(R<=Radius));
            const auto H=Guide(X,Y,D.X,D.Y);
            assert(H.OnRoute==(R>Radius));
            assert(std::hypot(H.Ahead.X-Venue.X,H.Ahead.Y-Venue.Y)<=std::max(0.,R-Radius)+1.e-6);
        }
    }
    assert(!Guide(0.,0.).OnRoute && Guide(0.,0.).Ahead.X==Venue.X);
    double X,Y,F,G;
    while (std::scanf("%lf%lf%lf%lf",&X,&Y,&F,&G)==4)
    {
        const auto H=Guide(X,Y,F,G);
        std::printf("%.10f %.10f %.10f %d %.10f\n",
                    H.Ahead.X,H.Ahead.Y,H.Metres,int(H.OnRoute),Distance(X,Y));
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'LeftGuide'
        subprocess.run([os.environ.get('CXX', 'c++'), '-O2', '-pipe', '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in poses)
        lines = subprocess.check_output([binary], input=feed, text=True).splitlines()
    size = np.fromstring(lines[0], sep=' ')
    line = np.array([row.split() for row in lines[1:-len(poses)]], dtype=float)
    hint = np.array([row.split() for row in lines[-len(poses):]], dtype=float)
    assert hint.shape == (len(poses), 5) and np.isfinite(hint).all()
    assert np.allclose(line, map_nodes(xy), atol=1.e-7, rtol=0.)
    arc = distance(line)
    gap, along = np.array([project(line, p) for p in poses[:, :2]]).T
    assert np.diff(arc).min()>0. and gap.max()<.1
    direct = np.linalg.norm(poses[:, :2]-line[-1], axis=1)
    visible = direct>2.2
    assert np.all(hint[:, 3]==visible) and abs(hint[:, 4]-direct).max()<1.e-6
    lead = along+np.clip(.30*direct, 2.2, 8.)
    aim = np.column_stack([np.interp(lead, arc, axis) for axis in line.T])
    aim[~visible] = line[-1]
    remaining = np.where(visible, arc[-1]-along+gap, direct)
    assert abs(hint[:, :2]-aim).max()<1.e-5 and abs(hint[:, 2]-remaining).max()<1.e-5
    return hint, gap, len(line), arc[-1], size


def survey(data, world, xy, fw, length, width):
    traffic = list(lanes(data/'runtime/traffic.bin'))
    rows = []
    for name, i in [('meet', 0), ('studio', -1)]:
        p = xy[i]
        terrain, scene = site(data, world, p)
        z = height(terrain, p)
        clear(scene, p, fw[i], z, (2.25, 1.11, 1.15))
        gap = min(project(line, p)[0] for line in traffic)
        assert gap>2.07, gap
        corners = [p+a*length*fw[i]+b*width*right(fw[i]) for a in (-1,1) for b in (-1,1)]
        margin = min(project(line, q)[0] for line in traffic for q in corners)-.95
        assert margin>.12, margin
        rows.append([name, *np.round([*p, z, *fw[i], gap, margin], 6)])
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--ground', type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    car = world['vehicles'][3]
    assert car['body']=='torp' and 'localOverride' not in car
    roads = [np.array(r)*.01 for r in world['roads']]
    dk = next(np.array(p['position'][:2])*.01 for p in world['poi'] if p['id']=='дк')
    xy, fw, s, yaw, radius, rear, gear = path(journey(roads, dk))
    assert np.all(gear==1.) and abs(radius).min()>=4.5-1.e-7
    assert np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    assert np.allclose(xy[0], SITE) and np.allclose(fw[0], [-1., 0.])
    t, speed, alpha, poses = playback(rear, fw, s, yaw, radius, gear)
    assert speed.max()*3.6<=50.+1.e-5 and abs(speed[0])+abs(speed[-1])<1.e-7
    assert np.allclose(poses[[0,-1], :2], xy[[0,-1]], atol=1.e-6, rtol=0.)
    hints, error, count, length, size = navigation(xy, poses)
    plots = survey(args.data, world, xy, fw, *size)
    tilt, gap, wheel = checks(args.data, world, args.ground, poses)
    mat = surface(args.data, world, poses, wheel)
    assert gap.min()>10. and (mat[-1]==63).all() and (mat[0]==78).all()
    off = (mat!=63).any(axis=1)
    assert np.all(np.linalg.norm(poses[off, :2]-SITE, axis=1)<76.)
    rows, arrows = [], []
    for hz in (30, 60, 120):
        ids = np.r_[np.arange(0, len(t)-1, 120//hz), len(t)-1]
        assert np.diff(t[ids]).max()<1./hz+1.e-7 and abs(np.diff(alpha[ids])).max()<.7/hz
        p, f = poses[ids, :2], poses[ids, 2:]
        step = np.linalg.norm(np.diff(p, axis=0), axis=1)
        assert 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        h = hints[ids]
        visible = h[:, 3].astype(bool)
        assert np.count_nonzero(np.diff(visible))==1 and not visible[-1]
        delta = np.diff(h[:, 2])
        d = h[visible, :2]-p[visible]
        f = f[visible]
        dot = (d*f).sum(axis=1)
        turn = abs(np.diff(np.unwrap(np.arctan2(f[:, 0]*d[:, 1]-f[:, 1]*d[:, 0], dot))))
        assert delta.max()<0. and delta.min()>-15./hz and dot.min()>0. and turn.max()<1./hz
        arrows.append([hz, count, len(ids), *np.round([length, error[ids].max(), np.degrees(turn.max())], 6)])
        heights_mm = 1000.*abs(np.diff(wheel[ids], axis=0)).max(axis=0)
        assert heights_mm.max()<50., (hz, heights_mm, p[abs(np.diff(wheel[ids], axis=0)).max(1).argmax()])
        counts = [int((mat[ids]==mi).sum()) for mi in (63,75,78)]
        assert sum(counts)==4*len(ids)
        rows.append([hz, len(xy), len(ids), 4*len(ids), *counts, *np.round([s[-1], t[-1], step.max(),
                     gap[ids].min(), *heights_mm], 6)])
    args.out.mkdir(parents=True, exist_ok=True)
    table(args.out/'left-site.csv', 'area x_m y_m z_m forward_x forward_y lane_gap_m parallel_gap_m', plots)
    table(args.out/'left-road.csv', 'hz nodes frames contacts mi63 mi75 mi78 total_m moving_s '
          'max_step_m house_gap_m fl_mm fr_mm rl_mm rr_mm', rows)
    table(args.out/'left-guide.csv', 'hz markers frames map_m map_error_m arrow_step_deg', arrows)
    for name in ('left-site.csv', 'left-road.csv', 'left-guide.csv'):
        print((args.out/name).read_text(), end='')


if __name__=='__main__':
    main()
