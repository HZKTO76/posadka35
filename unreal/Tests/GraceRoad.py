"""№85 «Барская милость». Дом судоходства → стоянка у «Севера».
  python3 -B Tests/GraceRoad.py Content/PosadkaData Saved/Grace [--ground Saved/TrafficGround]
C++20, NumPy, SciPy, Pillow. Кинематика Читырки по статическим P35M,
без движущегося трафика и без времени на смену передачи. Метры UE.
Башня вымышлена. Дороги © участники OpenStreetMap, ODbL 1.0.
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
from DitchRoute import lanes
from GateRoute import table
from HeirRoad import playback
from ScoreRoad import departure
from SpoolRoad import map_line
from StationRoad import project
from WindowRoad import sample


def route(roads):
    # Выезд из кармана №83 совпадает с разворотом №66. Справа от
    # поперечного шва Ленинградской, затем Ворошилова и Советская.
    rear = yield from departure(roads[76])
    line = chain(roads, [-76, -77, -78, 70, 95, 96, -18, -17])
    assert np.array_equal(line[5], roads[76][3])
    f = unit(line[8]-line[7])
    curb = 1.1*right(f)
    g = unit(roads[17][0]-roads[17][-1])
    d = 3.8*right(g)
    fork = roads[17][0]-48.*g+d
    yield from drive([rear, *line[5:8], line[7]+35.*f+curb, line[8]-35.*f+curb,
                      *line[8:-1], fork-28.*g-d, fork-5.*g, fork])


def navigation(line, poses, reverse):
    source = r"""
