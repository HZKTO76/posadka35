"""№66 «Старые счёты». Путь от моста до бокса Антона и указатель HUD.
Из unreal/ после RestoreData. Python, NumPy, SciPy, Pillow и C++20.
  python3 -B Tests/ScoreRoad.py Content/PosadkaData Saved/Score [--ground Saved/TrafficGround]
Статические P35M и штатная Читырка. Без UE, живого трафика, подвески, поведения
водителя и времени перекладки руля на стоянке.
Метры и радианы UE. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import path
from BoxRoute import contacts
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import distance
from GateRoute import table
from HeirRoad import PARK
from ShrubSearch import heights
from SoundcheckRoad import guide
from StationRoad import HUBS, project
from TrafficEndSurface import paving
from WindowRoad import markers, sample


def departure(road):
    # Ориентация прибытия №65. Ведём заднюю ось двумя дугами одного
    # радиуса с полной остановкой перед сменой передачи и стороны руля.
    assert np.array_equal(road[-3], PARK) and road[3,1]==road[4,1]
    f = unit(road[-3]-road[-4])
    rear = PARK+HUBS[2,0]*f
    r = 4.5
    yaw = np.arctan2(*f[::-1])
    # После второй дуги смотрим вдоль +X. Вычисляем угол на стыке
    # так, чтобы Y задней оси совпал с прямой между узлами 4 и 3.
    change = -np.arccos(((road[3,1]-rear[1])/r+f[0]+1.)*.5)
    assert yaw<change<0.
    yield rear, f
    for a, b, radius in [(yaw,change,-r),(change,0.,r)]:
        for angle in np.linspace(a,b,1+int(np.ceil((b-a)*r/.25)))[1:]:
            axis = np.array([np.cos(angle),np.sin(angle)])
            p = rear+radius*right(f-axis)
            yield p, axis
        rear, f = p, axis
    assert abs(rear[1]-road[3,1])<1.e-7 and rear[0]<road[4,0]
    return rear


def route(roads):
    rear = yield from departure(roads[76])
    # Ленинградская, Октябрьская площадь, Калинина, Ленина и Каменная.
    # Общие узлы проверяет chain. Избегаем проезда №14 вдоль зданий.
    line = chain(roads,[-76,-77,-78,-79,-90,-88,-93,-61,-52])
    assert np.array_equal(line[5],roads[76][3]) and np.array_equal(line[16],roads[60][0])
    line[16] += [1.1,1.4]  # скругление у Калинина из №50
    # На оси Ленинградской у X=-824,6 м под колесом перепад >6 см.
    f = unit(line[8]-line[7])
    curb = 1.1*right(f)
    # На Каменной идём по правой стороне до съезда в карман №49.
    street = roads[52]
    line[-5:-1] += 2.12*right(unit(street[1]-street[4]))
    line[-7:-5] += 2.35*right(unit(street[5]-street[6]))
    _, end, _, _ = guide(street)
    g = unit(street[0]-street[1])
    yield from drive([rear,*line[5:8],line[7]+35.*f+curb,line[8]-35.*f+curb,
                      *line[8:-1],end-9.*g,end+HUBS[2,0]*g])


def surface(data, world, poses, levels):
    # Для каждого пятна контакта различаем верхний материал P35M.
    # Высоты всех трёх слоёв сверяем с замером DawnRoad в том же кадре.
    spans = [slice(i,i+380) for i in range(0,len(poses),380)]
    layers = paving(world,[(poses[k,:2],None) for k in spans],[data/'meshes'])
    pts = contacts(poses[:,:2],poses[:,2:])
    materials = np.array([63,75,78])
    labels = np.empty(levels.shape,dtype=int)
    for k, group in zip(spans,layers):
        xy = pts[k].reshape(-1,2)
        z = []
        for number in materials:
            faces = [tri for mi,tri in group if mi==number]
            z.append(heights(np.array(faces),xy) if faces else np.full(len(xy),-np.inf))
        assert np.allclose(np.max(z,axis=0),levels[k].ravel(),rtol=0.,atol=1.e-6)
        labels[k] = materials[np.argmax(z,axis=0)].reshape(-1,4)
    return labels


def navigation(poses, target, n, switch, frame):
    # Сверяем обе перегрузки HUD с независимой проекцией фактических
    # положений Читырки. Возле смены передачи нужны доли миллиметра.
    source = r"""
