"""№69 «Без посадочного». ДК → автобаза на Энергетиков → въезд на аэродром «Сосны».
  python3 -B Tests/AirliftRoad.py Content/PosadkaData Saved/Airlift [--ground Saved/TrafficGround]
Статические P35M и кинематика Читырки в метрах UE, без живого трафика и подвески.
Места игровые. Дороги проекта © участники OpenStreetMap, ODbL 1.0.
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
from FreightRoute import bypass
from GateRoute import table
from MeetRoad import map_nodes
from RiverRoute import clear, height
from ScoreRoad import surface
from StationRoad import HUBS, project, triangles
from WestRoute import around
from WindowRoad import sample


def journey(roads, dk):
    # У того же края Энергетиков и с тем же курсом, что в №68.
    main = chain(roads, [-20, -21, -22, -23, -150])
    f, g = unit(main[2]-main[1]), unit(main[5]-main[4])
    studio = snap(dk, *roads[20][:2])-3.96*right(f)-9.*f
    start = studio+HUBS[2, 0]*f
    yard = main[4]+50.*g+3.96*right(g)
    rear = yard+HUBS[2, 0]*g

    def park(line, dest, axis, side):
        # Плавный заезд на обочину. Доворот перед остановкой в базе
        # выносит правое колесо за кромку асфальта и дёргает стрелку HUD.
        entry = dest-41.*axis-side*right(axis)
        end = dest+HUBS[2, 0]*axis
        yield from drive([*line, entry])
        b, c = entry+14.*axis, end-14.*axis
        for t in np.linspace(0., 1., 210)[1:]:
            u = 1.-t
            pos = u**3*entry+3.*u*u*t*b+3.*u*t*t*c+t**3*end
            tangent = u*u*(b-entry)+2.*u*t*(c-b)+t*t*(end-c)
            yield pos, unit(tangent)

    first = [start, start+7.*f, start+31.*f+3.96*right(f), *main[2:5]]
    yield park(bypass(first, "R"), yard, g, 3.96)
    # Из той же позы на полосу. Стыки у гаража объезжаем как в №52.
    line = [rear, rear+4.*g]
    a, b = main[4:6]
    for y, shift in [(-1371., 1.04), (-1390., 1.04), (-1413., 0.)]:
        line.append(a+(b-a)*((y-a[1])/(b[1]-a[1]))-[shift, 0.])
    h = unit(main[-1]-main[-2])
    field = main[-1]-53.*h+3.91*right(h)
    yield park([*line, *main[5:-1]], field, h, 3.91)


def navigation(aboard, xy, poses):
    # Сверяем активный этап в скомпилированном указателе с проекцией
    # по фактической кинематике, включая оба порога прибытия.
    source = r"""
