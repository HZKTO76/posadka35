"""P35M portal centres, track head clearances and lamp separation. No cable construction.
From unreal/ after Tests/Platform.cpp, python3 -B Tests/CatenarySurvey.py
© OpenStreetMap contributors, ODbL 1.0. Coordinates come from the project only.
"""
import argparse
import csv
import hashlib
from pathlib import Path

import numpy as np

from CityLinks import interval
from KharovskScale import DATA,ROOT,calibration
from KharovskStation import camera
from NorthPlants import check,parts,write
from PlatformRef import COUNTS,rails

# detail section, first face, first vertex, city section, first face
LAYOUT={10:(5,426,624,10,0),39:(3,568,832,11,96),40:(2,0,0,6,0)}


def save(out,name,fields,rows):
    write(out/(name+'.csv'),fields,([round(float(x),6) if isinstance(x,(float,np.floating)) else x
                                    for x in row] for row in rows))


def load(world,folder,origin,R):
    def data(path,c):
        return [(mi,v+c,f) for mi,v,f in parts(path)]
    for j,(k,face,vertex,r,first) in LAYOUT.items():
        tile=world['tiles'][j]
        center=np.asarray(tile['center'])*.01
        source=folder if j==39 else DATA/'meshes'
        city=data(source/(tile['mesh']+'.p35'),center)
        detail=data(source/(tile['deco']+'.p35'),center)
        mi,v,f=city[r]
        check(mi==71 and len(f)-first==12*sum(COUNTS[j]),'track indices')
        # Repeat the platform checks before reusing the 3D rail heads.
        checked=list(rails((v-origin)@R,f,j))
        span=v[f[first:]].reshape(-1,12,3,3)
        start=span[:,[0,6],:2].mean(2)
        end=span[:,[1,7],1:].mean(2)
        tracks=[]
        for i,row in enumerate(np.split(np.stack((start,end),axis=1),np.cumsum(COUNTS[j])[:-1])):
            nodes=np.concatenate((row[:,0],row[-1:,1]))
            xy=((nodes.mean(1)-origin)@R)[:,:2]
            check(np.max(abs(xy-checked[i][:,0]))<.000001,'different axes')
            tracks.append(nodes)
        mi,v,f=detail[k]
        check(mi==71,'support section')
        frames=[]
        for n in range(5):
            a,b=face+n*36,vertex+n*72
            check(np.array_equal(np.unique(f[a:a+36]),np.arange(b,b+72)),'portal order')
            left,right,beam=v[b:b+72].reshape(3,24,3)
            near,far=left.mean(0),right.mean(0)
            d=far-near
            width=np.linalg.norm(d)
            d/=width
            u=np.array([-d[1],d[0],0])
            basis=np.stack((u,d,[0,0,1]),axis=1)
            check(abs(width-(11.2 if j==10 and n<4 else 28.6))<.0001,'portal width')
            for points,size in [(left,[.28,.20,7.9]),(right,[.28,.20,7.9]),(beam,[.20,width,.35])]:
                check(np.max(abs(np.ptp(points@basis,axis=0)-size))<.0001,'member dimensions')
            bottom=beam[:,2].min()
            check(abs(bottom-left[:,2].min()-7.425)<.0001 and
                  np.max(abs(beam.mean(0)[:2]-(near+far)[:2]/2))<.0001,'beam position')
            frames.append((near,far,d,u,bottom,beam[:,2].max()))
        yield j,center,city,detail,frames,tracks


def intersect(nodes,base,along):
    # Intersection of the portal centre plane with the finite head polylines.
    delta=(nodes-base)@along
    check(np.all(np.diff(delta,axis=0)>0),'track order')
    if delta[0]>0 or delta[-1]<0:return None
    k=max(0,np.searchsorted(delta,0)-1)
    point=nodes[k]-delta[k]/(delta[k+1]-delta[k])*(nodes[k+1]-nodes[k])
    return point,k


