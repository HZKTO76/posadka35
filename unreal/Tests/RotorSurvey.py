"""№88 «Вертушка». Проверка постановочного маршрута в метрах UE.
Из unreal/ после RestoreData, C++20, NumPy, SciPy, Pillow.
  python3 -B Tests/RotorSurvey.py Content/PosadkaData Saved/Rotor
Проверяются статические P35M, покрытие стадиона и границы воды.
Реальной вертолётной площадки карта не утверждает. Без динамики полёта.
Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from GateRoute import table
from HeirRoad import bank
from NorthPlants import catalog, parts
from PitchSurvey import signed
from ShrubSearch import heights


def export(data, tmp, plants):
    # Точки и профиль полозьев из игрового C++. Повторяем замену MI1,
    # обеих рам ворот и MI167 при запекании, поправки к посадкам в игре.
    source = r"""
#include "PosadkaRotorGuide.h"
#include "PosadkaRotorStage.h"
#include "PosadkaForest.h"
#include "P35Pitch.h"
#include "P35Goal.h"
#include "P35Kubena.h"
#include "P35Spruce.h"
#include "StadiumIO.h"
#include <iomanip>
int main(int argc,char** argv)
{
    using namespace StadiumTests;
    namespace X=PosadkaRotor;
    namespace C=X::Craft;
    Check(argc==3);
    const fs::path root=argv[1],out=argv[2];
    for (const std::string name:{"city_66","detail_14","detail_66","detail_73","nature_8","nature_9","nature_10"})
    {
        const auto bytes=Load(root/(name+".p35"));
        Mesh layers;
        Check(!Parse(bytes,layers));
        Pitch::Storage pitch;
        Goal::Storage frame;
        Kubena::Storage water;
        Spruce::Tree levels;
        if (name=="city_66") Check(Pitch::Prepare(name,bytes,layers,pitch));
        else if (Goal::Selected(name)) Check(Goal::Prepare(name,bytes,layers,frame));
        else if (name=="detail_73")
        {
            Check(Kubena::Split(name,layers,water));
            layers.push_back(water.View());
        }
        else
        {
            Check(Spruce::Build(Spruce::Species(name),layers,levels));
            layers.clear();
            for (const auto& lod:levels)
                for (const auto& s:lod.Parts()) layers.push_back(s);
        }
        Save(out/(name+".p35"),layers);
    }
    std::cout<<std::setprecision(16);
    for (double a:{X::Venue.X,X::Venue.Y,X::FieldX,X::FieldY,X::FieldZ,X::RiverX,X::RiverY,
                   X::WaterZ,X::FlightMetres,X::FlightYaw,X::FlightDX,X::FlightDY,X::Reach,
                   .01*(C::Radius+std::abs(C::Mast.Y)),.01*(C::TailRadius+std::abs(C::Gearbox.X)),
                   X::CruiseZ,X::HoverZ}) std::cout<<a<<" ";
    std::cout<<"\n";
    for (int i=0;i<=std::ceil(X::FlightMetres);++i)
        std::cout<<X::FlightZ(std::min(double(i),X::FlightMetres))<<" ";
    std::cout<<"\n";
    X::Take take;
    take.Cut(X::Phase::Cruise);
    for (int i=0;i<120*X::Seconds*take.Parts();++i)
    {
        take.T=i/120.;
        take.Clock=6.*X::Seconds+take.T;
        const double s=X::DistanceFlown(take);
        Check(std::abs(X::FlightZ(s)-X::Elevation(take))<1.e-8);
        std::cout<<take.Part()+1<<" "<<s<<" "<<X::Elevation(take)<<" "
                 <<X::Heave(take)*.01<<" "<<X::Drift(take)<<" ";
    }
    std::cout<<"\n";
    int north,id,i=0;
    double x,y,z;
    while (std::cin>>north>>id>>x>>y>>z)
    {
        if (PosadkaForest::Place(north,id,x,y,z)) std::cout<<i<<" "<<x<<" "<<y<<" "<<z<<"\n";
        ++i;
    }
    Check(std::cin.eof() && i>0);
}
"""
    cmd = tmp/'Survey'
    subprocess.run([os.environ.get("CXX","c++"),"-std=c++20","-O2","-pipe","-ISource/Posadka35",
                    "-ISource/PosadkaBake/Private","-ITests","-x","c++","-","-o",cmd],
                   check=True,text=True,input=source)
    feed = "".join(f"{int(tile=='detail_96')} {int(key[7:])} {x} {y} {z}\n"
                   for tile,key,_,_,x,y,z,_,_ in plants)
    info,level,shots,trees = subprocess.check_output([cmd,data/'meshes',tmp],input=feed,text=True).split('\n',3)
    return (np.fromstring(info,sep=' '),np.fromstring(level,sep=' '),
            np.fromstring(shots,sep=' ').reshape(-1,5),np.fromstring(trees,sep=' ').reshape(-1,4))


WIDTH, REAR = 11.,9.   # поперёк курса и вдоль него в обе стороны


def survey(data,world,tmp):
    plants = list(catalog(world))
    a,z,shots,positions = export(data,tmp,plants)
    park,field,river,axis = a[:2],a[2:4],a[5:7],a[10:12]
    water,length,yaw,reach = a[7],a[8],a[9],a[12]
    assert np.linalg.norm(park-[-431.197834,-54.204366])<1.e-6
    assert np.linalg.norm(field+length*axis-river)<1.e-8 and abs(np.linalg.norm(axis)-1.)<1.e-9
    assert abs(np.arctan2(axis[1],axis[0])-yaw)<1.e-10
    assert reach+a[13]<WIDTH and a[14]<REAR and z.max()==a[15] and z[-1]==a[16]
    normal = axis[::-1]*[-1.,1.]
    frame = np.array([axis,normal]).T
    s = np.minimum(np.arange(len(z)),length)
    assert s[-2]<length==s[-1]
    # Максимум по всем треугольникам, чья проекция может пересечь
    # полосу. Расширение на 9 м учитывает хвост даже в начале участка.
    # По каждому интервалу [s[i],s[i+1]] берём нижнюю из двух высот
    # полозьев. Внутри интервала профиль монотонен или горизонтален.
    top = np.full((3,len(s)-1),-np.inf)
    tested = np.zeros(3,int)
    def collect(k,lo,hi,peak):
        keep = (lo[:,0]<=length+REAR)&(hi[:,0]>=-REAR)&(lo[:,1]<=WIDTH)&(hi[:,1]>=-WIDTH)
        tested[k] += keep.sum()
        first = (np.searchsorted(s,lo[keep,0]-REAR,side='left')-1).clip(0,len(s)-2)
        last = np.searchsorted(s,hi[keep,0]+REAR,side='right').clip(1,len(s)-1)
        for i,j,h in zip(first,last,peak[keep]):
            top[k,i:j] = np.maximum(top[k,i:j],h)

    def sections(key):
        file = tmp/(key+'.p35')
        yield from parts(file if file.exists() else data/'meshes'/file.name)
    for tile in world['tiles']:
        for layer in ('mesh','deco'):
            key = tile[layer]
            if not key:
                continue
            for mat,v,f in sections(key):
                p = v+np.array(tile['center'])*.01
                if not len(f):
                    continue
                if key=='city_66' and mat==1:
                    pitch = p[f]
                if key=='detail_73' and mat==167:
                    assert np.allclose(p[:,2],water)
                    boundary = p[:,:2]
                projected = (p[:,:2]-field)@frame
                if (projected.max(0)<[-REAR,-WIDTH]).any() or (projected.min(0)>[length+REAR,WIDTH]).any():
                    continue
                t = projected[f]
                ground = (layer=='mesh' and mat in (63,75,78)) or (key=='city_66' and mat==1) or mat==167
                collect(0 if ground else 1,t.min(1),t.max(1),p[f,2].max(1))

    # Описываем каждую крону цилиндром по полной сетке. У елей берём
    # объединение трёх LOD. Коррекция положения та же, что в PosadkaMode.
    plant_ids = positions[:,0].astype(int)
    xy = positions[:,1:3]*.01
    local = (xy-field)@frame
    models = {}
    for key in {p[1] for p in plants}:
        v = np.vstack([points for _,points,_ in sections(key)])
        models[key] = np.linalg.norm(v[:,:2],axis=1).max(),v[:,2].max()
    bounds = np.asarray([models[plants[i][1]] for i in plant_ids])*np.array([plants[i][-1] for i in plant_ids])[:,None]
    collect(2,local-bounds[:,:1],local+bounds[:,:1],positions[:,3]*.01+bounds[:,1])
    surface = top.max(0)
    margin = np.minimum(z[1:],z[:-1])-surface
    assert np.isfinite(surface).all() and margin.min()>4., (s[margin.argmin()],margin.min())
    print("Triangles, plants",tested,"tops",top.max(1),"min gap",margin.min(),"at",s[margin.argmin()])

    # Реальные фрагменты монтажа через DistanceFlown, с шагом 1/120 с.
    # Номинальный профиль выше проверен непрерывно, включая склейки.
    # Heave — сумма двух синусоид 3,2 и 2 см. Даже при наихудшей фазе
    # минимальный запас по всему профилю не меньше margin.min()-0.052.
    assert np.abs(shots[:,3]).max()<=.052 and np.abs(shots[:,4]).max()<=reach
    assert np.all(np.diff(shots[:,1])>=0.) and abs(shots[-1,1]-length)<.001
    assert np.array_equal(np.unique(shots[:,0]),np.arange(1,5))
    cuts = []
    for k in range(1,5):
        take = shots[shots[:,0]==k]
        _,d,h,bob,side = take.T
        assert len(take)==360
        indices = (np.searchsorted(s,d,side='right')-1).clip(0,len(surface)-1)
        clear = h+bob-surface[indices]
        assert clear.min()>=margin.min()-.052
        cuts.append([k,len(d),d[0],d[-1],h[0],h[-1],np.abs(side).max(),np.abs(bob).max(),
                     clear.min(),d[clear.argmin()]])
    print("Visible ranges and minimum gaps",[(round(r[2],2),round(r[3],2),round(r[8],3)) for r in cuts])

    # Посадка в центре поля. Аппроксимация опорной плоскости и запас
    # до ближайшей растительности. Расстояния по земле не проверяются.
    grid = np.array([(x,y) for x in range(-7,8) for y in range(-7,8)])
    floor = heights(pitch,field+grid)
    fit = np.c_[grid,np.ones(len(grid))]
    slope = np.linalg.lstsq(fit,floor,rcond=None)[0]
    dev = abs(fit@slope-floor).max()
    centre = heights(pitch,field[None])[0]
    assert abs(centre-a[4])<.001 and dev<.01
    assert np.linalg.norm(xy-field,axis=1).min()>30.
    assert top[1:,0].max()<a[4]
    coast,deck = bank(data,world)
    ends = river+np.array([-reach,reach])[:,None]*normal
    interval = np.linspace(*ends,209)
    p = coast[:,0]
    v = coast[:,1]-p
    delta = interval[:,None]-p
    t = np.clip((delta*v).sum(2)/(v*v).sum(1),0.,1.)
    shore = np.linalg.norm(delta-t[:,:,None]*v,axis=2).min(1)
    bridge = interval[:,1]-deck[:,:,1].max()
    # До ближайшей пробы по отрезку не более половины шага.
    slack = reach/(len(interval)-1)
    envelope = np.hypot(REAR,WIDTH-reach)
    assert min(shore.min(),bridge.min(),-signed(interval,boundary).max())-slack>envelope
    print("Hover",shore.min(),bridge.min(),"pitch Z",centre,"tilt",np.degrees(np.arctan(np.linalg.norm(slope[:2]))))
    return a,s,z,top,margin,tested,centre,slope,dev,shore,bridge,boundary,pitch,cuts


def output(out,world,a,s,z,top,margin,tested,centre,slope,dev,shore,bridge,boundary,pitch,cuts):
    axis = a[10:12]
    field,river = a[2:4],a[5:7]
    tilt = np.degrees(np.arctan(np.linalg.norm(slope[:2])))
    table(out/'rotor-survey.csv',
          'field_x field_y field_z_m slope_deg slope_error_mm river_x river_y water_z_m course_deg horizontal_m '
          'half_width_m half_length_m surface_faces other_faces plants max_surface_m max_static_m max_plants_m '
          'min_margin_m closest_s_m hover_reach_m rotor_side_m tail_m min_margin_with_heave_bound_m',
          [[*np.round([*field,centre,tilt,dev*1000.,*river,a[7],np.degrees(a[9]),s[-1]],6),
            WIDTH,REAR,*tested,*np.round([*top.max(1),margin.min(),s[margin.argmin()],*a[12:15],margin.min()-.052],6)]])
    table(out/'rotor-survey-shots.csv',
          'shot frames_120hz first_m last_frame_m first_z_m last_frame_z_m max_drift_m max_heave_m '
          'min_frame_margin_m closest_s_m',
          [[k,n,*np.round(values,6)] for k,n,*values in cuts])
    rows = []
    for i in range(len(margin)):
        rows.append([*np.round([s[i],s[i+1],z[i],z[i+1]],6),
                     *(round(x,6) if np.isfinite(x) else "" for x in top[:,i]),round(margin[i],6)])
    table(out/'rotor-survey-profile.csv',
          'from_m to_m skids_from_m skids_to_m surface_m static_m plants_m margin_m',rows)
    offset = np.linspace(-a[12],a[12],len(shore))
    hover = river+offset[:,None]*axis[::-1]*[-1.,1.]
    table(out/'rotor-survey-hover.csv','offset_m x_m y_m shore_m bridge_min_m',
          np.round(np.c_[offset,hover,shore,bridge],6))
    draw(out/'Flight.png',world,a,s,z,top,margin,shore,bridge,boundary,pitch,cuts)


def draw(file,world,a,s,z,top,margin,shore,bridge,boundary,pitch,cuts):
    from PIL import Image,ImageDraw,ImageFont
    bg,panel,road,river = '#0b1720','#102432','#253e4d','#155476'
    white,pale,mint,blue,gold = '#fffaf1','#b4cbd8','#80e5c5','#75cfff','#ffc076'
    scale = 2
    img = Image.new('RGB',(1280*scale,910*scale),bg)
    canvas = ImageDraw.Draw(img)
    def label(x,y,msg,size,ink=white,bold=False,anchor='la',outline=False):
        font = ImageFont.truetype('DejaVuSans-Bold.ttf' if bold else 'DejaVuSans.ttf',size*scale)
        canvas.text((x*scale,y*scale),msg,ink,font,anchor=anchor,stroke_width=3 if outline else 0,stroke_fill=panel)
    def metres(value,places=2):
        return f"{value:.{places}f}".replace('.',',')
    label(32,20,'88    /    ВЕРТУШКА',25,gold,True)
    label(1248,26,'Стадион — Кубена    /    '+metres(s[-1],1)+' м по прямой',19,pale,False,'ra')
    area = Image.new('RGB',(918*scale,496*scale),panel)
    graph = ImageDraw.Draw(area)
    # Восток вверх, север вправо. Одинаковый масштаб обеих осей.
    def at(p):
        return (round((64-(p[0]+430)*1.1)*scale), round((46+(p[1]+365)*1.1)*scale))
    graph.polygon([at(p) for p in boundary],river)
    for r in world["roads"]:
        graph.line([at(p) for p in np.array(r)*.01],road,4*scale,joint='curve')
    for tri in pitch:
        graph.polygon([at(p) for p in tri],'#276357')
    field,water,park = a[2:4],a[5:7],a[0:2]
    graph.line([at(field),at(water)],'#1e544f',round(2.2*WIDTH*scale))
    graph.line([at(field),at(water)],mint,3*scale)
    for p,col in ((field,mint),(water,blue),(park,gold)):
        x,y = at(p)
        graph.ellipse((x-16,y-16,x+16,y+16),col,bg,width=4)
    img.paste(area,(0,72*scale))
    label(34,98,'Север    →',16,pale)
    label(32,420,'Стоянка',17,gold,True,outline=True)
    label(198,504,'Стадион',19,white,True,outline=True)
    label(695,134,'Кубена',19,blue,True,outline=True)
    label(805,95,'Зависание',16,white,True,outline=True)
    label(742,77,'Мост',14,pale,False,'ra',True)
    label(35,532,'Временная площадка на поле',15,pale)
    label(950,101,'Полоса проверки',20,white,True)
    for i,(txt,value) in enumerate([
        ('Ширина вдоль маршрута',metres(WIDTH*2,0)+' м'),
        ('Смещение над водой','±'+metres(a[12],1)+' м'),
        ('До берега от центра борта',metres(shore.min())+' м'),
        ('До моста по оси Y','≥ '+metres(bridge.min())+' м'),
        ('Высота над водой',metres(z[-1]-a[7],0)+' м')]):
        label(950,151+i*78,txt,16,pale)
        label(950,175+i*78,value,24,mint if i<2 else blue,True)
    label(32,589,'Высота полозьев, м',19,mint,True)
    label(342,592,'Верх препятствий',16,gold)
    label(622,592,'Фрагменты в кадре',16,blue)
    label(1246,590,'С учётом качки    ≥ '+metres(np.floor((margin.min()-.052)*100)/100)+' м',18,white,True,'ra')
    def pos(x,h):
        return (round((68.+1144.*x/s[-1])*scale),round((807.-4.2*h)*scale))
    for height in [0,10,20,30,40]:
        l,r = pos(0.,height),pos(s[-1],height)
        canvas.line([l,r],road,2)
        label(52,l[1]/scale,str(height),14,pale,False,'rm')
    for dx in [0,100,200,300,400,500,600,s[-1]]:
        label(pos(dx,0)[0]/scale,827,f'{dx:.0f} м',14,pale,False,'ma')
    bound = [(pos(s[j],h),pos(s[j+1],h)) for j,h in enumerate(top.max(0))]
    line = [p for pair in bound for p in pair]
    canvas.polygon([pos(0.,-3),*line,pos(s[-1],-3)],'#564536')
    canvas.line(line,gold,3)
    canvas.line([pos(0.,a[4]),*[pos(x,h) for x,h in zip(s,z)]],mint,6)
    for row in cuts:
        canvas.line([pos(x,44) for x in row[2:4]],blue,7)
    label(32,861,'Статические сетки P35M. Вне UE, без ветра и трафика.',15,pale)
    label(1248,861,'© участники OpenStreetMap, ODbL 1.0    /    Tests/RotorSurvey.py',15,pale,False,'ra')
    img.resize((1280,910),Image.Resampling.LANCZOS).save(file,optimize=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("data",type=Path)
    cli.add_argument("out",type=Path)
    args = cli.parse_args()
    world = json.loads((args.data/'runtime/world.json').read_bytes())
    with TemporaryDirectory() as folder:
        result = survey(args.data,world,Path(folder))
    args.out.mkdir(parents=True,exist_ok=True)
    output(args.out,world,*result)


if __name__=='__main__':
    main()
