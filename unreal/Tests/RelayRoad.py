"""№71. Из боксов БПАН к проходной «Сосен». Из unreal/ после RestoreData.
  python3 -B Tests/RelayRoad.py Content/PosadkaData Saved/Relay [--ground Saved/TrafficGround]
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
from AirliftRoad import survey
from BankYardRoad import path, playback
from BoxRoute import course
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DitchRoute import distance
from GateRoute import table, turn
from MeetRoad import map_nodes
from ScoreRoad import surface
from StationRoad import HUBS, project


def journey(roads):
    # От той же позы, что в конце №70. По соседнему ряду, мимо насыпей №10.
    yard, fw, _ = course()
    rear = yard[-1]+HUBS[2, 0]*fw[-1]
    edge = np.array([30.5, rear[1]])
    yield from drive([rear, edge])
    out = yield from turn(edge, fw[-1], -8.4)
    main = roads[150][::-1]
    axis = unit(main[-1]-main[-2])
    # Перестроение с оси на обочину. Финиш задней оси как в №69.
    entry = main[-1]-94.*axis
    end = main[-1]+(HUBS[2, 0]-53.)*axis+3.91*right(axis)
    yield from drive([out, out+[6., 0.], *main[:-1], entry, end-14.*axis, end])


def navigation(xy, poses):
    # Сверяем реальную стрелку UE с проекцией центра машины и курсом кузова.
    source = r"""
#include "PosadkaRelayGuide.h"
#include "PosadkaMidnightGuide.h"
#include "PosadkaLineup.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace PosadkaRelay;
    static_assert(Route[0].X==PosadkaMidnight::Venue.X && Route[0].Y==PosadkaMidnight::Venue.Y);
    static_assert(Venue.X==PosadkaAirlift::Field.X && Venue.Y==PosadkaAirlift::Field.Y && Radius==2.2);
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",Car.TrafficLength,Car.TrafficWidth);
    for (const auto& P:Route) std::printf("%.9f %.9f\n",P.X,P.Y);
    for (const Point D:{Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        const auto Start=Guide(Route[0].X+2.19*D.X,Route[0].Y+2.19*D.Y,-1.,0.);
        assert(Start.OnRoute && Start.Ahead.X<Route[0].X && std::abs(Start.Angle)<1.4);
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
        binary = Path(tmp)/'RelayGuide'
        subprocess.run([os.environ.get('CXX', 'c++'), '-O1', '-pipe', '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        def read(frames):
            feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in frames)
            lines = subprocess.check_output([binary], input=feed, text=True).splitlines()
            head = np.array([row.split() for row in lines[:-len(frames)]], dtype=float)
            body = np.array([row.split() for row in lines[-len(frames):]], dtype=float)
            return head[0], head[1:], body

        size, line, hint = read(poses)
        # При смещении от центра парковки в №70 стрелка ведёт
        # в тот же гаражный ряд, не перескакивая к выезду.
        first = poses[:500]
        for shift in (-1.2, 1.2):
            trial = first.copy()
            trial[:, :2] += shift*right(trial[:, 2:])
            _, _, lateral = read(trial)
            assert lateral[:, 3].all() and abs(lateral[:, 5]).max()<np.pi*.5
            assert abs(np.diff(lateral[:, 2])).max()<.8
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
    assert np.all(gear==1.) and abs(radius).min()>=4.2-1.e-7
    assert np.diff(s).max()<.27 and abs(np.diff(yaw)).max()<.06
    t, speed, alpha, poses = playback('Approach', xy, fw, s, yaw, radius, rear, gear)
    assert speed.max()*3.6<=50.+1.e-5 and abs(speed[0])+abs(speed[-1])<1.e-7
    assert np.allclose(poses[[0,-1]], np.c_[xy, fw][[0,-1]], atol=1.e-6, rtol=0.)
    assert np.allclose(fw[[0,-1]], [[-1.,0.],unit(roads[150][0]-roads[150][1])])
    hints, error, count, length, size = navigation(xy, poses)
    stops = [('garage', (xy[0], fw[0])), ('field', (xy[-1], fw[-1]))]
    plots = survey(args.data, world, stops, *size)
    _, gap, wheel = checks(args.data, world, args.ground, poses)
    mat = surface(args.data, world, poses, wheel)
    assert gap.min()>1.7 and np.array_equal(mat[-1], [63,78,63,78]) and (mat[0]==78).all()
    # Грунт только в гаражном дворе и на парковке аэродрома.
    off = poses[(mat!=63).any(axis=1), :2]
    assert np.all((np.linalg.norm(off-xy[0], axis=1)<22.) | (np.linalg.norm(off-xy[-1], axis=1)<22.))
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
    table(args.out/'relay-site.csv', 'area x_m y_m z_m forward_x forward_y lane_gap_m parallel_gap_m', plots)
    table(args.out/'relay-road.csv', 'hz nodes frames contacts mi63 mi75 mi78 total_m moving_s '
          'max_step_m house_gap_m fl_mm fr_mm rl_mm rr_mm', rows)
    table(args.out/'relay-guide.csv', 'hz markers frames map_m map_error_m arrow_step_deg', arrows)
    for name in ('relay-site.csv', 'relay-road.csv', 'relay-guide.csv'):
        print((args.out/name).read_text(), end='')


if __name__=='__main__':
    main()
