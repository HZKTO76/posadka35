"""Кч4-276, C3. Фронтальные пропорции по фото С. Болашенко от 03.06.2005.
https://commons.wikimedia.org/wiki/File:Locomotive_in_Kharovsk.jpg (CC BY-SA 3.0).
Из unreal/ после экспорта KharovskLocomotive.cpp, нужны NumPy и с --photo Pillow
python -B Tests/LocomotiveFace.py --meshes Saved/EngineSurvey/Preview/After [--photo JPEG] [--fixed]

Радиус коробки 660 мм взят из модели. Один снимок без EXIF позволяет оценить
отношения размеров, но не глубины, фокусное расстояние и реальный масштаб.
Оценка в пикселях учитывает размытость, перекрытия и асимметрию звезды.
© Участники OpenStreetMap, ODbL 1.0. Проверка P35M вне движка.
"""
import argparse
import hashlib
from pathlib import Path
import numpy as np
from KharovskLocomotive import PHOTO, need
from KharovskScale import save
from StationSash import read, faces

RADIUS = 660.
# Исходный кадр 600×800. По часовой стрелке от верхней вершины, включая вырезы.
STAR = np.array([(276,239), (294,284), (338,286), (307,309), (328,358),
                 (281,329), (236,357), (252,308), (216,287), (260,284)])


def directions(n):
    a = np.arange(n)*2*np.pi/n
    return np.column_stack((np.sin(a), np.cos(a)))


def circle(p):
    x,y = p.T
    a,b,c = np.linalg.lstsq(np.column_stack([2*x,2*y,np.ones_like(x)]),x*x+y*y,rcond=None)[0]
    return np.array([a,b]), np.sqrt(c+a*a+b*b)


def reference(photo):
    center, radius, lid = np.array([274.866,321.228]), 118.675, 99.617
    d = STAR-STAR.mean(0)
    lengths = np.linalg.norm(d,axis=1)
    if photo:
        from PIL import Image
        need(hashlib.sha256(photo.read_bytes()).hexdigest()==PHOTO, 'photo revision')
        with Image.open(photo) as im:
            rgb = np.asarray(im,dtype=float)
        red,green = rgb[:,:,0],rgb[:,:,1]
        def edge(mask, seed, start, stop):
            # 360 радиальных проб. Не принимаем за обод прижимы и рычаги.
            angles = directions(360)
            r = np.arange(start,stop,.1)
            x,y = np.rint(seed+angles[:,None,:]*r[None,:,None]).astype(int).transpose(2,0,1)
            hit = mask[y,x]
            ok = hit.any(1) & ~hit[:,-1]
            p = seed+angles[ok]*np.max(hit[ok]*r,axis=1)[:,None]
            for _ in range(2):
                q,rad = circle(p)
                p = p[abs(np.linalg.norm(p-q,axis=1)-rad)<3.5]
            need(len(p)>270,'insufficient circle coverage')
            return q,rad
        c,r = edge(red-green>50, [275,322],108,126)
        _,w = edge((green>110)&(abs(red-green)<30),[275,320],94,109)
        need(np.linalg.norm(c-center)<.5 and abs(r-radius)<.5 and abs(w-lid)<.5, 'ring colour boundary')
        for step in (-5,5):
            x,y = np.rint(STAR+step*d/lengths[:,None]).astype(int).T
            need(np.all((red[y,x]-green[y,x]>30)==(step<0)), 'star outline')
    x,y = (STAR.mean(0)-center)*[1,-1]
    outer,inner = lengths.reshape(5,2).mean(0)
    return np.array([radius,lid,radius-lid,outer,inner,x,y])


def boundary(tri, rays, lo, hi, select=max):
    # Пересекаем лучи в плоскости VZ с рёбрами реальных треугольников.
    a = tri.reshape(-1,2)
    b = np.roll(tri,1,axis=1).reshape(-1,2)
    result = []
    for d in rays:
        n = np.array([-d[1],d[0]])
        u,v = a@n,b@n
        k = (u<0)!=(v<0)
        t = (a[k]+(b[k]-a[k])*(u[k]/(u[k]-v[k]))[:,None])@d
        result.append(select(t[(t>lo)&(t<hi)],default=0.))
    return np.array(result)


