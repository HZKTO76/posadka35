"""Парк у Пушкина, 9, C3. Проверка исходных P35M до PosadkaBake.

Из unreal/ после RestoreData с NumPy:
python -B Tests/KharovskLocomotive.py [--out Saved/EngineSurvey/Audit]
Дополнительная проверка фотографии с Pillow и сохранённых страниц:
--photo Locomotive_in_Kharovsk.jpg --commons profile.html --article ru.html
Сетевых запросов нет. © участники OpenStreetMap, ODbL 1.0. Снимок
Сергея Болашенко, 03.06.2005, CC BY-SA 3.0, в отчёт не копируется.
"""
import argparse
import hashlib
import html
import json
import math
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as XML

import numpy as np

from KharovskPoints import cell
from KharovskReference import DATA, OSM, ROOT
from KharovskScale import calibration, save

CITY, DECO = 'city_18', 'detail_18'
HASH = {CITY: '75a10b581e55ef81056f0192128442a5e72cfb30eebafbfc770ec25467a8927b',
        DECO: 'd619eeb554213d6ae525e4972e91c26743cfe1480eeb0d602881a473d789fec5'}
PHOTO = 'b04a57fa520851f4c475d054621876fd671ac0607d1e0f5e7b7d266c30b1f654'
# Индексы секций и треугольников исходных P35M с нуля. Обе границы включены.
HOUSE = {
    CITY: ((3,70,5994,6025), (5,65,54,63), (6,66,7459,7502), (8,67,178,187),
           (8,67,304,311), (11,76,96,127), (12,64,300,311)),
    DECO: ((3,66,192,255), (3,66,29738,30057), (4,1,54,71), (4,1,514,525),
           (6,71,19980,20041), (7,76,3578,3609), (11,70,11672,11715),
           (23,67,678,827), (23,67,1126,1261), (24,81,78,103))}
TRAIN = {
    CITY: ((3,70,7908,7917), (6,66,10070,10121), (10,71,942,2431),
           (14,68,342,365), (18,84,0,3), (19,143,0,11))}
PARTS = [(3,7908,7917,'plinth'), (6,10070,10081,'cab'), (6,10082,10093,'cab_roof'),
         (6,10094,10105,'tender'), (6,10106,10111,'front_tab'), (6,10112,10121,'star'),
         (10,942,951,'rail_A'), (10,952,961,'rail_B'), (10,962,1003,'boiler'),
         (10,1004,1045,'smokebox'), (10,1046,1057,'frame'), (10,1058,1153,'upper'),
         (10,1778,1787,'side_A'), (10,2412,2421,'side_B'), (10,2422,2431,'beam'),
         (14,342,353,'rod_A'), (14,354,365,'rod_B'), (18,0,1,'glass_A'), (18,2,3,'glass_B'),
         (19,0,11,'coal')]
for side, offset in (('A',1154), ('B',1788)):
    for k in range(4):
        j = offset+156*k
        PARTS.extend(((10,j,j+143,f'wheel_{side}{k}'), (10,j+144,j+155,f'hub_{side}{k}')))


def need(test, what):
    if not test:
        raise ValueError('C3: '+str(what))


def nums(values):
    return [round(float(v), 6) for v in values]


