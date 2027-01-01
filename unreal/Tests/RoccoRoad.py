"""№87 «Рокко, ко мне». Карман на Советской → карман у стадиона.
  python3 -B Tests/RoccoRoad.py Content/PosadkaData Saved/Rocco [--ground Saved/TrafficGround]
Статические P35M и кинематика Читырки, без трафика и инерции кузова.
Метры UE. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from BankYardRoad import path, playback
from CafeRoute import drive, right, unit
from DawnRoad import HEADER, checks
from DebtRoute import chain
from DitchRoute import lanes
from GateRoute import table
from StationRoad import HUBS, project
from StationSash import read
from TrafficEndSurface import paving


def route(roads, stadium):
    # Та же поза задней оси, что в конце Tests/GraceRoad.py. Первые 5 м
    # едем вперёд, после чего возвращаемся с края Советской к оси проезда.
    axis = unit(roads[17][0]-roads[17][-1])
    rear = roads[17][0]-48.*axis+3.80*right(axis)
    main = chain(roads, [-16, 83, -93, 60, 69])
    assert np.array_equal(main[0], roads[17][0])
    # Объезд края перекрёстка и карман из Tests/FundRoad.py (rally).
    main[np.all(main==roads[60][0], axis=1)] += (1.1, 1.4)
    f = unit(roads[69][-1]-roads[69][-2])
    offset = 3.85*right(f)
    stop = stadium+offset+HUBS[2, 0]*f
    yield from drive([rear, rear+5.*axis, main[0]-9.*axis, *main[:-1],
                      stop-31.*f-offset, stop-9.*f, stop])


def inspect(data, world, poses, wheels):
    # Читаем настоящую стрелку и ход стоек. Все треугольники покрытия
    # обрезаем по габариту кузова в его системе координат. Для нижней
    # оценки у днища и зеркал отдельные прямоугольники, у каждого своя
    # минимальная высота. Внешний габарит зеркал до земли закрывал бы бордюр.
    source = r"""