#include "PosadkaScoreGuide.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace PosadkaScore;
    static_assert(Venue.X==PosadkaSoundcheck::Road::Ready.X && Venue.Y==PosadkaSoundcheck::Road::Ready.Y);
    static_assert(Radius==PosadkaContract::Radius && Radius==3.5);
    static_assert(Route[0].X==PosadkaHeir::Venue.X && Route[0].Y==PosadkaHeir::Venue.Y);
    const auto Off=Guide(0.,0.);
    assert(!Off.OnRoute && !Off.Reverse && Off.Ahead.X==Venue.X && Off.Ahead.Y==Venue.Y);
    assert(Guide(Shift.X,Shift.Y).OnRoute && !Guide(Shift.X,Shift.Y).Reverse);
    for (const Point D : {Point{1.,0.},Point{0.,1.},Point{-1.,0.},Point{0.,-1.}})
    {
        // Машина уже смотрит к выезду. Проверяем и края стоянки №65.
        const double X=Route[0].X+D.X*(PosadkaHeir::Radius-.01);
        const double Y=Route[0].Y+D.Y*(PosadkaHeir::Radius-.01);
        assert(Guide(X,Y,-.388,-.922).Reverse);
        assert(!Guide(X,Y,0.,1.).Reverse && !Guide(X,Y,1.,0.).Reverse);
        // Въехали к Антону, проехали мимо и вернулись с другой стороны.
        for (double R : {Radius+.01,Radius-.01,0.,-Radius-.01,-Radius+.01})
        {
            const double U=Venue.X+D.X*R,V=Venue.Y+D.Y*R;
            const auto H=Guide(U,V,D.X,D.Y);
            assert((Distance(U,V)<=Radius)==(std::abs(R)<=Radius));
            assert(!H.Reverse && H.BackMetres==0. && H.OnRoute==(std::abs(R)>Radius));
            assert(std::hypot(H.Ahead.X-Venue.X,H.Ahead.Y-Venue.Y)<1.e-6);
        }
    }
    for (const auto& P:Route) std::printf("%.10f %.10f\n",P.X,P.Y);
    double X,Y,F,G;
    while (std::scanf("%lf%lf%lf%lf",&X,&Y,&F,&G)==4)
    {
        const auto H=Guide(X,Y,F,G);
        std::printf("%.10f %.10f %.10f %d %d %.10f %.10f %d\n",
                    H.Ahead.X,H.Ahead.Y,H.Metres,int(H.OnRoute),int(H.Reverse),H.BackMetres,
                    Distance(X,Y),int(Guide(X,Y).Reverse));
    }
}
"""
    with TemporaryDirectory() as tmp:
        binary = Path(tmp)/'ScoreGuide'
        subprocess.run([os.environ.get('CXX','c++'),'-O2','-pipe','-std=c++20','-I',HEADER.parent,
                        '-x','c++','-','-o',binary],input=source,text=True,check=True)
        feed = ''.join('%.11f %.11f %.11f %.11f\n'%tuple(row) for row in poses)
        lines = subprocess.check_output([binary],input=feed,text=True).splitlines()
    line = np.array([row.split() for row in lines[:-len(poses)]],dtype=float)
    h = np.array([row.split() for row in lines[-len(poses):]],dtype=float)
    assert h.shape==(len(poses),8) and np.isfinite(h).all()
    assert np.allclose(line[[0,-1]],[PARK,target[:2]],rtol=0.,atol=1.e-6)
    arc = distance(line)
    error, along = np.array([project(line,p) for p in poses[:,:2]]).T
    assert np.diff(arc).min()>0. and error.max()<.1
    direct = np.linalg.norm(poses[:,:2]-target[:2],axis=1)
    visible = direct>target[2]
    assert np.all(h[:,3]==visible) and abs(h[:,6]-direct).max()<1.e-6
    lead = along+np.clip(.3*direct,target[2],8.)
    aim = np.column_stack([np.interp(lead,arc,axis) for axis in line.T])
    aim[~visible] = target[:2]
    remaining = np.where(visible,arc[-1]-along+error,direct)
    assert abs(h[:,:2]-aim).max()<1.e-5 and abs(h[:,2]-remaining).max()<1.e-5
    reverse = np.r_[np.arange(n)<switch,np.arange(len(poses)-n)<frame]
    assert np.all(h[:,4]==reverse) and np.all(h[:,7]==reverse)
    assert abs(h[:,5]-np.where(reverse,remaining-remaining[switch],0.)).max()<1.e-5
    assert abs(h[0,5]-5.37)<.005
    return h, error, len(line), arc[-1]


def arrow(hz, poses, hints, error, count, length):
    go, = np.flatnonzero(np.diff(hints[:,4]))+1
    assert hints[0,4] and not hints[go,4]
    delta = np.diff(hints[:,2])
    assert delta.max()<0. and delta.min()>-15./hz
    visible = hints[:,3].astype(bool)
    d = hints[visible,:2]-poses[visible,:2]
    f = poses[visible,2:]
    dot = (d*f).sum(axis=1)
    angle = np.arctan2(f[:,0]*d[:,1]-f[:,1]*d[:,0],dot)
    turn = abs(np.diff(np.unwrap(angle)))
    shift = np.degrees(turn[go-1:go+1].max())
    assert dot[0]<0. and (dot[go:]>0.).all() and turn.max()<1./hz and shift<.05
    return [hz,count,len(poses),go,*np.round([hints[0,5],length,error.max(),np.degrees(turn.max()),shift],6)]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    cli.add_argument('--ground',type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    car = world['vehicles'][3]
    assert car['body']=='torp' and 'localOverride' not in car
    target, _ = markers()  # из скомпилированного PosadkaContract::Venue
    xy, fw, s, yaw, radius, rear, gear = path(route([np.array(r)*.01 for r in world['roads']]))
    assert np.allclose(xy[[0,-1]],[PARK,target[:2]],atol=1.e-6,rtol=0.)
    assert abs(radius).min()>=4.5-1.e-7 and np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    switch, = np.flatnonzero(np.diff(gear))+1
    assert (gear[:switch]==-1.).all() and (gear[switch:]==1.).all()
    # На каждой передаче строим свою сетку времени от нуля до полной
    # остановки. На заднем ходу знак радиуса меняется относительно дуги пути.
    trips = []
    for a,b in [(0,switch),(switch,len(s)-1)]:
        k = slice(a,b+1)
        t,v,alpha,poses = sample(rear[k],fw[k],s[k]-s[a],yaw[k],radius[a:b]*gear[a:b],gear[a:b])
        assert np.allclose(poses[[0,-1],:2],xy[[a,b]],atol=1.e-6,rtol=0.)
        assert abs(v[0])+abs(v[-1])<1.e-7 and v[1:-1].min()>0.
        assert v.max()*3.6<=(6. if not a else 50.)+1.e-6
        trips.append((t,v,alpha,poses))
    n = len(xy)
    all_poses = np.vstack([np.c_[xy,fw],trips[0][-1],trips[1][-1][1:]])
    hints, error, count, length = navigation(all_poses,target,n,switch,len(trips[0][0])-1)
    tilt,gap,wheel = checks(args.data,world,args.ground,all_poses)
    mat = surface(args.data,world,all_poses,wheel)
    node_step = abs(np.diff(wheel[:n],axis=0)).max()
    assert gap.min()>3. and node_step<.05
    # Съезд на грунт только у самого бокса.
    off = (mat!=63).any(axis=1)
    assert np.linalg.norm(all_poses[off,:2]-target[:2],axis=1).max()<21. and (mat[-1]==78).all()
    first = np.flatnonzero(off[:n])[0]
    stops = [[name,*np.round([*xy[i],yaw[i],s[i],tilt[i,0],gap[i]],6)]
             for name,i in [('park',0),('shift',switch),('edge',first),('anton',n-1)]]
    rows, arrows = [], []
    for hz in (30,60,120):
        ids = []
        offset = n
        for t,v,alpha,poses in trips:
            k = np.r_[np.arange(0,len(t)-1,120//hz),len(t)-1]
            assert np.diff(t[k]).max()<1./hz+1.e-7 and abs(np.diff(alpha[k])).max()<.7/hz
            ids.extend(offset+k[:-1])
            offset += len(t)-1
        ids.append(offset)
        arrows.append(arrow(hz,all_poses[ids],hints[ids],error[ids],count,length))
        p = all_poses[ids,:2]
        step = np.linalg.norm(np.diff(p,axis=0),axis=1)
        assert 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        inside = np.linalg.norm(p-target[:2],axis=1)<=target[2]
        assert np.count_nonzero(np.diff(inside))==1 and inside[-1]
        heights_mm = 1000.*abs(np.diff(wheel[ids],axis=0)).max(axis=0)
        assert heights_mm.max()<50., (hz,heights_mm)
        counts = [int((mat[ids]==mi).sum()) for mi in (63,75,78)]
        assert sum(counts)==4*len(ids)
        rows.append([hz,n,len(ids),4*len(ids),*counts,*np.round([s[-1],s[switch],
                     sum(t[-1] for t,_,_,_ in trips),step.max(),gap[ids].min(),node_step*1000.,*heights_mm],6)])
    args.out.mkdir(parents=True,exist_ok=True)
    table(args.out/'score-stops.csv','point x_m y_m yaw_rad arc_m z_m house_gap_m',stops)
    table(args.out/'score-road.csv','hz nodes frames contacts mi63 mi75 mi78 total_m reverse_m moving_s '
          'max_step_m house_gap_m node_mm fl_mm fr_mm rl_mm rr_mm',rows)
    table(args.out/'score-guide.csv','hz markers frames shift_frame back_m map_m map_error_m '
          'arrow_step_deg shift_step_deg',arrows)
    for name in ('score-stops.csv','score-road.csv','score-guide.csv'):
        print((args.out/name).read_text(),end='')


if __name__=='__main__':
    main()