def lamps(parts39):
    arrays=[]
    for k,first,count in [(1,1928,10),(3,748,12),(10,0,2)]:
        _,v,f=parts39[k]
        arrays.append(v[f[first:first+7*count]].reshape(7,-1,3))
    return np.concatenate(arrays,axis=1)


def clearance(tri,from_beam,to_beam,drop,sag,radius):
    # At a fixed longitudinal parameter the highest point on a rail head
    # triangle belongs to its boundary. Test the clipped endpoints and any
    # interior stationary point of the quadratic height along every edge.
    chord=to_beam-from_beam
    length=np.linalg.norm(chord[:2])
    t=(tri[:,:,:2]-from_beam[:2])@chord[:2]/length**2
    # A tube section of any orientation fits a ball of radius r. Project that
    # ball along the span and bound the worst vertical loss by r*sqrt(1+m²),
    # with m a bound on the grade of the parabola in the expanded interval.
    padding=radius/length
    bound=(abs(chord[2])+4*sag*(1+2*padding))/length
    allowance=radius*np.hypot(1.,bound)
    best=[]
    candidates=np.flatnonzero((t.min(1)<=1+padding)&(t.max(1)>=-padding))
    for i in candidates:
        for j in range(3):
            a,b=t[i,[j-1,j]]
            z,w=tri[i,[j-1,j],2]
            lo,hi=max(-padding,min(a,b)),min(1+padding,max(a,b))
            if hi<lo:continue
            if abs(b-a)<1.e-12:
                slope=0.
                z=max(z,w)
            else:
                slope=(w-z)/(b-a)
            stationary=.5+(slope-chord[2])/(8*sag)
            for s in (lo,hi,min(hi,max(lo,stationary))):
                surface=z+(s-a)*slope
                level=from_beam[2]+s*chord[2]-drop-4*sag*s*(1-s)
                best.append((level-surface-allowance,s,level,surface,int(i)))
    return min(best),allowance,candidates


def envelope(solids,anchors,settings,out):
    _,v,f=solids[11]
    survey=[]
    faces=[]
    for track in (0,1):
        first=96+528*track
        indices=np.arange(first,first+528).reshape(44,12)[:,[0,1,6,7]].ravel()
        tri=v[f[indices]]
        check(len(tri)==176,'head faces')
        participation=np.zeros((len(tri),2),int)
        for j in range(4):
            start,end=anchors[j,track],anchors[j+1,track]
            for k,(label,drop,sag,diameter) in enumerate(settings):
                low,allowance,candidates=clearance(tri,start,end,drop,sag,diameter*.5)
                participation[candidates,k]+=1
                check(low[0]>5.8,('artistic clearance check',track,j,label,low))
                survey.append([track,j,j+1,label,drop,sag,diameter,allowance,*low[:4],indices[low[4]]])
        # Count faces outside the four finite spans separately.
        for i,p in enumerate(participation):
            faces.append([track,indices[i],*p])
    check(len(faces)==352 and len(survey)==16,'check budget')
    save(out,'OverheadEnvelope','p35_track start end layer support_drop_m mid_drop_m diameter_m '
         'allowance_m minimum_bound_m at_t level_z_m head_z_m head_face',survey)
    save(out,'HeadFaces','p35_track head_face contact_spans upper_spans',faces)
    for track in (0,1):
        for label,drop,sag,diameter in settings:
            h=[r for r in survey if r[0]==track and r[3]==label]
            print(track,label,'min m',min(r[8] for r in h))
    print('352 head faces examined, within finite intervals',sum(p[2]>0 for p in faces))


def photos(folder):
    with (ROOT/'Docs/Handoff/Kharovsk/Station/StationPhotos.csv').open(encoding='utf8') as stream:
        refs=list(csv.DictReader(stream))
    for photo,ref in zip(['station22.jpg','Kharovskaya_railway_station_2013.jpg'],refs):
        check(hashlib.sha256((folder/photo).read_bytes()).hexdigest()==ref['sha256'],'photo revision '+photo)
    camera(folder/'station22.jpg')


