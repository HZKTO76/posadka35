"""№70. С выезда из «Сосен» к боксам БПАН. Из unreal/ после RestoreData.
  python3 -B Tests/MidnightRoad.py Content/PosadkaData Saved/Midnight [--ground Saved/TrafficGround]
Дороги © участники OpenStreetMap, ODbL 1.0. Игровые площадки, метры UE.
Кинематика штатной Читырки по статическим P35M. Без живого трафика и подвески.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from AdvanceRoad import sample, yard_check
from AirliftRoad import survey
from BankYardRoad import path
from BoxRoute import course
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DitchRoute import distance
from GateRoute import table
from MeetRoad import map_nodes
from ScoreRoad import surface
from StationRoad import HUBS, project


def journey(roads):
    # Та же ось, что в конце №69. На ближней обочине у выезда
    # деревья. Разворачиваемся через 25,5 м на свободной площадке.
    main = roads[150]
    slide, radius, side = 25.5, 4.5, 5.4
    f = unit(main[0]-main[1])
    start = main[0]-53.*f+3.91*right(f)
    rear = start+HUBS[2, 0]*f
    arc = rear+slide*f+(side-3.91)*right(f)
    yield from drive([rear, rear+1.5*f, rear+8.*f-2.6*right(f), rear+12.5*f-2.6*right(f), arc-1.*f, arc])
    for a in np.linspace(0., np.pi, 64)[1:]:
        g = f*np.cos(a)-right(f)*np.sin(a)
        p = arc-radius*right(f-g)
        yield p, g
    yard, fw, _ = course()
    back = yard+HUBS[2, 0]*fw
    # По правой половине полотна мимо деревьев. В бокс заезжаем
    # по колеям №10, с тем же положением задней оси, что в №59.
    curb = (2.*radius-side-1.6)*right(f)
    line = [p, p-1.5*f, p-10.*f+curb, p-22.*f+curb, p-50.*f+(2.*radius-side)*right(f),
            *main[1:], [84.3, yard[0, 1]], back[0]]
    yield from drive(line)
    yield from zip(back, fw)


def navigation(xy, poses):
    # Сверяем реальную стрелку UE с проекцией центра машины и курсом кузова.
    source = r"""