def source(args, reg, coords, city):
    rows, refs = [], []
    doc = XML.parse(OSM).getroot()
    for wid,version,date,index in [(157912592,'7','2023-08-26T23:19:29Z',2381),
                                   (157912600,'2','2019-06-07T12:05:14Z',1872)]:
        way = next(w for w in doc.iter('way') if int(w.get('id')) == wid)
        tags = {t.get('k'):t.get('v') for t in way.iter('tag')}
        ids = [int(x.get('ref')) for x in way.iter('nd')]
        need(way.get('version')==version and way.get('timestamp')==date
             and len(ids)==5 and ids[0]==ids[-1],wid)
        if index==2381:
            need(tags['building']=='yes' and tags['historic']=='memorial'
                 and 'Кч4-276' in tags['name'] and index not in city['X'],tags)
        else:
            need(tags['addr:street']=='улица Пушкина' and tags['addr:housenumber']=='9',tags)
        refs.append([f'OSM {wid}',date,'ODbL 1.0','OpenStreetMap contributors',
                     f'https://www.openstreetmap.org/way/{wid}/history/{version}',
                     'https://www.openstreetmap.org/copyright','k.osm', ''])
        original = np.array([reg.original(*coords[j]) for j in ids[:-1]])@np.array([[0,-1],[1,0]])
        metric = np.array([reg.metric(*coords[j]) for j in ids[:-1]])
        points = [(i,coords[i],p,q) for i,p,q in zip(ids[:-1],original,metric)]
        center = original.mean(0)
        ordered = sorted((math.dist(center,(b[1],-b[0])),i) for i,b in enumerate(city['B']))
        need(ordered[0][1]==index and ordered[0][0]<.1 and ordered[1][0]>10,ordered[:2])
        b = city['B'][index]
        lengths = np.linalg.norm(np.roll(original,1,axis=0)-original,axis=1)
        need(max(abs(a-c) for a,c in zip(sorted(lengths), sorted(b[2:4]*2)))<.1,b)
        for j,ll,p,q in points+[('center',('',''),center,metric.mean(0))]:
            rows.append([wid,version,date,index,j,*ll,*nums([*p,*q,b[1],-b[0],
                         math.dist(p,(b[1],-b[0])),math.dist(q,(b[1],-b[0]))])])
        if index==2381:
            need(cell(*center)=='C3',center)
            print('C3 original center, short/long sides, B center delta, tangent delta (m)',
                  nums([*center,min(lengths),max(lengths),ordered[0][0],
                        math.dist(metric.mean(0),(b[1],-b[0]))]))
    if args.photo:
        from PIL import Image
        need(hashlib.sha256(args.photo.read_bytes()).hexdigest()==PHOTO,'JPEG SHA-256')
        with Image.open(args.photo) as im:
            need(im.size==(600,800) and im.format=='JPEG' and not im.getexif(),'photo format')
            im.load()
    license_url = 'https://creativecommons.org/licenses/by-sa/3.0/'
    url = 'https://upload.wikimedia.org/wikipedia/commons/9/95/Locomotive_in_Kharovsk.jpg'
    raw = {}
    for label,f,revision in (('Commons',args.commons,1188760117),('article',args.article,156407718)):
        if not f:
            continue
        page = f.read_text(encoding='utf8')
        plain = ' '.join(html.unescape(re.sub('<[^>]*>', '', page)).split())
        need(re.search(r'"wgRevisionId"\s*:\s*'+str(revision)+r'\b',page),label+' version')
        if label=='Commons':
            need(all(t in page for t in [url,license_url,'2005-06-03','Сергей Болашенко',
                                         'Кч4-276 (заводской номер 2291)']),label)
        else:
            need('Кч4-276 (сквер у д. 9 по ул. Пушкина)' in plain,label)
        raw[label]='verified'
    refs.extend([['photo','2005-06-03','CC BY-SA 3.0','Сергей Болашенко',url,license_url,
                  'verified' if args.photo else 'not checked',PHOTO],
                 ['description','1188760117','','Wikimedia Commons',
                  'https://commons.wikimedia.org/w/index.php?oldid=1188760117','',
                  raw.get('Commons','not checked'),''],
                 ['address only','156407718','','Wikipedia contributors',
                  'https://ru.wikipedia.org/w/index.php?oldid=156407718','',
                  raw.get('article','not checked'),'']])
    save(args.out/'Sources.csv','source date_or_revision license author url license_url check sha256',refs)
    save(args.out/'Coordinates.csv','way version date B node lat lon original_x_m original_y_m '
         'tangent_x_m tangent_y_m B_x_m B_y_m delta_original_to_B_m delta_tangent_to_B_m',rows)