#include "PosadkaGraceRoad.h"
#include <cstdio>
int main()
{
    namespace X=PosadkaGrace;
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y && X::Radius==2.2);
    for (auto p:X::Route) std::printf("%.9f %.9f\n",p.X,p.Y);
    double x,y,fx,fy;
    while (std::scanf("%lf %lf %lf %lf",&x,&y,&fx,&fy)==4)
    {
        const auto h=X::Guide(x,y,fx,fy);
        std::printf("%.9f %.9f %d %d %d %.9f %d\n",h.Metres,h.Angle,h.OnRoute,
                    X::Distance(x,y)<=X::Radius,h.Reverse,h.BackMetres,X::ApproachSeam(x,y,fx,fy));
    }
}
"""
    with TemporaryDirectory() as tmp:
        cmd = Path(tmp)/"GraceGuide"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", cmd], input=source, text=True, check=True)
        feed = "".join(f"{x:.9f} {y:.9f} {fx:.9f} {fy:.9f}\n" for x, y, fx, fy in poses)
        found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    assert np.allclose(found[:line.size].reshape(line.shape), line, atol=5.e-7, rtol=0.)
    result = found[line.size:].reshape(len(poses), 7)
    assert np.isfinite(result).all()
    hint = result[:,6].astype(bool)
    assert np.count_nonzero(np.diff(hint))==2 and not hint[0] and not hint[-1]
    assert poses[hint,0].min() < -374.8 and poses[hint,0].max() > -310.2
    near = result[:, 3].astype(bool)
    assert not near[0] and near[-1] and np.count_nonzero(np.diff(near))==1
    assert result[~near, 2].all()
    assert np.all(result[:, 4] == (np.arange(len(poses))<reverse))
    assert 5.36<result[0, 5]<5.38 and np.diff(result[:reverse+1, 5]).max()<0.
    assert np.diff(result[~near, 0]).max() <= .001
    angle = np.degrees(np.unwrap(result[:, 1]))
    assert np.abs(result[reverse:, 1][~near[reverse:]]).max() < np.pi/2
    return result[0, 0], angle, near, result[0, 5]


def chart(file, roads, route_xy, rows):
    from PIL import Image, ImageDraw, ImageFont
    # Оси проекта. Восток наверху, север вправо.
    bg,paper,pale,gold,mint,blue = '#0b1720','#f5f4eb','#aed0dc','#ffbc68','#75efd2','#223e4e'
    img = Image.new('RGB',(930,544),bg)
    canvas = ImageDraw.Draw(img)
    def label(x,y,words,size=16,ink=paper,bold=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size)
        assert x+canvas.textlength(words,font=font)<930
        canvas.text((x,y),words,ink,font=font)
    label(24,14,'85    /    КУБЕНА — «СЕВЕР»',22,paper,True)
    label(474,20,'Читырка    /    1 378 м    /    кинематика вне UE',16,mint)
    area = Image.new('RGB',(930,242),'#102432')
    draw = ImageDraw.Draw(area)
    def project(q):
        return (round(64+.69*(1045.6+q[0])),round(196-.69*(390.3+q[1])))
    for r in roads:
        draw.line([project(np.asarray(p)*.01) for p in r],blue,4)
    draw.line([project(p) for p in route_xy],mint,5)
    seam = route_xy[np.argmin(abs(route_xy[:,0]+315.))]
    for q, c in [(route_xy[0],mint),(route_xy[-1],mint),(seam,gold)]:
        x,y = project(q)
        draw.ellipse((x-8,y-8,x+8,y+8),c,bg,width=2)
    img.paste(area,(0,62))
    label(22,210,'Судоходство',17,paper,True)
    label(120,266,'Ленинградская',16,pale)
    label(399,171,'Свободы',16,pale)
    label(595,208,'Ворошилова',16,pale)
    label(590,178,'Стык',17,gold,True)
    label(733,142,'Советская',16,pale)
    label(736,68,'«Север»',18,paper,True)
    label(24,78,'Север  →',15,pale)
    label(24,318,'Перепад под колесом у стыка за один кадр',19,paper,True)
    label(610,318,'50 км/ч',17,gold,True)
    label(751,318,'22 км/ч',17,mint,True)
    for i in range(3):
        y = 365+i*42
        label(25,y-10,str(rows[i][1])+' Гц',16,pale)
        for j,col in enumerate((gold,mint)):
            val = rows[i+j*3][5]
            offset = y+15*j
            canvas.rectangle((121,offset-4,121+7*val,offset+4),fill=col)
            label(610+141*j,y-8,(f'{val:.2f} мм').replace('.',','),17,col)
    label(23,490,'Высота поверхности P35M по четырём колёсам. Без трафика и работы подвески.',15,pale)
    label(23,514,'Дороги © участники OpenStreetMap, ODbL 1.0    /    Tests/GraceRoad.py',14,pale)
    img.save(file,optimize=True)


def seam(data, world, out, slow, fast):
    from DawnRoad import wheel_test
    rows = []
    for name, (t, v, _, q) in [('normal',fast), ('slower',slow)]:
        # Сохраняем сетку кадров от выезда, а не от первого кадра шва.
        ids = np.flatnonzero((q[:,0]>=-395.) & (q[:,0]<=-300.))
        crop = q[ids]
        tiles = [r for r in world['tiles'] if r['mesh'] and
                 np.any(np.max(abs(np.array(r['center'][:2])*.01-crop[:,:2]), axis=1)<300.)]
        height = wheel_test(data,tiles,crop[:,:2],crop[:,2:])
        assert np.isfinite(height).all()
        for hz in (30,60,120):
            k, = np.where((ids%(120//hz)==0) & (crop[:,0]>=-321.) & (crop[:,0]<=-310.))
            step = np.abs(np.diff(height[k],axis=0))*1000.
            frame, wheel = np.unravel_index(step.argmax(),step.shape)
            i = ids[k[frame]]
            rows.append([name,hz,*np.round([v[i]*3.6,q[i,0],q[i,1],step.max()],5),wheel])
            print('Seam',rows[-1])
    table(out/'grace-seam.csv','profile hz kph x_m y_m step_mm wheel',rows)
    for base, reduced in zip(rows[:3],rows[3:]):
        assert base[1]==reduced[1] and base[2]==50. and reduced[2]==22.
        assert base[5]>reduced[5]>0.
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"]=="torp" and "localOverride" not in world["vehicles"][3]
    xy, fw, s, yaw, radius, rear, gear = path(route([np.array(r)*.01 for r in world["roads"]]))
    assert abs(radius).min()>=4.2-1.e-7
    switch, = np.flatnonzero(np.diff(gear))+1
    assert (gear[:switch]==-1.).all() and (gear[switch:]==1.).all()
    trips = []
    # У шва X=−315 м тестовый водитель снижает скорость до 22 км/ч,
    # как в №65. На 50 км/ч при 30 Гц перепад под колесом около 6 см.
    for a,b in [(0,switch),(switch,len(s)-1)]:
        k = slice(a,b+1)
        test = sample if not a else playback
        record = test(rear[k],fw[k],s[k]-s[a],yaw[k],radius[a:b]*gear[a:b],gear[a:b])
        t,v,alpha,q = record[:4]
        if a:
            fast = record[4]
        assert np.allclose(q[[0,-1],:2],xy[[a,b]],atol=1.e-6,rtol=0.)
        assert abs(v[0])+abs(v[-1])<1.e-7 and v[1:-1].min()>0.
        assert v.max()*3.6<=(6. if not a else 50.)+1.e-6
        trips.append((t,v,alpha,q))
    poses = np.vstack((trips[0][-1][:-1],trips[1][-1]))
    line,error = map_line(xy[switch:],trips[1][-1])
    line = np.vstack((xy[:switch].round(6),line))
    reverse = len(trips[0][0])-1
    start,arrow,near,back = navigation(line,poses,reverse)
    lane = min(project(edge,xy[-1])[0] for edge in lanes(args.data/"runtime/traffic.bin"))
    assert lane>1.9
    _,gap,wheel = checks(args.data,world,args.ground,np.vstack([np.c_[xy,fw],poses]))
    n = len(xy)
    assert gap.min()>3. and abs(np.diff(wheel[:n],axis=0)).max()<.05
    rows = []
    for hz in (30,60,120):
        ids = []
        offset = 0
        for t,v,alpha,q in trips:
            k = np.r_[np.arange(0,len(t)-1,120//hz),len(t)-1]
            assert np.diff(t[k]).max()<=1./hz+1.e-7 and abs(np.diff(alpha[k])).max()<.73/hz
            ids.extend(offset+k[:-1])
            offset += len(t)-1
        ids = np.array([*ids,offset])
        step = abs(np.diff(wheel[n+ids],axis=0)).max()*1000.
        assert step<50., step
        shown = arrow[ids[~near[ids]]]
        rows.append([hz,len(ids),n,4*(n+len(ids)),len(line),*np.round([
            s[-1],start,back,sum(t[0][-1] for t in trips),trips[1][1].max()*3.6,abs(radius).min(),
            step,gap.min(),lane,error.max(),abs(np.diff(shown)).max()],6)])
        print(f"GraceRoad: {hz} Hz, {len(ids)} frames, {s[-1]:.3f} m, road {step:.2f} mm")
    args.out.mkdir(exist_ok=True, parents=True)
    comparison = seam(args.data,world,args.out,trips[1],fast)
    chart(args.out/'Route.png',world['roads'],poses[:,:2],comparison)
    table(args.out/"grace-road.csv", "hz poses nodes contacts map_nodes metres guide_m back_m seconds max_kph "
          "radius_m road_mm gap_m lane_m deviation_m arrow_step_deg", rows)


if __name__=="__main__":
    main()
