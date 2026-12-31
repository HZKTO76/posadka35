"""№65 «Наследник». ДК → Ленинградская → пешком к Кубене, метры и радианы UE.
Из unreal/ после RestoreData. Python, NumPy, SciPy, Pillow и C++20.
  python3 -B Tests/HeirRoad.py Content/PosadkaData Saved/Heir
Можно передать --ground Saved/TrafficGround --flora Saved/Flora.
Геометрия P35M, поле P35F и кинематическая проба, без движущегося трафика и ветра.
Дороги © участники OpenStreetMap, ODbL 1.0. Встреча вымышленная.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from scipy.spatial import cKDTree

from BankYardRoad import path
from BoxRoute import contacts
from CafeRoute import drive, right, unit
from DawnRoad import checks
from DitchRoute import clear_box, distance, lanes
from GateRoute import table
from RiverRoute import clear, journey, site
from ShrubSearch import heights
from StationRoad import HUBS, project, visible
from StationSash import read
from TrafficEndSurface import paving, support
from WindowRoad import sample


PARK = np.array([-1045.6, -390.3])
ROMA = np.array([-1064., -399.])


def helper(exe, name, folder):
    if exe is not None:
        return exe.resolve()
    binary = folder/name
    subprocess.run([os.environ.get('CXX', 'c++'), '-O2', '-std=c++20', '-pipe',
                    Path('Tests')/(name+'.cpp'), '-o', binary], check=True)
    return binary


def route(world):
    roads = [np.array(line)*.01 for line in world['roads']]
    poi = {p['id']: np.array(p['position'][:2])*.01 for p in world['poi']}
    center, front, _, _ = journey(roads, poi)
    rear = center + HUBS[2, 0]*front
    # От стоянки №15 продолжаем тем же курсом. Последние два отрезка
    # оси №76 заходят под подъём на мост MI76. Оставляем машину раньше.
    road = roads[76]
    assert np.allclose(road[-3], PARK, rtol=0., atol=1.e-6)
    finish = PARK + HUBS[2, 0]*unit(road[-3]-road[-4])
    nodes = [rear[-1], *road[2:-3], finish]
    return path([*zip(rear, front), *drive(nodes)]), center[-1]


def playback(rear, fw, s, yaw, radius, gear):
    # У шва на X = −315 м быстрый проезд даёт на 30 Гц перепад под
    # правым колесом свыше 6 см за кадр. На этом проезде ограничиваем
    # скорость до 22 км/ч с теми же границами разгона и торможения.
    t, v, a, poses = sample(rear, fw, s, yaw, radius, gear)
    baseline = (t, v.copy(), a, poses)
    ds = np.diff(t)*(v[1:]+v[:-1])*.5
    slow = (poses[:,0]>=-321.) & (poses[:,0]<=-310.)
    v[slow] = np.minimum(v[slow],22./3.6)
    u = v*v
    for i in range(len(ds)-1,-1,-1):
        u[i] = min(u[i],u[i+1]+5.6*ds[i])
    for i,d in enumerate(ds):
        u[i+1] = min(u[i+1],u[i]+3.2*d)
    v = np.sqrt(u)
    clock = np.r_[0., np.cumsum(2.*ds/(v[1:]+v[:-1]))]
    ts = np.r_[np.arange(0.,clock[-1],1./120),clock[-1]]
    ang = np.interp(ts,clock,a)
    xy = np.column_stack([np.interp(ts,clock,p) for p in poses[:,:2].T])
    return ts, np.interp(ts,clock,v), ang, np.c_[xy,np.cos(ang),np.sin(ang)], baseline


def guide(folder, path_xy, walk, passes, out):
    # Вызываем ту же стрелку, которая идёт в HUD. Сверяем её положение
    # и расстояние по маршруту с независимой проекцией на ломаную карты.
    source = r"""