#include "PosadkaRoccoRoad.h"
#include "PosadkaLineup.h"
#include "PosadkaStance.h"
#include <cassert>
#include <cstdio>
#include <vector>
namespace X=PosadkaRocco;
struct V {double x,y,z;};
struct Triangle {V p[3];};
double peak(const Triangle& surface, double x,double y,double z,double fx,double fy,
            double cp,double sp,double cr,double sr,double length,double width)
{
    std::array<V,8> a,b;
    int n=0;
    for (auto p:surface.p)
    {
        const double u=(p.x-x)*fx+(p.y-y)*fy, v=(p.y-y)*fx-(p.x-x)*fy;
        const double h=p.z-z, up=h*cp-u*sp;
        a[n++]={u*cp+h*sp,v*cr-up*sr,up*cr+v*sr};
    }
    const auto clip=[&](double V::*axis,double size,double side)
    {
        int m=0;
        for (int i=0;i<n;++i)
        {
            const V l=a[(i+n-1)%n],r=a[i];
            const double dl=size-side*(l.*axis),dr=size-side*(r.*axis);
            if ((dl<0)!=(dr<0))
            {
                const double f=dl/(dl-dr);
                b[m++]={l.x+(r.x-l.x)*f,l.y+(r.y-l.y)*f,l.z+(r.z-l.z)*f};
            }
            if (dr>=0.) b[m++]=r;
        }
        std::copy_n(b.begin(),m,a.begin());
        n=m;
    };
    for (double sign:{-1.,1.}) {clip(&V::x,length,sign);clip(&V::y,width,sign);}
    double high=-100.;
    for (int i=0;i<n;++i) high=std::max(high,a[i].z);
    return high;
}
int main()
{
    static_assert(X::Start.X==PosadkaGrace::Venue.X && X::Start.Y==PosadkaGrace::Venue.Y);
    static_assert(X::Radius==2.2 && X::Route.front().X==X::Start.X && X::Route.front().Y==X::Start.Y);
    static_assert(X::Route.back().X==X::Venue.X && X::Route.back().Y==X::Venue.Y);
    for (auto p:X::Route) std::printf("%.9f %.9f\n",p.X,p.Y);
    // Ползунок 100 мм. 70 мм вниз, с округлением в худшую сторону
    // относительно упора арки при 100,3 мм в Tests/BankYardLift.cpp.
    const PosadkaStance::Setup low{{100,0,0,0,0,0}};
    PosadkaDrive::State car;
    car.Spec=PosadkaLineup::Cars[PosadkaLineup::Torp].Spec;
    car.Lowering=.01*low.Drop();
    double length,width,bottom,side,extra;
    if (std::scanf("%lf %lf %lf %lf %lf",&length,&width,&bottom,&side,&extra)!=5) return 1;
    int count,faces;
    while (std::scanf("%d %d",&count,&faces)==2)
    {
        std::vector<Triangle> layer(faces);
        for (auto& t:layer) for (auto& v:t.p)
            if (std::scanf("%lf %lf %lf",&v.x,&v.y,&v.z)!=3) return 2;
        for (int i=0;i<count;++i)
        {
            double x,y,fx,fy;
            if (std::scanf("%lf %lf %lf %lf",&x,&y,&fx,&fy)!=4) return 3;
            PosadkaDrive::Contact feet[4];
            for (int j=0;j<4;++j)
            {
                double h;
                if (std::scanf("%lf",&h)!=1) return 4;
                const auto hub=PosadkaLineup::Hub(j,PosadkaLineup::Torp);
                feet[j]={.01*hub.X,.01*hub.Y,h,true};
            }
            const PosadkaDrive::Road ground(feet,0.,0.);
            const double cp=std::cos(ground.Pitch),sp=std::sin(ground.Pitch);
            const double cr=std::cos(ground.Roll),sr=std::sin(ground.Roll);
            double margin=1.,high=-100.;
            for (auto h:feet)
            {
                const double stroke=(h.Height-ground.Height-h.X*sp+h.Y*sr*cp)/(cp*cr);
                margin=std::min({margin,car.Compression()-stroke,car.Rebound()+stroke});
            }
            for (const auto& t:layer)
                high=std::max({high,peak(t,x,y,ground.Height,fx,fy,cp,sp,cr,sr,length,width),
                    peak(t,x,y,ground.Height,fx,fy,cp,sp,cr,sr,length,side)-extra});
            assert(high>-.1);
            const auto g=X::Guide(x,y,fx,fy);
            std::printf("%.9f %.9f %d %d %.9f %.9f\n",g.Metres,g.Angle,g.OnRoute,
                X::Distance(x,y)<=X::Radius,margin,bottom-car.Lowering-high);
        }
    }
}
"""
    tris = np.vstack([np.frombuffer(v, '<f4').reshape(-1,9)[:, :3][np.frombuffer(f, '<u4').reshape(-1,3)]
                      for _, v, f in read(data/'meshes/torp.p35')]).astype(float)*.01
    # Если хотя бы одна вершина ниже полуметра, весь треугольник
    # включаем в нижний объём, включая бамперы и кромки крыльев.
    skirt = tris[:,:,2].min(1)<.5
    bottom = tris[:,:,2].min()
    width = np.abs(tris[skirt,:,1]).max()
    extra = tris[~skirt,:,2].min()-bottom
    length,side = np.abs(tris[:,:,:2]).max((0,1))
    assert np.hypot(length,side)<2.5 and width<side
    feed = ["%.9f %.9f %.9f %.9f %.9f\n" % (length, width, bottom, side, extra)]
    chunks = [slice(j,j+240) for j in range(0,len(poses),240)]
    layers = paving(world, [(poses[k,:2], None) for k in chunks], [data/"meshes"])
    for k, layer in zip(chunks, layers, strict=True):
        feed.append(f"{len(poses[k])} {len(layer)}\n")
        feed.extend("%.9f %.9f %.9f\n" % tuple(v) for _, tri in layer for v in tri)
        feed.extend(" ".join(f"{x:.10f}" for x in row)+"\n" for row in np.c_[poses[k],wheels[k]])
    with TemporaryDirectory() as tmp:
        cmd = Path(tmp)/"RoccoGuide"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O2", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", cmd], input=source, text=True, check=True)
        found = np.fromstring(subprocess.check_output([cmd], input="".join(feed), text=True), sep=" ")
    return found[:-6*len(poses)].reshape(-1,2), found[-6*len(poses):].reshape(-1,6)


def chart(file, roads, route_xy, rows):
    from PIL import Image, ImageDraw, ImageFont
    bg, water, road = '#0b1720','#102432','#274251'
    paper, muted, gold, mint = '#fffaf1','#b0c6d1','#ffbd70','#80e5c5'
    scale = 2
    img = Image.new('RGB',(1040*scale,624*scale),bg)
    canvas = ImageDraw.Draw(img)
    def label(x,y,msg,size,ink=paper,bold=False,anchor='la'):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*scale)
        canvas.text((x*scale,y*scale),msg,ink,font,anchor=anchor)
    label(28,19,'87    /    РОККО, КО МНЕ',24,gold,True)
    label(1012,23,'Читырка    /    %.0f м    /    Карманы у отеля и стадиона' % rows[0][5],17,paper,False,'ra')
    area = Image.new('RGB',(1040*scale,382*scale),water)
    draw = ImageDraw.Draw(area)
    # Разворот карты. Север вправо, восток вверх.
    def point(p):
        return (round((312.-1.15*p[0])*scale),round((222.+1.15*p[1])*scale))
    for line in roads:
        draw.line([point(p) for p in line],road,4*scale,joint='curve')
    draw.line([point(p) for p in route_xy],mint,5*scale,joint='curve')
    for p,col in [(route_xy[0],gold),(route_xy[-1],mint)]:
        x,y = point(p)
        draw.ellipse((x-10*scale,y-10*scale,x+10*scale,y+10*scale),col,bg,width=3*scale)
    img.paste(area,(0,66*scale))
    label(78,92,'«Север»',20,gold,True)
    label(211,172,'Советская',16,muted)
    label(288,261,'Октябрьская',16,muted)
    label(389,335,'Калинина',16,muted)
    label(635,412,'Ленина',16,muted)
    label(791,208,'Стадион',20,mint,True,'ra')
    label(29,402,'Север   →',15,muted)
    label(28,467,'Минимальные зазоры',19,paper,True)
    for i,(n,txt) in enumerate([(min(r[11] for r in rows),'до зданий, м'),(min(r[14] for r in rows),'запас стойки, мм'),(min(r[15] for r in rows),'под днищем, мм')]):
        x = 370+217*i
        label(x,461,('%.2f' % n).replace('.',','),26,mint,True)
        label(x,498,txt,16,muted)
    label(28,504,'Кузов опущен на 70 мм',16,muted)
    label(28,548,'Покрытие P35M. Статическая проверка вне UE, без инерции кузова и движущихся машин.',16,paper)
    label(28,586,'Дороги © участники OpenStreetMap, ODbL 1.0    /    Tests/RoccoRoad.py',14,muted)
    img.resize((1040,624),Image.Resampling.LANCZOS).save(file,optimize=True)



def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data", type=Path)
    cli.add_argument("out", type=Path)
    cli.add_argument("--ground", type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"]=="torp" and "localOverride" not in world["vehicles"][3]
    roads = [np.array(r)*.01 for r in world["roads"]]
    stadium = np.array([-434.995,-54.84])
    poi = next(p for p in world["poi"] if p["id"]=="стадион")
    assert np.linalg.norm(np.array(poi["position"][:2])*.01-stadium)<.1
    state = path(route(roads, stadium))
    xy, fw, s, yaw, radius, rear, gear = state
    t,v,alpha,q = playback("Rocco", *state)
    n = len(xy)
    samples = np.vstack([np.c_[xy,fw],q])
    _,gap,wheel = checks(args.data, world, args.ground, samples)
    line, result = inspect(args.data,world,samples,wheel)
    print("Minimum travel reserve / floor clearance (mm)", result[:,4:].min(0)*1000)
    assert np.isfinite(result).all() and result[:,4:].min()>0.
    assert np.allclose(line[[0,-1]],xy[[0,-1]],atol=5.e-7,rtol=0.)
    assert np.linalg.norm(unit(line[1]-line[0])-fw[0])<1.e-6
    def offset(a,b):
        u = samples[:,:2]-a
        along = np.clip(u@(b-a)/((b-a)@(b-a)),0.,1.)
        return np.linalg.norm(u-along[:,None]*(b-a),axis=1)
    deviation = np.minimum.reduce([offset(a,b) for a,b in zip(line,line[1:])])
    assert deviation.max()<.4
    assert gap.min()>3. and abs(np.diff(wheel[:n],axis=0)).max()<.05
    near = result[n:,3].astype(bool)
    assert not near[0] and near[-1] and np.count_nonzero(np.diff(near))==1
    metres, angle = result[n:,0], result[n:,1]
    assert result[n:,2][~near].all() and abs(angle[~near]).max()<np.pi/2
    assert np.diff(metres[~near]).max()<=.001
    stops = []
    for label, p in zip(("sever","stadium"),q[[0,-1]]):
        lane = min(project(edge,p[:2])[0] for edge in lanes(args.data/"runtime/traffic.bin"))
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
            deviation.max(),abs(np.diff(shown)).max(),*result[np.r_[:n,n+ids],4:].min(0)*1000.],6)])
        print(f"RoccoRoad {hz} Hz, {len(ids)} frames, {s[-1]:.3f} m, wheel step {step:.2f} mm")
    args.out.mkdir(exist_ok=True,parents=True)
    table(args.out/"rocco-road.csv", "hz poses nodes contacts map_nodes metres guide_m seconds max_kph "
          "radius_m road_mm gap_m deviation_m arrow_step_deg travel_margin_mm floor_margin_mm", rows)
    table(args.out/"rocco-road-stops.csv", "stop x_m y_m front_x front_y lane_m", stops)
    chart(args.out/"Route.png",roads,xy,rows)


if __name__=="__main__":
    main()
