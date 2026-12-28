"""Проверка Кч4-276 на полной геометрии после PosadkaBake и StreetLamps.

Из unreal/ c NumPy — python -B Tests/Kch4Contact.py Saved/Kch4/Mechanism
Все измерения в мм. Положение определяют плоскость постамента и ось B2381.
Фиксируем размеры модельной реконструкции, без заявления о натурной съёмке.
"""
import argparse
import json
import math
from pathlib import Path
import numpy as np

from KharovskPoints import sections
from KharovskReference import DATA,ROOT
from KharovskScale import save


def check(ok,why):
    if not ok:
        raise ValueError('Kch4: '+str(why))


def near(actual,target,tol=.02):
    check(np.max(np.abs(np.array(actual)-np.array(target)))<tol,(actual,target))


def load(folder):
    # Выбор по секциям и плоскостям, без индексов новых граней механизма.
    meshes={}
    for _,m,v,f in sections({'mesh':'city_18','center':[0,0,0]},folder):
        if m in (68,70,71):
            meshes[m]=np.array(v)[np.array(f)]*1000.
    slab=meshes[70][-10:].reshape(-1,3)
    base=(slab.min(0)+slab.max(0))/2
    base[2]=slab[:,2].max()
    near(base,[76300.,72400.,1801.3241])
    angle=json.loads((DATA/'osm.json').read_bytes())['B'][2381][4]
    s,c=math.sin(angle),math.cos(angle)
    frame=np.array([[-s,-c,0],[c,-s,0],[0,0,1.]])
    near(np.ptp((slab-base)@frame.T,axis=0),[12000.,3200.,1000.],.06)
    return [(meshes[m]-base)@frame.T for m in (71,68)]


def select(g,lo,hi):
    return g[((g.min(1)>=np.array(lo)-.05)&(g.max(1)<=np.array(hi)+.05)).all(1)]


def circle(strip,count):
    # Аппроксимация фактических рёбер в плоскости колеса независимо от
    # ожидаемой оси. Проверяем и число граней, и шаг по всей окружности.
    check(len(strip)==count*2,('strip',len(strip),count*2))
    p=np.unique(strip.reshape(-1,3),axis=0)
    check(len(p)==count*2,('points',len(p)))
    xz=p[:,[0,2]]
    local=xz-xz.mean(0)
    a,b,d=np.linalg.lstsq(np.column_stack((2*local,np.ones(len(p)))),
                          (local**2).sum(1),rcond=None)[0]
    center=np.array([a,b])+xz.mean(0)
    radius=math.sqrt(d+a*a+b*b)
    residual=np.max(np.abs(np.linalg.norm(xz-center,axis=1)-radius))
    check(residual<.01,('radial deviation',residual))
    side=xz[p[:,1]<p[:,1].mean()]-center
    phase=np.sort(np.arctan2(side[:,1],side[:,0]))
    near(np.diff(np.r_[phase,phase[0]+2.*math.pi]),2.*math.pi/count,.0003)
    return center,radius,residual


def strip(g,x,h,left,right,half,count):
    tri=select(g,[x-half,left,h-half],[x+half,right,h+half])
    tri=tri[(tri[:,:,1].min(1)<left+.05)&(tri[:,:,1].max(1)>right-.05)]
    tri=tri[np.linalg.norm(tri[:,:,[0,2]]-[x,h],axis=2).min(1)>half-2.]
    return tri,circle(tri,count)


def section(line,x):
    # Точное сечение рельса через ось. Для всех граней, пересекающих
    # плоскость, берём точки на рёбрах и отбрасываем дубликаты.
    a=line.reshape(-1,3)
    b=np.roll(line,1,axis=1).reshape(-1,3)
    keep=((a[:,0]<x)!=(b[:,0]<x))
    a,b=a[keep],b[keep]
    t=(x-a[:,0])/(b[:,0]-a[:,0])
    return np.unique(a+(b-a)*t[:,None],axis=0)