def sections(name,center):
    raw = (DATA/'meshes'/(name+'.p35')).read_bytes()
    magic,version,count = struct.unpack_from('<4sII',raw)
    need((magic,version)==(b'P35M',1),name)
    if name in HASH:
        need(hashlib.sha256(raw).hexdigest()==HASH[name],name+' changed')
    off = 12
    for s in range(count):
        m,n,k = struct.unpack_from('<III',raw,off)
        off += 12
        xyz = np.frombuffer(raw,'<f4',n*9,off).reshape(n,9)[:,:3]
        faces = np.frombuffer(raw,'<u4',k,off+36*n).reshape(-1,3)
        off += 36*n+4*k
        need((not k or faces.max()<n) and np.isfinite(xyz).all(),(name,s))
        yield s,m,(xyz+np.array(center,dtype=float))/100,faces
    need(off==len(raw),name+' length')


def axes(city,world):
    e,s,w,h,a = city['B'][2381][:5]
    origin = np.array([s,-e,0.])
    u,v=math.sin(a),math.cos(a)
    basis = np.array([[-u,-v,0],[v,-u,0],[0,0,1.]])
    tile = next(t for t in world['tiles'] if t['mesh']==CITY)
    need(tile['deco']==DECO and tile['center']==[13000,-65000,0],CITY)
    _,m,p,f = next(row for row in sections(CITY,tile['center']) if row[0]==3)
    base = p[f[7908:7918].ravel()]
    center=(base.min(0)+base.max(0))/2
    center[2]=base[:,2].max()
    axis=base[1]-base[0]
    axis[2]=0
    axis/=np.linalg.norm(axis)
    if axis[1]<0:
        axis=-axis
    train=np.array([axis,[-axis[1],axis[0],0],[0,0,1.]])
    ext=np.ptp((base-center)@train.T,axis=0)
    need(m==70 and np.allclose(ext,[12.,3.2,1.],atol=1e-5),ext)
    print('old plinth center, axis, center difference (m), axis difference (degrees)',
          nums([*center,*axis[:2],math.dist(center[:2],origin[:2]),
                math.degrees(math.acos(axis@basis[0]))]))
    return {'B2381':(origin,basis,np.array([w,h])/2),
            'relocation_test':(origin,basis,ext[:2]/2),
            'old_plinth':(center,train,ext[:2]/2)}


def clip(p,half):
    # Отсечение по полуплоскостям сохраняет Z даже на вертикальных стенках.
    for axis,sign in [(0,1),(0,-1),(1,1),(1,-1)]:
        q=[]
        for a,b in zip(p,p[1:]+p[:1]):
            x,y=half[axis]-sign*a[axis],half[axis]-sign*b[axis]
            if x>=0:
                q.append(a)
            if (x>=0)!=(y>=0):
                q.append(a+(b-a)*x/(x-y))
        p=q
    return p


def distances(p,half):
    # Кратчайшее расстояние от полного треугольника/отрезка до прямоугольника в XY.
    # При разделении минимум достигается между вершиной и ребром. Пересечения
    # проверяются отдельно, включая спроецированные на прямую вертикальные стены.
    a=p[:,:,:2]
    b=np.roll(a,1,axis=1)
    d=b-a
    d2=np.maximum((d*d).sum(2),1e-24)
    dist2=(np.maximum(np.abs(a)-half,0)**2).sum(2).min(1)
    for corner in np.array([[1,1],[1,-1],[-1,1],[-1,-1]])*half:
        r=corner-a
        t=np.clip((r*d).sum(2)/d2,0,1)
        dist2=np.minimum(dist2,((r-d*t[:,:,None])**2).sum(2).min(1))
    ids=np.where((dist2>0)&((a.min(1)<=half)&(a.max(1)>=-half)).all(1))[0]
    for i in ids:
        if clip(list(p[i]),half):
            dist2[i]=0.
    return np.sqrt(dist2)


def groups(seq):
    ids=np.asarray(seq)
    if len(ids):
        yield from np.split(ids,np.where(np.diff(ids)!=1)[0]+1)


def extents(v):
    return nums([*v.min(0),*v.max(0)])