def dimensions(folder,fixed):
    # U вдоль котла от передка к кабине, V вправо на снимке. Начало в B2381.
    s,c = np.sin(3.131), -np.cos(3.131)
    axes = np.array([[-s,c,0],[-c,-s,0],[0,0,1]])
    tris, colors = [], []
    for mi,v,f in read(folder/'city_18.p35'):
        if mi not in (66,71):
            continue
        pos = (np.frombuffer(v,'<f4').reshape(-1,9)[:,:3]-[7630.,7240.,370.1324 if fixed else 335.1324])@axes.T*10
        rgb = np.frombuffer(v,'u1').reshape(-1,36)[:,32:35]
        ids = np.asarray(faces(f))
        selected = (pos[:,0]<-3570)&(pos[:,0]>-4000)&(np.linalg.norm(pos[:,1:],axis=1)<710)
        group = ids[selected[ids].all(1)]
        tris.extend(pos[group,1:])
        colors.extend(rgb[group].mean(1))
    tri = np.asarray(tris)
    red,g,b = np.asarray(colors).T
    paint = (red>65)&(red>1.45*g)&(red>1.45*b)
    white = (np.minimum(g,b)>110)&(abs(red-g)<40)
    r = np.linalg.norm(tri,axis=2)
    symbol = tri[paint&(r.max(1)<495)]
    need(len(symbol)>0,'red star not found')
    annulus = tri[paint&(r.min(1)>495)]
    # Не берём наружные заклёпки за радиус коробки. На старом меше
    # красного кольца нет, доступна только плоская крышка чёрного цилиндра.
    p = (annulus if len(annulus) else tri).reshape(-1,2)
    shell = p[(np.linalg.norm(p,axis=1)>630)&(np.linalg.norm(p,axis=1)<670)]
    need(len(shell)>10,'no smokebox')
    center, radius = circle(shell[(shell@directions(180).T).argmax(0)])
    # Минимальный охват по хордам отделяет круг от редкого многоугольника
    # с тем же описанным радиусом. Прижимы могут увеличить лишь часть проб.
    minimum = min(boundary(tri-center,directions(180),600.,700.))
    # Видимая красная полоса без чёрного уплотнителя.
    outside = np.median(boundary(annulus-center,directions(72),495.,680.))
    inside = np.median(boundary(annulus-center,directions(72),495.,680.,min))
    lid = np.median(boundary(tri[white]-center,directions(72),495.,610.))
    tips = symbol.reshape(-1,2)
    middle = tips[(tips@directions(5).T).argmax(0)].mean(0)
    radii = boundary(symbol-middle,directions(10),5.,450.)
    need((radii>0).all(),'star rays')
    outer,inner = radii.reshape(5,2).mean(0)
    print('Ring center offset, mm',center,'star rays, mm',np.round(radii,2))
    return [radius,lid or np.nan,outside-inside if inside and outside else np.nan,outer,inner,*(middle-center),minimum]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--meshes',type=Path,required=True)
    parser.add_argument('--photo',type=Path)
    parser.add_argument('--out',type=Path)
    parser.add_argument('--fixed',action='store_true')
    args = parser.parse_args()
    ref = reference(args.photo)
    labels = ('box_radius','lid_radius','red_width','star_outer','star_inner','star_right','star_up','box_min')
    rows = []
    for k,q,err,v in zip(labels,np.r_[ref,ref[0]],(2,3,4,6,3,5,4,2),dimensions(args.meshes,args.fixed)):
        target = q/ref[0]*RADIUS
        diff = v/RADIUS*ref[0]-q
        result = f'{v:.1f} mm, delta {diff:+.2f} px' if np.isfinite(v) else 'absent'
        print(f'{k} {q:.2f} ±{err} px, target {target:.1f} mm, P35M {result}')
        rows.append([k,*[round(float(t),5) if np.isfinite(t) else '' for t in (q,err,q/ref[0],target,v,diff)],
                     int(abs(diff)<=err)])
    if args.out:
        args.out.mkdir(exist_ok=True,parents=True)
        save(args.out/'Face.csv','measure photo_px tolerance_px ratio nominal_mm mesh_mm delta_px in_band',rows)
    if args.fixed:
        need(all(r[-1] for r in rows),'measurements outside image tolerances')


if __name__=='__main__':
    main()