#include "PosadkaAirliftGuide.h"
#include "PosadkaLeftGuide.h"
#include "PosadkaLineup.h"
#include <cassert>
#include <cstdio>
#include <iterator>
int main(int argc,char**)
{
    using namespace PosadkaAirlift;
    static_assert(RouteYard[0].X==PosadkaLeft::Venue.X && RouteYard[0].Y==PosadkaLeft::Venue.Y);
    constexpr auto Last=RouteYard[std::size(RouteYard)-1];
    static_assert(Last.X==RouteField[0].X && Last.Y==RouteField[0].Y && Radius==2.2);
    const bool Aboard=argc>1;
    const auto Goal=Aboard ? Field:Yard;
    constexpr auto Car=PosadkaLineup::Layout(PosadkaLineup::Torp);
    std::printf("%.9f %.9f\n",Car.TrafficLength,Car.TrafficWidth);
    const std::span<const Point> Path=Aboard ? std::span<const Point>(RouteField):std::span<const Point>(RouteYard);
    for (const auto& P:Path) std::printf("%.9f %.9f\n",P.X,P.Y);
    for (const Point D:{Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        const auto Start=Guide(Aboard,Path[0].X+2.19*D.X,Path[0].Y+2.19*D.Y);
        assert(Start.OnRoute && Start.Ahead.Y<Path[0].Y);
        for (double R:{Radius+.01,Radius-.01,0.})
        {
            const double X=Goal.X+D.X*R,Y=Goal.Y+D.Y*R;
            assert((Distance(Aboard,X,Y)<=Radius)==(R<=Radius));
            const auto H=Guide(Aboard,X,Y,D.X,D.Y);
            assert(H.OnRoute==(R>Radius));
            assert(std::hypot(H.Ahead.X-Goal.X,H.Ahead.Y-Goal.Y)<=std::max(0.,R-Radius)+1.e-6);
        }
    }
    assert(!Guide(Aboard,0.,0.).OnRoute && Guide(Aboard,0.,0.).Ahead.X==Goal.X);
    double X,Y,F,G;
    while (std::scanf("%lf%lf%lf%lf",&X,&Y,&F,&G)==4)
    {
        const auto H=Guide(Aboard,X,Y,F,G);
        std::printf("%.10f %.10f %.10f %d %.10f\n",
                    H.Ahead.X,H.Ahead.Y,H.Metres,int(H.OnRoute),Distance(Aboard,X,Y));
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'AirliftGuide'
        subprocess.run([os.environ.get('CXX', 'c++'), '-O1', '-pipe', '-std=c++20', '-I', HEADER.parent,
                        '-x', 'c++', '-', '-o', binary], input=source, text=True, check=True)
        feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in poses)
        lines = subprocess.check_output([binary, 'ride'] if aboard else [binary], input=feed, text=True).splitlines()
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



def survey(data, world, positions, length, width):
    traffic = list(lanes(data/'runtime/traffic.bin'))
    rows = []
    for name, (p, f) in positions:
        # На окраине у нескольких тайлов нет слоя декора. WestRoute.around
        # учитывает меши и деревья в том числе на таких тайлах.
        tiles = [tile for tile in world['tiles'] if tile['mesh'] and
                 np.linalg.norm(np.array(tile['center'][:2])*.01-p)<350.]
        faces, _ = triangles(data/'meshes', tiles, np.array([p-5., p+5.]))
        terrain = np.array([tri for _, tri in faces])
        z = height(terrain, p)
        gap = min(project(line, p)[0] for line in traffic)
        assert gap>2.07, gap
        corners = [p+a*length*f+b*width*right(f) for a in (-1,1) for b in (-1,1)]
        margin = min(project(line, q)[0] for line in traffic for q in corners)-.95
        assert margin>.12, margin
        # Правое кресло, проход рядом с машиной на остановках Бпанчика.
        walk = [] if name=='studio' else [p+d*right(f) for d in np.linspace(1.45, 2.35, 10)]
        feet = [height(terrain, q) for q in walk]
        if walk:
            assert abs(np.diff(feet)).max()<.10
        for scene, _ in around(data, tiles, p[None]):
            clear(scene, p, f, z, (2.25, 1.11, 1.15))
            for q, h in zip(walk, feet):
                clear(scene, q, f, h, (.34, .34, .95))
        rows.append([name, *np.round([*p, z, *f, gap, margin], 6)])
    return rows


def run(aboard, data, world, binary, route, rows, arrows):
    leg = "field" if aboard else "yard"
    xy, fw, s, yaw, radius, rear, gear = path(route)
    assert np.all(gear==1.) and abs(radius).min()>=4.5-1.e-7
    assert np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    t, speed, alpha, poses = sample(rear, fw, s, yaw, radius, gear)
    assert speed.max()*3.6<=50.+1.e-5 and abs(speed[0])+abs(speed[-1])<1.e-7
    assert np.allclose(poses[[0,-1], :2], xy[[0,-1]], atol=1.e-6, rtol=0.)
    hints, error, count, length, size = navigation(aboard, xy, poses)
    tilt, gap, wheel = checks(data, world, binary, poses)
    mat = surface(data, world, poses, wheel)

    assert gap.min()>1.7 and (mat[0]==63).all()
    off = (mat!=63).any(axis=1)
    if aboard:
        assert np.array_equal(mat[-1], [63, 78, 63, 78])
        assert np.all(np.linalg.norm(poses[off, :2]-xy[-1], axis=1)<15.)
    else:
        assert not off.any()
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
        # Указатель выключен внутри кармана. В последнем кадре точка
        # пути округлена до мкм, машина может перейти её на долю мкм.
        assert (delta[visible[:-1]]<0.).all() and delta.max()<1.e-6
        assert delta.min()>-15./hz and dot.min()>0. and turn.max()<1./hz
        arrows.append([leg, hz, count, len(ids), *np.round([length, error[ids].max(), np.degrees(turn.max())], 6)])
        heights_mm = 1000.*abs(np.diff(wheel[ids], axis=0)).max(axis=0)
        assert heights_mm.max()<50., (hz, heights_mm, p[abs(np.diff(wheel[ids], axis=0)).max(1).argmax()])
        counts = [int((mat[ids]==mi).sum()) for mi in (63,75,78)]
        assert sum(counts)==4*len(ids)
        rows.append([leg, hz, len(xy), len(ids), 4*len(ids), *counts, *np.round([s[-1], t[-1], step.max(),
                     gap[ids].min(), *heights_mm], 6)])

    return (xy[0], fw[0]), (xy[-1], fw[-1]), size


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

    rows, arrows = [], []
    first, second = journey(roads, dk)
    studio, stop, size = run(False, args.data, world, args.ground, first, rows, arrows)
    start, field, _ = run(True, args.data, world, args.ground, second, rows, arrows)
    assert np.allclose(stop, start, atol=1.e-9, rtol=0.)
    plots = survey(args.data, world, [('studio', studio), ('yard', stop), ('field', field)], *size)
    args.out.mkdir(parents=True, exist_ok=True)
    table(args.out/'airlift-site.csv', 'area x_m y_m z_m forward_x forward_y lane_gap_m parallel_gap_m', plots)
    table(args.out/'airlift-road.csv', 'leg hz nodes frames contacts mi63 mi75 mi78 total_m moving_s '
          'max_step_m house_gap_m fl_mm fr_mm rl_mm rr_mm', rows)
    table(args.out/'airlift-guide.csv', 'leg hz markers frames map_m map_error_m arrow_step_deg', arrows)
    for name in ('airlift-site.csv', 'airlift-road.csv', 'airlift-guide.csv'):
        print((args.out/name).read_text(), end='')


if __name__=='__main__':
    main()