#include "PosadkaHeirGuide.h"
#include <cstdio>
int main()
{
    using namespace PosadkaHeir;
    static_assert(Radius==2.2);
    std::printf("%.8f %.8f\n",Meet.X,Meet.Y);
    for (const auto& P:Route) std::printf("%.8f %.8f\n",P.X,P.Y);
    double X,Y;
    while (std::scanf("%lf%lf",&X,&Y)==2)
    {
        const auto H=Guide(X,Y);
        std::printf("%.8f %.8f %.8f %d %.8f %.8f\n",H.Ahead.X,H.Ahead.Y,H.Metres,
                    int(H.OnRoute),Distance(X,Y),Foot(X,Y));
    }
}
"""
    binary = folder/'HeirGuide'
    subprocess.run([os.environ.get('CXX','c++'),'-O2','-std=c++20','-pipe','-ISource/Posadka35',
                    '-x','c++','-','-o',binary],input=source,text=True,check=True)
    xy = np.vstack([path_xy,*(p[:,:2] for _,p in passes),walk])
    feed = ''.join(f'{x:.8f} {y:.8f}\n' for x,y in xy)
    lines = subprocess.check_output([binary],input=feed,text=True).splitlines()
    points = np.array([row.split() for row in lines[:-len(xy)]],dtype=float)
    line = points[1:]
    assert np.allclose(points[[0,1,-1]],[ROMA,path_xy[0],PARK],atol=1.e-6,rtol=0.)
    hints = np.array([row.split() for row in lines[-len(xy):]],dtype=float)
    assert hints.shape==(len(xy),6) and np.isfinite(hints).all()
    direct = np.linalg.norm(xy-PARK,axis=1)
    foot = np.linalg.norm(xy-ROMA,axis=1)
    assert np.max(abs(hints[:,4]-direct))<1.e-6 and np.max(abs(hints[:,5]-foot))<1.e-6
    assert np.all(np.diff(foot[-len(walk):])<0.) and foot[-1]<1.e-6

    n = len(xy)-len(walk)
    arc = distance(line)
    error, along = np.array([project(line,p) for p in xy[:n]]).T
    assert np.diff(arc).min()>0. and error.max()<.1
    visible = direct[:n]>2.2
    assert np.all(hints[:n,3]==visible)
    target = np.minimum(along+np.clip(.3*direct[:n],2.2,8.),arc[-1])
    aim = np.column_stack([np.interp(target,arc,axis) for axis in line.T])
    aim[~visible] = PARK
    remaining = np.where(visible,arc[-1]-along+error,direct[:n])
    assert np.max(abs(hints[:n,:2]-aim))<1.e-5 and np.max(abs(hints[:n,2]-remaining))<1.e-5
    rows, i = [], len(path_xy)
    for kind,poses in passes:
        delta = hints[i:i+len(poses),:2]-poses[:,:2]
        fw = poses[:,2:]
        dot = (delta*fw).sum(axis=1)
        angle = np.arctan2(delta[:,1]*fw[:,0]-delta[:,0]*fw[:,1],dot)
        for hz in (30,60,120):
            k = np.r_[np.arange(0,len(poses)-1,120//hz),len(poses)-1]
            mask = visible[i+k]
            assert mask[0] and not mask[-1] and np.count_nonzero(np.diff(mask))==1
            arrow = angle[k[mask]]
            turn = abs(np.diff(arrow)).max()
            assert (dot[k[mask]]>0.).all() and turn<1.1/hz
            rows.append([hz,kind,len(line),len(k),*np.round([arc[-1],error[i+k].max(),
                         np.degrees(abs(arrow).max()),np.degrees(turn)],6)])
        i += len(poses)
    table(out/'heir-guide.csv','hz pace markers frames map_m map_error_m arrow_deg arrow_step_deg',rows)


def ride(data, world, ground, out):
    (xy, fw, s, yaw, radius, rear, gear), old = route(world)
    split = np.argmin(np.linalg.norm(xy-old, axis=1))
    assert np.linalg.norm(xy[split]-old)<1.e-6
    assert np.all(gear==1.) and abs(radius).min()>=4.5-1.e-7
    assert np.diff(s).max()<.26 and abs(np.diff(yaw)).max()<.06
    times, speed, alpha, poses, baseline = playback(rear, fw, s, yaw, radius, gear)
    assert np.allclose(poses[[0,-1],:2], [[47.615984,-635.835536], PARK], atol=1.e-6, rtol=0.)
    assert abs(speed[0])+abs(speed[-1])<1.e-7 and speed[1:-1].min()>0.

    # TrafficGround проверяет опоры и стены. DawnRoad дополнительно проверяет
    # расширенный кузов (4,50 × 2,22 м), декор и растения из world.json.
    n = len(xy)
    base_t, base_speed, _, base_poses = baseline
    tilt, gap, wheel = checks(data, world, ground, np.vstack([np.c_[xy, fw], poses, base_poses]))
    # На продолжении №15 все четыре колеса остаются на асфальте MI63.
    tail = xy[split:]
    layers, = paving(world, [(tail, None)], [data/'meshes'])
    top = support(layers, contacts(tail, fw[split:]).reshape(-1,2))
    assert np.allclose(top, wheel[split:n], rtol=0., atol=1.e-5)
    delta = np.r_[0., abs(np.diff(wheel[:n], axis=0)).max(1)]
    assert delta.max()<.05 and gap.min()>5.
    rows, worst = [], []
    for hz in (30,60,120):
        # Сохраняем в отчёте и исходный быстрый проезд. Ограничение
        # скорости касается только второго теста, управление не меняется.
        for kind, t, v, path_xy, offset in (("normal",base_t,base_speed,base_poses,n+len(poses)),
                                            ("slower",times,speed,poses,n)):
            sample_k = np.r_[np.arange(0,len(t)-1,120//hz),len(t)-1]
            jump = np.diff(wheel[offset+sample_k],axis=0)
            index, tyre = np.unravel_index(np.argmax(abs(jump)),jump.shape)
            j = sample_k[index]
            worst.append([hz,kind,int(tyre),*np.round([*path_xy[j,:2],v[j]*3.6,
                                                      jump[index,tyre]*1000.],6)])
        k = np.r_[np.arange(0, len(times)-1, 120//hz), len(times)-1]
        step = np.linalg.norm(np.diff(poses[k,:2], axis=0), axis=1)
        turn = abs(np.diff(alpha[k]))
        dz = abs(np.diff(wheel[n+k], axis=0)).max()
        assert np.diff(times[k]).max()<=1./hz+1.e-7 and 0.<step.min()<=step.max()<50./(3.6*hz)+1.e-6
        assert turn.max()<.70/hz and dz<.05
        rows.append([hz,n,len(k),4*len(k),*np.round([s[-1],s[-1]-s[split],times[-1],
                     speed[k].max()*3.6,step.max(),turn.max(),gap[n+k].min(),delta.max()*1000.,dz*1000.],6)])
    table(out/'heir-speed.csv','hz pace tyre_index x_m y_m kph change_mm',worst)
    table(out/'heir-road.csv','hz path_nodes frames contacts total_m after_15_m moving_s max_kph '
          'max_step_m max_turn_rad house_gap_m node_mm wheel_mm',rows)
    table(out/'heir-path.csv','x_m y_m yaw_rad arc_m pitch_rad roll_rad wheel_step_mm house_gap_m',
          np.round(np.c_[xy,yaw,s,tilt[:n,1:],delta*1000.,gap[:n]],6))
    return fw[-1], xy, [('normal',base_poses),('slower',poses)]


def bank(data, world):
    # Уровень Кубены берём из плоскости MI167. Контур проходит там,
    # где эта плоскость пересекается с землёй MI78, см. RootWater.py.
    def mesh(index, layer, number):
        tile = world['tiles'][index]
        for mi, v, f in read(data/'meshes'/(tile[layer]+'.p35')):
            if mi==number:
                p = (np.frombuffer(v,'<f4').reshape(-1,9)[:,:3]+tile['center'])*.01
                yield p[np.frombuffer(f,'<u4').reshape(-1,3)]
    plane, = mesh(73, 'deco', 167)
    assert (plane[:,:,2]==-2.).all()
    soil, = mesh(65, 'mesh', 78)
    other = np.roll(soil, -1, axis=1)
    cut = (soil[:,:,2]<-2.)!=(other[:,:,2]<-2.)
    a, b = soil[cut], other[cut]
    p = a+(b-a)*((-2.-a[:,2])/(b[:,2]-a[:,2]))[:,None]
    lines = p[:,:2].reshape(-1,2,2)
    lo, hi = plane[:,:,:2].min((0,1)), plane[:,:,:2].max((0,1))
    lines = lines[((lines>=lo)&(lines<=hi)).all((1,2))]
    assert len(lines) and np.allclose(p[:,2], -2.)
    # Нельзя допустить встречу под настилом или на высоте перил.
    deck = np.concatenate(list(mesh(65,'mesh',76)))
    assert np.isfinite(heights(deck,np.array([[-1068.,-401.1]]))[0])
    return lines, deck


def grass(data, world, flora, folder, walk, z):
    # P35F не имеет коллизии. Для прохода оцениваем высоту травы по верху
    # исходной модели, для точки встречи — зазор до описанной окружности.
    output = folder/'meadow.json'
    subprocess.run([flora,data/'runtime/flora.bin','--json',*map(str,ROMA),*map(str,PARK),output],check=True)
    plants = np.array(json.loads(output.read_bytes()))
    sizes = []
    for key in world['meadow']:
        v = np.concatenate([np.frombuffer(raw,'<f4').reshape(-1,9)[:,:3].astype(float)*.01
                            for _,raw,_ in read(data/'meshes'/(key+'.p35'))])
        sizes.append([np.linalg.norm(v[:,:2],axis=1).max(),v[:,2].max()])
    r,h = (np.array(sizes)[plants[:,6].astype(int)]*plants[:,4:6]).T
    d,i = cKDTree(walk).query(plants[:,:2])
    near = d<=r+.44
    high = (plants[near,2]+h[near]-z[i[near]]).max(initial=0.)
    margin = [np.min(np.linalg.norm(plants[:,:2]-p,axis=1)-r) for p in (PARK,ROMA)]
    assert margin[0]>2.6 and margin[1]>.65 and high<.40
    return margin, near.sum(), high


def meeting(data, world, fw, flora, folder, out):
    terrain, scene = site(data, world, (PARK+ROMA)*.5)
    road_z = heights(terrain,PARK[None])[0]
    clear_box(scene,PARK,np.arctan2(*fw[::-1]),road_z)
    # Первая точка выхода водителя из DitchRoute. Идём прямо от двери,
    # не наступая на пандус и не обходя Читырку через её кузов.
    door = PARK+.08*fw-1.51*right(fw)
    length = np.linalg.norm(ROMA-door)
    walk = np.linspace(door,ROMA,1+int(np.ceil(length/.0625)))
    assert ((walk-PARK)@right(fw)).max()<-1.45
    z = heights(terrain,walk)
    step = abs(np.diff(z)).max()
    assert np.isfinite(z).all() and step<.05
    toward = unit(ROMA-door)
    # Квадрат вокруг капсулы ориентирован вдоль перил. Вектор задают
    # две соседние секции моста на city_65, шаг 2,95 м по X и 0,658 по Y.
    bridge = unit(np.array([-2.95,-.658]))
    for p,h in zip(walk,z):
        clear(scene,p,bridge,h,(.40,.40,.96))
    around = ROMA+np.array([[x,y] for x in (-.5,0.,.5) for y in (-.5,0.,.5)])
    slope = np.ptp(heights(terrain,around))
    assert slope<.02 and visible(scene,np.r_[PARK,road_z+1.2],np.r_[ROMA,z[-1]+1.58])
    coast, deck = bank(data,world)
    assert not np.isfinite(heights(deck, np.vstack([walk,around]))).any()
    margin, tufts, high = grass(data,world,flora,folder,walk,z)
    traffic = list(lanes(data/'runtime/traffic.bin'))
    rows = []
    for label,p,h,face,r in [('park',PARK,road_z,fw,margin[0]),('roma',ROMA,z[-1],-toward,margin[1])]:
        lane = min(project(line,p)[0] for line in traffic)
        water = min(project(line,p)[0] for line in coast)
        assert lane>120. and 15.<water<45.
        rows.append([label,*np.round([*p,h,np.arctan2(*face[::-1]),lane,water,r],6)])
    table(out/'heir-stops.csv','id x_m y_m z_m yaw_rad lane_axis_m bank_m tuft_gap_m',rows)
    table(out/'heir-walk.csv','x_m y_m z_m distance_m',np.round(np.c_[walk,z,distance(walk)],6))
    table(out/'heir-site.csv','samples walk_m max_step_mm pad_range_mm nearby_tufts tuft_height_m',
          [[len(walk),round(length,6),round(step*1000.,6),round(slope*1000.,6),tufts,round(high,6)]])
    return walk


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data',type=Path)
    cli.add_argument('out',type=Path)
    cli.add_argument('--ground',type=Path)
    cli.add_argument('--flora',type=Path)
    args = cli.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    assert world['vehicles'][3]['body']=='torp'
    with TemporaryDirectory() as tmp:
        folder = Path(tmp)
        fw, xy, passes = ride(args.data,world,helper(args.ground,'TrafficGround',folder),args.out)
        walk = meeting(args.data,world,fw,helper(args.flora,'Flora',folder),folder,args.out)
        guide(folder,xy,walk,passes,args.out)
    for name in ('heir-road','heir-speed','heir-guide','heir-stops','heir-site'):
        print((args.out/(name+'.csv')).read_text(),end='')


if __name__=='__main__':
    main()