def describe(args,zones,tile,materials):
    rows,parts,contact,shape=[],[],[],{}
    for object_name,table,zone in [('house',HOUSE,'B2381'),('train',TRAIN,'old_plinth')]:
        center,frame,_=zones[zone]
        for name,ranges in table.items():
            for s,m,v,f in sections(name,tile['center']):
                spans=[(a,b) for section,mi,a,b in ranges if section==s and mi==m]
                if not spans:
                    continue
                mask=np.zeros(len(f),dtype=bool)
                for a,b in spans:
                    mask[a:b+1]=True
                vertices=np.unique(f[mask])
                shared=np.intersect1d(vertices,f[~mask])
                need(not len(shared),(name,m,object_name,'shared vertices',shared[:4]))
                local=(v-center)@frame.T
                for a,b in spans:
                    idx=np.unique(f[a:b+1])
                    rows.append([object_name,name,s,m,len(f),len(v),a,b,b-a+1,len(idx),
                                 idx.min(),idx.max(),len(shared),*extents(local[idx]),*extents(v[idx]),
                                 'QueryOnly' if name==CITY else 'NoCollision',
                                 materials[m]['type'],materials[m].get('base',''),materials[m].get('normal','')])
                if object_name=='house' and name==CITY and m==76:
                    for i in (96,98,100,102):
                        wall=local[f[i:i+2].ravel()]
                        axis=1 if i<100 else 0
                        need(np.ptp(wall[:,axis])<.0001 and wall[:,2].min()<2<wall[:,2].max(),i)
                        contact.append([i,i+1,'UV'[axis],*extents(wall)])
                if object_name=='train':
                    mask2=np.zeros_like(mask)
                    for sec,a,b,label in sorted(PARTS):
                        if sec!=s:
                            continue
                        need(not mask2[a:b+1].any(),label+' overlap')
                        mask2[a:b+1]=True
                        pts=local[f[a:b+1].ravel()]
                        shape[label]=pts
                        parts.append([label,s,m,a,b,b-a+1,*extents(pts)])
                    need((mask==mask2).all(),'train partition')
    need([sum(r[8] for r in rows if r[:2]==key) for key in
         [['house',CITY],['house',DECO],['train',CITY]]]==[148,864,1592],'manifest')
    limits='u_min v_min z_min u_max v_max z_max'
    save(args.out/'Geometry.csv','object mesh section mi all_tri all_v first last count unique_v '
         'min_v max_v shared_v '+limits+' x0 y0 z0 x1 y1 z1 collision type base normal',rows)
    save(args.out/'Parts.csv','part section mi first last count '+limits,parts)
    save(args.out/'Walls.csv','first last normal_axis '+limits,contact)
    wheel=[]
    for side in 'AB':
        rail=shape['rail_'+side]
        edge=np.abs(rail[:,1]).max()
        top=rail[:,2].max()
        for k in range(4):
            p=shape[f'wheel_{side}{k}']
            gap=np.abs(p[:,1]).min()-edge
            need(gap>.059 and .05<p[:,2].min()<.053,'review rail contact')
            wheel.append([side,k,*nums([edge,top,gap,p[:,2].min(),p[:,2].min()-top])])
    save(args.out/'Rail.csv','side axle rail_outer_m rail_top_m gap_xy_m wheel_bottom_m dz_m',wheel)
    print('house 148 solid + 864 visual, train 1592 solid, no shared vertices')
    print('lateral wheel gap range (m)',min(r[4] for r in wheel),max(r[4] for r in wheel))