def underside(frame,u,v):
    q=frame[:,:,:2]-[u,v]
    p=np.roll(q,1,axis=1)
    area=q[:,:,0]*p[:,:,1]-q[:,:,1]*p[:,:,0]
    hit=frame[(area.min(1)>=0)|(area.max(1)<=0)]
    check(len(hit)>0,'missing pocket')
    return hit[:,:,2].min()


def run(folder):
    body,links=load(folder)
    rows=[]
    for label,x in enumerate([600.,-500.,-1600.,-2700.]):
        shaft=select(body,[x-53,-346,367],[x+53,346,473])
        through=shaft[(shaft[:,:,1].min(1)<-200)&(shaft[:,:,1].max(1)>200)]
        axis,r,_=circle(through,24)
        near([*axis,r],[x,420,52])
        phases=[]
        edges=[]
        for side in [1.,-1.]:
            g=body*[1,side,1]
            rod=links*[1,side,1]
            rail=select(g,[-5801,340,-1],[5801,490,121])
            rail=rail[np.ptp(rail[:,:,0],axis=1)>11000.]
            # Ширина колеи по внутренним рабочим граням, не по осям рельсов.
            inside=select(rail,[-5801,374,98],[5801,376,116])
            check(len(inside)==2,'inside rail')
            edge=section(inside,axis[0])[:,1].mean()
            edges.append(edge)
            head=section(rail,axis[0])
            high=head[:,2].max()
            top=head[head[:,2]>=high-.01,1]
            near([edge,high,top.min(),top.max()],[375,120,380,450])
            tread,(center,radius,err)=strip(g,x,420,370,465,301,64)
            flange,(fc,fr,_)=strip(g,x,420,350,360,321,64)
            near([*center,radius,*fc,fr],[x,420,300,x,420,320])
            low=tread[:,:,2].min()
            contact=tread[tread[:,:,2]<low+.01]
            width=min(top.max(),contact[:,1].max())-max(top.min(),contact[:,1].min())
            near([low-high,width],[0.,70.])
            near(contact[:,0],axis[0])
            ceiling=select(g,[-3100,320,759],[960,500,761])
            gap=underside(ceiling,axis[0],355.)-flange[:,:,2].max()
            near(gap,20.)
            offset=np.array([0.,-125.]) if side>0 else np.array([125.,0.])
            expected=axis+offset
            stud=select(g,[expected[0]-30,485,expected[1]-30],
                          [expected[0]+30,567,expected[1]+30])
            stud=stud[np.ptp(stud[:,:,1],axis=1)>58.]
            pin,pin_r,_=circle(stud,24 if len(stud)==48 else 20)
            _,(eye,eye_r,_)=strip(rod,*expected,526,562,57,24)
            near([*pin,pin_r,*eye,eye_r],[*expected,29.,*expected,56.])
            concentric=max(math.dist(axis,center),math.dist(axis,fc),math.dist(pin,eye))
            check(concentric<.01,('alignment',concentric))
            phases.append(pin-axis)
            rows.append([label,'A' if side>0 else 'B',*map(float,[*axis,2*radius,err,
                         edge,high,low-high,width,gap,math.dist(pin,axis),concentric])])
        angle=math.degrees(math.acos(np.dot(*phases)/np.prod(np.linalg.norm(phases,axis=1))))
        gauge=sum(edges)
        near([gauge,angle],[750.,90.])
        for row in rows[-2:]:
            row.extend([gauge,angle])
    return rows


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mechanism',type=Path)
    cli.add_argument('--out',type=Path,default=ROOT/'Saved/Kch4/Contact.csv')
    args=cli.parse_args()
    rows=run(args.mechanism)
    args.out.parent.mkdir(parents=True,exist_ok=True)
    save(args.out,'axle side u axis_z diameter radius_error inside head_z wheel_gap '
         'contact_span flange_clearance crank_radius center_error gauge phase_deg',
         [row[:2]+[round(float(x),5) for x in row[2:]] for row in rows])
    for name,i in [('gauge',13),('diameter',4),('wheel gap',8),('contact span',9),
                   ('flange clearance',10),('axis error',12),('phase degrees',14)]:
        values=[r[i] for r in rows]
        print(name,round(min(values),5),round(max(values),5))


if __name__=='__main__':
    main()