#include "PosadkaMidnightGuide.h"
#include "PosadkaAirliftGuide.h"
#include "PosadkaLineup.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace PosadkaMidnight;
    static_assert(Route[0].X==PosadkaAirlift::Field.X && Route[0].Y==PosadkaAirlift::Field.Y);
    static_assert(Venue.X==PosadkaSpot::Road::Garage.X && Venue.Y==PosadkaSpot::Road::Garage.Y && Radius==2.2);
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",Car.TrafficLength,Car.TrafficWidth);
    for (const auto& P:Route) std::printf("%.9f %.9f\n",P.X,P.Y);
    for (const Point D:{Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        const auto Start=Guide(Route[0].X+2.19*D.X,Route[0].Y+2.19*D.Y,.992835,.119497);
        assert(Start.OnRoute && Start.Ahead.X>Route[0].X && std::abs(Start.Angle)<1.4);
        for (double R:{Radius+.01,Radius-.01,0.})
        {
            const double X=Venue.X+D.X*R,Y=Venue.Y+D.Y*R;
            assert((Distance(X,Y)<=Radius)==(R<=Radius));
            const auto H=Guide(X,Y,D.X,D.Y);
            assert(H.OnRoute==(R>Radius));
            if (R<=Radius) assert(H.Ahead.X==Venue.X && H.Ahead.Y==Venue.Y);
        }
    }
    const auto Away=Guide(0.,0.,1.,0.);
    assert(!Away.OnRoute && Away.Ahead.X==Venue.X && Away.Angle<0.);
    double X,Y,F,G;
    while (std::scanf("%lf%lf%lf%lf",&X,&Y,&F,&G)==4)
    {
        const auto H=Guide(X,Y,F,G);
        std::printf("%.10f %.10f %.10f %d %.10f %.10f\n",
                    H.Ahead.X,H.Ahead.Y,H.Metres,int(H.OnRoute),Distance(X,Y),H.Angle);
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'MidnightGuide'
        subprocess.run([os.environ.get('CXX', 'c++'), '-O1', '-pipe', '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        def read(frames):
            feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in frames)
            lines = subprocess.check_output([binary], input=feed, text=True).splitlines()
            head = np.array([row.split() for row in lines[:-len(frames)]], dtype=float)
            body = np.array([row.split() for row in lines[-len(frames):]], dtype=float)
            return head[0], head[1:], body

        size, line, hint = read(poses)
        assert line[:, 0].argmax()==19
        # При боковом отклонении 2,2 м части выезда пролегают ближе
        # к противоположной ветке. Указатель не должен терять направление.
        sample = poses[(poses[:, 0]>=line[0, 0]+3.) & (poses[:, 0]<=line[0, 0]+18.)]
        assert len(sample)>0
        for shift in (-2.2, 2.2):
            trial = sample.copy()
            trial[:, :2] += shift*right(trial[:, 2:])
            _, _, lateral = read(trial)
            assert lateral[:, 3].all() and abs(lateral[:, 5]).max()<np.pi*.5
            for direction in (1, -1):
                keep = direction*trial[:, 2]>0.
                assert abs(np.diff(lateral[keep, 2])).max()<3.
    assert hint.shape == (len(poses), 6) and np.isfinite(hint).all()
    assert np.allclose(line, map_nodes(xy), atol=1.e-7, rtol=0.)
    arc = distance(line)
    gap, along = np.array([project(line, p) for p in poses[:, :2]]).T
    assert np.diff(arc).min()>0. and gap.max()<.1
    direct = np.linalg.norm(poses[:, :2]-line[-1], axis=1)
    on = direct>2.2
    assert np.all(hint[:, 3]==on) and abs(hint[:, 4]-direct).max()<1.e-6
    lead = along+np.clip(.30*direct, 2.2, 6.)
    aim = np.column_stack([np.interp(lead, arc, axis) for axis in line.T])
    aim[~on] = line[-1]
    remaining = np.where(on, arc[-1]-along+gap, direct)
    assert abs(hint[:, :2]-aim).max()<1.e-5 and abs(hint[:, 2]-remaining).max()<1.e-5
    delta = aim[on]-poses[on, :2]
    front = poses[on, 2:]
    forward = np.sum(front*delta, axis=1)
    angle = np.arctan2(np.sum(right(front)*delta, axis=1), forward)
    assert forward.min()>0. and abs(hint[on, 5]-angle).max()<1.e-5
    return hint, gap, len(line), arc[-1], size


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
    xy, fw, s, yaw, radius, rear, gear = path(journey(roads))
    assert np.all(gear==1.) and abs(radius).min()>=4.5-1.e-7
    assert np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    t, speed, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
    assert speed.max()*3.6<=50.+1.e-5 and abs(speed[0])+abs(speed[-1])<1.e-7
    assert np.allclose(poses[[0,-1]], np.c_[xy, fw][[0,-1]], atol=1.e-6, rtol=0.)
    yard_check(poses)
    hints, error, count, length, size = navigation(xy, poses)
    stops = [('field', (xy[0], fw[0])), ('garage', (xy[-1], fw[-1]))]
    plots = survey(args.data, world, stops, *size)
    _, gap, wheel = checks(args.data, world, args.ground, poses)
    mat = surface(args.data, world, poses, wheel)
    assert gap.min()>1.7 and np.array_equal(mat[0], [63,78,63,78]) and (mat[-1]==78).all()
    # Грунт только на развороте у «Сосен» и на въезде к боксам.
    off = poses[(mat!=63).any(axis=1), :2]
    assert np.all((np.linalg.norm(off-xy[0], axis=1)<32.) | (np.linalg.norm(off-xy[-1], axis=1)<46.))
    rows, arrows = [], []
    for hz in (30, 60, 120):
        ids = np.r_[np.arange(0, len(t)-1, 120//hz), len(t)-1]
        assert np.diff(t[ids]).max()<1./hz+1.e-7 and abs(np.diff(alpha[ids])).max()<.7/hz
        p = poses[ids, :2]
        step = np.linalg.norm(np.diff(p, axis=0), axis=1)
        assert 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        h = hints[ids]
        visible = h[:, 3].astype(bool)
        assert np.count_nonzero(np.diff(visible))==1 and not visible[-1]
        delta = np.diff(h[:, 2])
        turn = abs(np.diff(h[visible, 5]))
        assert delta.max()<0. and delta.min()>-15./hz and turn.max()<1.25/hz
        arrows.append([hz, count, len(ids), *np.round([length, error[ids].max(), np.degrees(turn.max())], 6)])
        heights_mm = 1000.*abs(np.diff(wheel[ids], axis=0)).max(axis=0)
        assert heights_mm.max()<50., (hz, heights_mm, p[abs(np.diff(wheel[ids], axis=0)).max(1).argmax()])
        counts = [int((mat[ids]==mi).sum()) for mi in (63,75,78)]
        assert sum(counts)==4*len(ids)
        rows.append([hz, len(xy), len(ids), 4*len(ids), *counts, *np.round([s[-1], t[-1], step.max(),
                     gap[ids].min(), *heights_mm], 6)])
    args.out.mkdir(parents=True, exist_ok=True)
    table(args.out/'midnight-site.csv', 'area x_m y_m z_m forward_x forward_y lane_gap_m parallel_gap_m', plots)
    table(args.out/'midnight-road.csv', 'hz nodes frames contacts mi63 mi75 mi78 total_m moving_s '
          'max_step_m house_gap_m fl_mm fr_mm rl_mm rr_mm', rows)
    table(args.out/'midnight-guide.csv', 'hz markers frames map_m map_error_m arrow_step_deg', arrows)
    for name in ('midnight-site.csv', 'midnight-road.csv', 'midnight-guide.csv'):
        print((args.out/name).read_text(), end='')


if __name__=='__main__':
    main()