def surroundings(args, zones, city, world, materials):
    nearby, terrain, hits, crowns, heights = {}, [], [], [], {}
    totals = dict(mesh=0,faces=0,plants=0,trunks=0)
    anchor = zones['B2381'][0][:2]

    def record(zone,kind,d,mesh,section=-1,m=-1,index=-1):
        key=(zone,kind)
        if key not in nearby or d<nearby[key][0]:
            nearby[key]=(float(d),mesh,section,m,int(index))

    # 60 м от B достаточно для поиска соседей в 30 м от обоих прямоугольников.
    # Отсев по фактическим вершинам каждого чанка, а не по центру тайла.
    for tile in world['tiles']:
        for key in ('mesh','deco'):
            name=tile[key]
            if not name:
                continue
            totals['mesh']+=1
            for s,m,p,f in sections(name,tile['center']):
                totals['faces']+=len(f)
                if not len(f) or np.any(p[:,:2].min(0)>anchor+60) or np.any(p[:,:2].max(0)<anchor-60):
                    continue
                labels=np.full(len(f),'solid' if key=='mesh' else 'visual',dtype='U10')
                if key=='mesh' and m==78:
                    labels[:]='ground'
                if materials[m].get('roadSurface') in {'road','dirt'}:
                    labels[:]='road'
                for label,table in (('train',TRAIN),('house',HOUSE)):
                    for section,mi,a,b in table.get(name,()):
                        if section==s and m==mi:
                            labels[a:b+1]=label
                for zone,(center,frame,half) in zones.items():
                    q=((p-center)@frame.T)[f]
                    keep=np.flatnonzero(((q[:,:,:2].min(1)<half+30)&(q[:,:,:2].max(1)>-half-30)).all(1))
                    if not len(keep):
                        continue
                    d=distances(q[keep],half)
                    for label in np.unique(labels[keep]):
                        local=np.flatnonzero(labels[keep]==label)
                        j=local[d[local].argmin()]
                        if d[j]<=30:
                            record(zone,str(label),d[j],name,s,m,keep[j])
                        contact=keep[local[d[local]<1.e-7]]
                        for group in groups(contact):
                            hits.append([zone,name,s,m,str(label),group[0],group[-1],len(group)])
                        if label=='ground':
                            for i in contact:
                                poly=clip(list(q[i]),half)
                                if len(poly)<3:
                                    continue
                                xy=np.array(poly)[:,:2]
                                a,b=xy.T
                                area=abs(a@np.roll(b,1)-b@np.roll(a,1))/2
                                z=np.array(poly)[:,2]+center[2]
                                terrain.append([zone,name,s,m,i,area,min(z),max(z)])
                                probe=clip(list(q[i]),np.zeros(2))
                                if probe:
                                    heights[zone]=(int(i),center[2]+probe[0][2])
    for zone,(center,frame,half) in zones.items():
        for cat,lines in (('road_axis',world['roads']), ('L_axis',[r[3] for r in city['L']])):
            points,labels=[],[]
            for i,line in enumerate(lines):
                arr=np.array(line)[:,:2]
                arr=arr/100 if cat=='road_axis' else arr@np.array([[0,-1],[1,0]])
                points.extend(zip(arr[:-1],arr[1:]))
                labels.extend((i,j) for j in range(len(arr)-1))
            d=distances((np.array(points)-center[:2])@frame[:2,:2].T,half)
            j=d.argmin()
            i,edge=labels[j]
            title=city['E'][i][4] if cat=='road_axis' else city['L'][i][0]
            record(zone,cat,d[j],title,i,-1,edge)
        for kind,group in [('lights',[(t['k'],l) for t in world['tiles'] for l in t['lights']]),
                           ('poi',[(t['id'],t['position']) for t in world['poi']]),
                           ('starts',[(t['name'],t['position']) for t in world['starts']])]:
            vals=np.array([p for _,p in group])/100
            pts=(vals-center)@frame.T
            dst=np.linalg.norm(np.maximum(np.abs(pts[:,:2])-half,0),axis=1)
            idx=dst.argmin()
            record(zone,kind,dst[idx],group[idx][0],index=idx)

    # Стволы с QueryOnly имеют капсулы 22 см с масштабом конкретного инстанса.
    # Проекции крон и кустов проверяются отдельно по всем граням nature_*.
    vegetation={}
    for tile in world['tiles']:
        for plant in tile['foliage']:
            name=plant['mesh']
            if name not in vegetation:
                tri=np.concatenate([p[f] for _,_,p,f in sections(name,[0,0,0])])
                vegetation[name]=(tri,np.linalg.norm(tri[:,:,:2],axis=2).max())
            tri,r=vegetation[name]
            vals=np.array(plant['instances'])
            if not len(vals):
                continue
            trunk=plant.get('trunk',False)
            totals['plants']+=len(vals)
            if trunk:
                totals['trunks']+=len(vals)
            for zone,(center,frame,half) in zones.items():
                q=(vals[:,:3]/100-center)@frame.T
                d=np.linalg.norm(np.maximum(np.abs(q[:,:2])-half,0),axis=1)
                if trunk:
                    gap=d-.22*vals[:,4]
                    i=gap.argmin()
                    record(zone,'trunk',gap[i],name,tile['k'],index=i)
                bound=d-r*vals[:,4]
                for i in np.where(bound<6)[0]:
                    a=math.radians(vals[i,3])
                    x,y=math.cos(a),math.sin(a)
                    rot=np.array([[x,-y,0],[y,x,0],[0,0,1]])
                    points=q[i]+vals[i,4]*(tri@(frame@rot).T)
                    dists=distances(points,half)
                    gap=dists.min()
                    if gap<1.e-7:
                        ids=np.where(dists<1.e-7)[0]
                        overlap=np.concatenate([clip(list(points[j]),half) for j in ids])
                        crowns.append([zone,tile['k'],name,i,len(ids),*extents(overlap)])
                        # Старая крона над участком у трубы. Верхние элементы
                        # MI71 1058–1153 уже, остальная часть передка ниже.
                        need(zone=='old_plinth' and overlap[:,1].min()>.45
                             and overlap[:,2].min()>2.88 and overlap[:,0].max()<-2.6,
                             (zone,name,i,'unexpected crown overlap'))
                    if gap<=6:
                        record(zone,'foliage_6m',gap,name,tile['k'],index=i)
    print('P35M scans',totals)
    for zone,(_,_,half) in zones.items():
        bounds=[r for r in terrain if r[0]==zone]
        area=sum(r[5] for r in bounds)
        need(abs(area-4*np.prod(half))<1e-5,(zone,area))
        zlo,zhi=min(r[6] for r in bounds),max(r[7] for r in bounds)
        print(zone,'terrain (m2 and world Z)',nums([area,zlo,zhi]))
        for label in ('road','solid','visual','road_axis','L_axis','trunk','lights','foliage_6m'):
            if (zone,label) in nearby:
                d,name,s,m,j=nearby[zone,label]
                if label!='foliage_6m':
                    need(d>.0001,(zone,label,'overlap'))
                print(' ',label,round(d,4),name,s,m,j)
        need(all(r[4] in ('ground','train' if zone=='old_plinth' else 'house')
                 for r in hits if r[0]==zone),zone+' unexpected object')
    need(set(heights)==set(zones),'terrain at centers')
    base=heights['old_plinth'][1]
    save(args.out/'Ground.csv','zone triangle world_z_m dz_relative_to_old_m',
         [[zone,i,*nums([z,z-base])] for zone,(i,z) in heights.items()])
    save(args.out/'Crowns.csv','zone tile mesh item faces u_min v_min z_min u_max v_max z_max',crowns)
    save(args.out/'Terrain.csv','zone mesh section mi triangle area_m2 z_min_world z_max_world',
         [r[:5]+nums(r[5:]) for r in terrain])
    save(args.out/'Overlap.csv','zone mesh section mi kind first last triangles',hits)
    save(args.out/'Clearance.csv','zone kind distance_xy_m name section_or_line_or_tile mi item',
         [[*key,round(v[0],6),*v[1:]] for key,v in sorted(nearby.items())])


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=ROOT/'Saved/EngineSurvey/Audit')
    for key in ('photo','article','commons'):
        cli.add_argument('--'+key,type=Path)
    args=cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    reg,coords,_,_,_,city,world=calibration()
    materials=json.loads((DATA/'materials.json').read_bytes())
    source(args,reg,coords,city)
    zones=axes(city,world)
    tile=next(t for t in world['tiles'] if t['mesh']==CITY)
    describe(args,zones,tile,materials)
    surroundings(args,zones,city,world,materials)
    print('Original data only. No cooked collision, in-game lighting or field survey.')


if __name__=='__main__':
    main()