def footholds(out,world,folder,rows):
    # At each actual support centre and four feet compare against all nearby
    # terrain pieces, including ground from an adjacent tile across a seam.
    c=np.array([p[3] for p in rows])
    lo,hi=c[:,:2].min(0)-5,c[:,:2].max(0)+5
    layers=[]
    for j,t in enumerate(world['tiles']):
        if not t['mesh']:continue
        centre=np.array(t['center'])*.01
        if (centre[:2]<lo-210).any() or (centre[:2]>hi+210).any():continue
        source=folder if j==39 else DATA/'meshes'
        for mi,v,f in parts(source/(t['mesh']+'.p35')):
            if mi not in (63,70,75,78):continue
            faces=v[f]+centre
            a,b=faces[:,:,:2].min(1),faces[:,:,:2].max(1)
            use=((a<hi)&(b>lo)).all(1)
            if use.any():layers.append((j,mi,faces[use],a[use],b[use]))
    data=[]
    for tile,portal,post,base,shape in rows:
        values=[]
        for q in np.vstack((base,shape)):
            hits=[]
            for j,mi,faces,a,b in layers:
                use=((a<=q[:2])&(b>=q[:2])).all(1)
                for face in faces[use]:
                    hit=interval(q,q,face)
                    if hit:hits.append((hit[2],j,mi))
            check(any(x[2]==78 for x in hits),'missing ground')
            values.append(max(hits))
        z,j,mi=values[0]
        depths=[x[0]-base[2] for x in values[1:]]
        data.append([tile,portal,post,*base,j,mi,z,z-base[2],min(depths),max(depths)])
    check([(r[0],r[1],r[2]) for r in data if r[-2]<0]==[(40,0,'far'),(40,4,'far')],
          'review post bases')
    save(out,'PostFeet','tile portal post base_x_m base_y_m base_z_m support_tile support_mi support_z_m '
         'depth_m corner_min_m corner_max_m',data)


