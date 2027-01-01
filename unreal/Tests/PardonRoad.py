"""№90 «Звонок без сирен». От стоянки стадиона к Октябрьской площади.
  python3 -B Tests/PardonRoad.py Content/PosadkaData Saved/Pardon [--ground Saved/TrafficGround]
Статика P35M и кинематика, без дорожного движения и инерции кузова.
Метры UE. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from AdvanceRoad import simplify
from BankYardRoad import path, playback
from CafeRoute import drive, right, unit, project
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import lanes
from GateRoute import table
from RoccoRoad import inspect as clearance, route as to_stadium
from StationRoad import HUBS, project as lane_gap


def route(roads, stadium, square):
    # Выезд с №87 по первым двум дугам №59. На узле с дорогой 79
    # поворот к площади. Задняя ось и курс старта сохраняются.
    f = unit(roads[69][-1]-roads[69][-2])
    offset = 3.85*right(f)
    start = stadium+offset+HUBS[2,0]*f
    main = chain(roads,[69,296,-79,-90,-88])
    axis = unit(roads[88][1]-roads[88][2])
    # Напротив самой метки у правого края стоит дом. Слева дерево.
    # Сходим с оси сразу после дома. Координаты относятся к задней оси.
    shift = 3.9*right(axis)
    end = project(square,*roads[88][1:])+24.*axis+shift+HUBS[2,0]*axis
    yield from drive([start,start+9.*f,start+32.*f-offset,*main[2:-2],
                      end-23.*axis-shift,end-5.*axis,end])


def guide(poses):
    source = r"""