def inspect(opt):
    reg,_,_,_,_,city,world=calibration()
    east,south=reg.original(*camera(None))
    origin=np.array([south,-east,0])
    direction=np.diff(np.array(city['rail'][33:35])[:,::-1]*[1,-1],axis=0)[0]
    direction/=np.linalg.norm(direction)
    R=np.array([[*direction,0],[-direction[1],direction[0],0],[0,0,1]]).T
    feet=[]
    portals=[]
    anchors={}
    rows=[]
    lights=[]
    spans=[]
    axes=[[] for _ in range(5)]
    previous={}
    survey=np.array([city["rail"][33][1],-city["rail"][33][0],0])
    for j,center,solids,decor,frames,tracks in load(world,opt.meshes,survey,R):
        k,face,vertex,r,first=LAYOUT[j]
        for i,nodes in enumerate(tracks):
            if axes[i]:
                check(np.max(abs(axes[i][-1][-1]-nodes[0]))<.0001,'track seam')
                nodes=nodes[1:]
            axes[i].append(nodes)
        if j==39:
            station_city=solids
            light=lamps(decor)
            from_world=np.array(world['tiles'][39]['lights'][:7])*.01
            check(np.max(abs(light[:,-6:,:2].mean(1)-from_world[:,:2]))<.0001,'lamp order')
        for n,(near,far,d,u,low,high) in enumerate(frames):
            st=((near+far)*.5-origin)@R
            key=f'{j}_{n}'
            for label,index in [('near',0),('far',1)]:
                p=decor[k][1][vertex+72*n+24*index:vertex+72*n+24*(index+1)]
                foot=np.unique(p[p[:,2]<p[:,2].min()+.01],axis=0)
                check(len(foot)==4,'post shape')
                feet.append((j,n,label,foot.mean(0),foot))
            width=np.linalg.norm(far-near)
            portals.append([j,n,k,face+36*n,vertex+72*n,st[0],width,*(near[:2]-center[:2]),
                            *(far[:2]-center[:2]),low,high,*d[:2]])
            if j==39:
                # Conservative separation of oriented boxes, covering every lamp triangle.
                q=(light-near)@np.stack((u,d,[0,0,1]),axis=1)
                a,b=q.min(1),q.max(1)
                delta=np.maximum(0.,np.maximum(a-[.14,width+.1,3.95],[-.14,-.1,-3.95]-b))
                for i,x in enumerate(np.linalg.norm(delta,axis=1)):
                    lights.append([j,n,i,x,*delta[i]])
                    check(x>1.,'portal touches lamp envelope')
            for i,nodes in enumerate(tracks):
                centre=intersect(nodes.mean(1),near,u)
                if centre is None:continue
                point,segment=centre
                offset=(point-near)@d
                check(abs(offset-[8.,3.2,14.6,19.6,24.6][i])<.0001 and 0<offset<width,'rail offset')
                zz=[intersect(nodes[:,h],near,u)[0][2] for h in (0,1)]
                pos=np.array([*point[:2],low])
                if j==39:anchors[n,i]=pos
                xyz=(pos-center)*100
                rows.append([j,n,i,first+12*(segment+sum(COUNTS[j][:i])),offset,*xyz,
                             *point[:2],*zz,low-max(zz),high-max(zz)])
                if i in previous:
                    start,p0,ref0=previous[i]
                    chord=point[:2]-p0[:2]
                    length=np.linalg.norm(chord)
                    unit=chord/length
                    rail=np.vstack(axes[i]).mean(1)
                    s=(rail[:,:2]-p0[:2])@unit
                    use=(s>0)&(s<length)
                    middle=rail[use]
                    ratio=s[use]/length
                    dz=middle[:,2]-p0[2]-ratio*(point[2]-p0[2])
                    gap=ref0+ratio*(low-ref0)-middle[:,2]
                    dy=(middle[:,:2]-p0[:2])@[-unit[1],unit[0]]
                    spans.append([start,key,i,length,point[2]-p0[2],dy.min(initial=0),dy.max(initial=0),
                                  dz.min(initial=0),dz.max(initial=0),min(gap.min(),low-point[2],ref0-p0[2])])
                previous[i]=key,point,low
    opt.out.mkdir(exist_ok=True,parents=True)
    footholds(opt.out,world,opt.meshes,feet)
    settings=[('contact',.59,.01,.012),('upper',.17,.25,.015)]
    envelope(station_city,anchors,settings,opt.out)
    save(opt.out,'Portals','tile portal section face vertex station_m width_m near_tile_x_m near_tile_y_m '
         'far_tile_x_m far_tile_y_m bottom_m top_m unit_x unit_y',portals)
    save(opt.out,'OverTracks','tile portal p35_track head_face distance_from_near_m x_tile_cm y_tile_cm '
         'beam_bottom_tile_cm x_world_m y_world_m left_head_m right_head_m bottom_clear_m top_clear_m',rows)
    save(opt.out,'LampSeparation','tile portal light min_separation_m along_m across_m vertical_m',lights)
    save(opt.out,'PortalSpans','from_portal to_portal p35_track length_xy_m head_rise_m '
         'min_side_m max_side_m min_dz_m max_dz_m min_beam_chord_clear_m',spans)
    print(len(portals),'portals',len(rows),'axis crossings',len(spans),'intervals')
    print('light envelope lower bound m',min(r[3] for r in lights))
    for i in range(5):
        h=[r[-2] for r in rows if r[0]==39 and r[2]==i]
        check(len(h)==5,'expected five supports per station axis')
        print('track',i,'bottom height above higher head m',min(h),max(h))
    check(len(portals)==15 and len(rows)==63 and len(spans)==58,'incomplete survey')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--meshes',type=Path,default=Path('Saved/Platform/After'))
    cli.add_argument('--out',type=Path,default=Path('Saved/Catenary'))
    cli.add_argument('--photos',type=Path,help='optional folder with the two original station JPEGs')
    args=cli.parse_args()
    if args.photos:photos(args.photos)
    inspect(args)