#include "PosadkaPardonGuide.h"
#include <cstdio>
namespace X=PosadkaPardon;
int main()
{
    static_assert(X::Start.X==PosadkaRocco::Venue.X && X::Start.Y==PosadkaRocco::Venue.Y);
    static_assert(X::Radius==2.2 && X::Route.front().X==X::Start.X && X::Route.front().Y==X::Start.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
    for (auto p:X::Route) std::printf("%.9f %.9f\n",p.X,p.Y);
    double x,y,fx,fy;
    while (std::scanf("%lf %lf %lf %lf",&x,&y,&fx,&fy)==4)
    {
        const auto g=X::Guide(x,y,fx,fy);
        std::printf("%.9f %.9f %d %d\n",g.Metres,g.Angle,g.OnRoute,X::Distance(x,y)<=X::Radius);
    }
}
"""
    feed = "".join(" ".join(f"{x:.10f}" for x in p)+"\n" for p in poses)
    with TemporaryDirectory() as tmp:
        cmd = Path(tmp)/"PardonGuide"
        subprocess.run([os.environ.get("CXX","c++"),"-std=c++20","-O2","-pipe","-I",HEADER.parent,
                        "-x","c++","-","-o",cmd],input=source,text=True,check=True)
        a = np.fromstring(subprocess.check_output([cmd],input=feed,text=True),sep=" ")
    return a[:-4*len(poses)].reshape(-1,2), a[-4*len(poses):].reshape(-1,4)


def chart(file,roads,xy,poi,stops,rows):
    from PIL import Image,ImageDraw,ImageFont
    bg,panel,street = '#0b1720','#102432','#264253'
    white,dim,gold,mint,blue = '#fffaf1','#b4cbd8','#ffc076','#80e5c5','#93dbff'
    k = 2
    image = Image.new('RGB',(1040*k,644*k),bg)
    draw = ImageDraw.Draw(image)
    def label(x,y,txt,size,ink=white,bold=False,anchor='la',outline=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*k)
        draw.text((x*k,y*k),txt,ink,font,anchor=anchor,stroke_width=3*k if outline else 0,stroke_fill=panel)
    label(26,18,'90    /    ЗВОНОК БЕЗ СИРЕН',22,gold,True)
    label(1012,22,'Стадион — Октябрьская площадь',18,white,False,'ra')
    area = Image.new('RGB',(608*k,494*k),panel)
    zone = ImageDraw.Draw(area)
    # В игре +X к югу, +Y к западу. На диаграмме север вверху.
    def at(p):
        return (round((78.-1.8*p[1])*k),round((826.+1.8*p[0])*k))
    for road in roads:
        zone.line([at(p) for p in road],street,4*k,joint='curve')
    zone.line([at(p) for p in xy],mint,5*k,joint='curve')
    for p,fill,r in [(xy[0],gold,10),(xy[-1],mint,10),(poi['площадь'],blue,6)]:
        a,b = at(p)
        zone.ellipse((a-r*k,b-r*k,a+r*k,b+r*k),fill,bg,width=3*k)
    image.paste(area,(0,64*k))
    label(26,88,'Север ↑',15,dim,outline=True)
    label(198,82,'Стадион',20,gold,True,outline=True)
    label(214,224,'Читырка',19,mint,True)
    label(214,258,'%.0f м' % rows[0][5],32,white,True)
    label(211,453,'Метка площади',16,blue,outline=True)
    label(26,504,'Стоянка на Октябрьской площади',18,mint,True,outline=True)
    label(638,92,'Условия проезда',21,white,True)
    def metric(v,digits=2):
        return f"{v:.{digits}f}".replace('.',',')
    facts = [('Минимальный радиус поворота',metric(min(r[9] for r in rows),1)+' м'),
             ('От финиша до оси полосы',metric(stops[1][-1])+' м'),
             ('От центра машины до зданий',metric(min(r[11] for r in rows))+' м'),
             ('Запас хода стойки',metric(min(r[14] for r in rows))+' мм'),
             ('Зазор под кузовом',metric(min(r[15] for r in rows))+' мм')]
    for i,(text,value) in enumerate(facts):
        label(638,149+79*i,text,16,dim)
        label(638,174+79*i,value,24,blue if i<3 else mint,True)
    label(26,577,'Занижение 70 мм. Статические сетки P35M вне UE, без потока машин и инерции кузова.',15,white)
    label(26,608,'Дороги © участники OpenStreetMap, ODbL 1.0    /    Tests/PardonRoad.py',14,dim)
    image.resize((1040,644),Image.Resampling.LANCZOS).save(file,optimize=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"]=="torp" and "localOverride" not in world["vehicles"][3]
    roads = [np.array(r)*.01 for r in world["roads"]]
    poi = {p["id"]: np.array(p["position"][:2])*.01 for p in world["poi"]}
    stadium = np.array([-434.995,-54.84])
    assert np.linalg.norm(poi["стадион"]-stadium)<.1
    state = path(route(roads,stadium,poi["площадь"]))
    xy, fw, s, yaw, radius, rear, gear = state
    prev = list(to_stadium(roads,stadium))[-1]
    assert np.allclose(prev,[rear[0],fw[0]],rtol=0.,atol=1.e-9)
    assert np.linalg.norm(xy[-1]-poi["площадь"])<35.
    t,v,alpha,q = playback("Pardon",*state)
    n = len(xy)
    samples = np.vstack([np.c_[xy,fw],q])
    _,gap,wheel = checks(args.data,world,args.ground,samples)
    # Стойки и два габарита torp при занижении на 70 мм проверяем
    # стендом №87. Стрелку и финиш вычисляет только заголовок №90.
    _,physical = clearance(args.data,world,samples,wheel)
    margins = physical[:,4:]
    assert np.isfinite(margins).all() and margins.min()>0.
    line,result = guide(q)
    assert np.isfinite(result).all()
    expected,error = simplify(xy,q[:,:2])
    assert np.allclose(line,expected,rtol=0.,atol=5.e-7) and error<.4
    assert np.linalg.norm(unit(line[1]-line[0])-fw[0])<1.e-6
    assert gap.min()>3. and abs(np.diff(wheel[:n],axis=0)).max()<.05
    near = result[:,3].astype(bool)
    assert not near[0] and near[-1] and np.count_nonzero(np.diff(near))==1
    metres,angle = result[:,0], result[:,1]
    assert result[:,2][~near].all() and abs(angle[~near]).max()<np.pi/2
    assert np.diff(metres[~near]).max()<=.001
    stops = []
    for label,p in zip(("stadium","square"),q[[0,-1]]):
        lane = min(lane_gap(edge,p[:2])[0] for edge in lanes(args.data/"runtime/traffic.bin"))
        assert lane>1.9
        stops.append([label,*np.round([*p,lane],6)])
    rows = []
    for hz in (30,60,120):
        ids = np.r_[np.arange(0,len(t)-1,120//hz),len(t)-1]
        assert np.diff(t[ids]).max()<=1./hz+1.e-7 and abs(np.diff(alpha[ids])).max()<.70/hz
        step = abs(np.diff(wheel[n+ids],axis=0)).max()*1000.
        assert step<50., step
        shown = np.degrees(angle[ids[~near[ids]]])
        rows.append([hz,len(ids),n,4*(n+len(ids)),len(line),*np.round([
            s[-1],metres[0],t[-1],v[ids].max()*3.6,abs(radius).min(),step,gap.min(),
            error,abs(np.diff(shown)).max(),*margins[np.r_[:n,n+ids]].min(0)*1000.],6)])
        print(f"PardonRoad {hz} Hz, {len(ids)} frames, {s[-1]:.3f} m, wheel step {step:.2f} mm")
    args.out.mkdir(exist_ok=True,parents=True)
    table(args.out/"pardon-road.csv", "hz poses nodes contacts map_nodes metres guide_m seconds max_kph "
          "radius_m road_mm gap_m deviation_m arrow_step_deg travel_margin_mm floor_margin_mm",rows)
    table(args.out/"pardon-road-stops.csv","stop x_m y_m front_x front_y lane_m",stops)
    chart(args.out/"Route.png",roads,xy,poi,stops,rows)


if __name__=="__main__":
    main()
