"""Independent test of the finite overhead line in exported P35M, not a UE capture.
© OpenStreetMap contributors, ODbL 1.0. Distances are tile-local metres unless marked.
From unreal/, python3 -B Tests/CatenaryCheck.py
"""
import argparse
import csv
from pathlib import Path

import numpy as np

from NorthPlants import check,read,write

LIMIT=5.8
LAYERS=(('contact',.59,.01,.012),('upper',.17,.25,.015))
SIZE=49*10
PARTS=4*SIZE


def save(out,name,fields,data):
    write(out/(name+'.csv'),fields,([round(float(x),8) if isinstance(x,(float,np.floating)) else x
                                     for x in row] for row in data))


def survey(folder):
    with (folder/'OverTracks.csv').open(encoding='utf8') as stream:
        xyz={(int(r['p35_track']),int(r['portal'])):
             [float(r[c])*.01 for c in ('x_tile_cm','y_tile_cm','beam_bottom_tile_cm')]
             for r in csv.DictReader(stream) if r['tile']=='39'}
    with (folder/'OverheadEnvelope.csv').open(encoding='utf8') as stream:
        bounds={(int(r['p35_track']),int(r['start']),r['layer']):float(r['minimum_bound_m'])
                for r in csv.DictReader(stream)}
    return np.array([[xyz[i,j] for j in range(5)] for i in range(2)]),bounds


def decode(block):
    mi,v,f=block
    check(mi==71 and len(v)%36==0 and len(f)%12==0,'section format')
    a=np.frombuffer(v,'<f4').reshape(-1,9)[:,:8].astype(float)
    b=np.frombuffer(f,'<u4').reshape(-1,3).astype(int)
    check(b.max()<len(a) and np.isfinite(a).all(),'invalid coordinates or index')
    return a[:,:3]*.01,a[:,3:6],b


def meshes(before,after):
    city=before/'city_39.p35'
    candidate=after/city.name
    if candidate.exists():
        check(city.read_bytes()==candidate.read_bytes(),'city_39 changed')
        city=candidate
    v,_,f=decode(list(read(city))[11])
    # The first two top faces of each of the two rail heads in 44 sections per track.
    heads=np.arange(96,96+2*528).reshape(2,44,2,6)[:,:,:,:2].reshape(2,-1)
    head=v[f[heads]]
    check(np.all(np.ptp(head[:,:,:,2],axis=2)<.45),'rail head order')
    old,new=[list(read(path/'detail_39.p35')) for path in (before,after)]
    check(len(old)==len(new) and old[:3]==new[:3] and old[4:]==new[4:],'other detail section changed')
    check(all(a.startswith(b) for a,b in zip(new[3][1:],old[3][1:])),'old detail bytes changed')
    v0,_,f0=decode(old[3])
    v,n,f=decode(new[3])
    f=f[len(f0):]-len(v0)
    check(len(v)>=len(v0)+PARTS and f.min()>=0,'wire prefix or reused old indices')
    print('appended',len(v)-len(v0),'vertices',len(f),'triangles, rail source',city)
    return head,heads,v[len(v0):],n[len(v0):],f


def normal(t):
    return np.cross(t[:,2]-t[:,0],t[:,1]-t[:,0])


def rings(v,n,f,anchors,out):
    check(np.all((f<PARTS).all(1)==(f<PARTS).any(1)),'wire shares fitting vertices')
    rows=[]
    tubes=[]
    for w in range(4):
        i,k=divmod(w,2)
        layer,drop,sag,diameter=LAYERS[k]
        start=w*SIZE
        g=f[(f[:,0]>=start)&(f[:,0]<start+SIZE)]-start
        check(len(g)==48*20 and g.min()>=0 and g.max()<SIZE,'wire index count')
        edges=np.stack((g,np.roll(g,1,axis=1)),axis=2).reshape(-1,2)
        unique,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
        boundary=unique[count==1]
        expected=np.sort(np.array([[j*10+p,j*10+(p+1)%10] for j in (0,48) for p in range(10)]),axis=1)
        check(count.max()==2 and np.array_equal(boundary,np.unique(expected,axis=0)) and
              len(np.unique(edges,axis=0))==len(edges),'nonmanifold tube')
        check(np.all(np.ptp(g//10,axis=1)==1) and
              np.all(np.bincount(g.min(1)//10,minlength=48)==20),'ring order')
        a=v[start:start+SIZE].reshape(49,10,3)
        centre=a.mean(1)
        j=np.minimum(np.arange(49)//12,3)
        t=(np.arange(49)/12.-j)[:,None]
        ref=anchors[i,j]*(1.-t)+anchors[i,j+1]*t
        ref[:,2]-=drop+4*sag*t[:,0]*(1-t[:,0])
        error=np.linalg.norm(centre-ref,axis=1)
        d=np.linalg.norm(a[:,:5]-a[:,5:],axis=2)
        radial=a-centre[:,None,:]
        radius=np.linalg.norm(radial,axis=2)
        cosine=(radial*n[start:start+SIZE].reshape(a.shape)).sum(2)/radius
        print(i,layer,'centre max error mm',error.max()*1000,'diameters mm',d.min()*1000,d.max()*1000)
        check(error.max()<.00003 and np.max(abs(d-diameter))<.00003 and
              np.max(abs(radius-.5*diameter))<.00003 and cosine.min()>.99,'wire section')
        for m in range(49):
            rows.append([i,layer,m,*centre[m],error[m]*1000,d[m].min()*1000,d[m].max()*1000,cosine[m].min()])
        tubes.append(g+start)
    save(out,'WireRings','track layer ring x_m y_m z_m centre_error_mm min_d_mm max_d_mm radial_dot',rows)
    return np.array(tubes)


def gap(wire,head,origin,end):
    # Intersect each pair of projected triangle edges in longitudinal parameter s.
    # The difference between two heights is affine, so its minimum is at an endpoint.
    # Project vertical edges to the worst endpoint. Only evaluate overlapping pairs.
    axis=end[:2]-origin[:2]
    length=np.linalg.norm(axis)
    axis/=length
    def edges(t,lower):
        along=(t[:,:,:2]-origin[:2])@axis
        keep=np.flatnonzero((along.min(1)<=length)&(along.max(1)>=0.))
        s=along[keep].ravel()
        z=t[keep,:,2].ravel()
        nxt=np.roll(np.arange(len(s)).reshape(-1,3),-1,axis=1).ravel()
        lo,hi=np.minimum(s,s[nxt]),np.maximum(s,s[nxt])
        z0=np.where(s<=s[nxt],z,z[nxt])
        z0=np.where(hi==lo,(np.minimum if lower else np.maximum)(z,z[nxt]),z0)
        slope=np.divide(z[nxt]-z,s[nxt]-s,out=np.zeros_like(s),where=hi>lo)
        return keep,lo,hi,z0,slope
    w,a,b,u,c=edges(wire,True)
    h,d,e,v,f=edges(head,False)
    lo=np.maximum(0.,np.maximum(a[:,None],d))
    hi=np.minimum(length,np.minimum(b[:,None],e))
    i,j=np.where(lo<=hi)
    check(len(i)>0,'no corresponding rail head')
    x=np.where(c[i]>=f[j],lo[i,j],hi[i,j])
    surface=u[i]+(x-a[i])*c[i]
    rail=v[j]+(x-d[j])*f[j]
    distance=surface-rail
    m=np.argmin(distance)
    return distance[m],x[m],surface[m],rail[m],w[i[m]//3],h[j[m]//3]


def alignment(v,cables,head,anchors,out):
    rows=[]
    for i in range(2):
        rail=head[i].reshape(44,2,2,3,3)
        # Interpolate between the midpoints of the two crown centre-lines.
        nodes=rail[:,:,0,:,:2].mean(1)
        line=np.r_[nodes[:,0:2].mean(1),rail[-1:,:,1,1:3,:2].mean((1,2))]
        centres=v[i*SIZE*2:(i*2+1)*SIZE].reshape(-1,10,3).mean(1)
        for j in range(4):
            a,b=anchors[i,j:j+2]
            axis=b[:2]-a[:2]
            axis/=np.linalg.norm(axis)
            side=np.array([-axis[1],axis[0]])
            u=(line-a[:2])@axis
            check(np.all(np.diff(u)>0.) and u[0]<0. and u[-1]>np.linalg.norm(b[:2]-a[:2]),
                  'incomplete rail centre-line')
            curve=centres[j*12:j*12+13,:2]-a[:2]
            # Include knots of both piecewise-linear centrelines, not only the 13 rings.
            s=curve@axis
            at=np.unique(np.r_[s,u[(u>=s[0])&(u<=s[-1])]])
            offset=np.interp(at,s,curve@side)-np.interp(at,u,(line-a[:2])@side)
            d=gap(v[cables[2*i+1]],v[cables[2*i]],a,b)
            rows.append([i,j,j+1,d[0],d[1],1000*abs(offset).max()])
    save(out,'WireAlignment','track start end layers_gap_m along_m max_offset_mm',rows)
    print('min layers gap m',min(row[3] for row in rows),'max lateral mm',max(row[5] for row in rows))
    check(all(row[3]>.16 and row[5]<100. for row in rows),'layer spacing or alignment')


def fittings(v,f,anchors,head,heads,out):
    from scipy.spatial import cKDTree
    rings=v[:PARTS].reshape(2,2,49,10,3).mean(axis=3)
    axis=rings[:,0,::2,:2].reshape(-1,2)
    shell=f[(f>=PARTS).all(1)]
    distances,labels=cKDTree(axis).query(v[shell,:2])
    check(distances.max()<.052 and not np.ptp(labels,axis=1).any(),'displaced hanger')
    rows=[]
    for label in range(50):
        track,k=divmod(label,25)
        tri=v[shell[labels[:,0]==label]]
        check(len(tri)>0,'absent hanger')
        vertices,index=np.unique(tri.reshape(-1,3),axis=0,return_inverse=True)
        index=index.reshape(-1,3)
        edges=np.stack((index,np.roll(index,1,axis=1)),axis=2).reshape(-1,2)
        unique,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
        open_edge=vertices[unique[count==1]]
        portal=k%6==0
        check(count.max()==2 and len(np.unique(edges,axis=0))==len(edges),'hanger winding')
        if portal:
            check(len(open_edge)==16 and np.allclose(open_edge[:,:,2],anchors[track,k//6,2]+.002,
                                                     atol=.00001,rtol=0.),('collar seam',label,len(open_edge)))
        else:
            check(not len(open_edge),'dropper seam')
        # The two nearest horizontal rows enclose each wire in a cylindrical
        # part of the clip. Check cap heights and polygon sides at the ring.
        burial=[]
        for layer in range(2):
            tube=v[:PARTS].reshape(2,2,49,10,3)[track,layer,k*2]
            level=tube[:,2].mean()
            z=vertices[:,2]
            a,b=z[z<level].max(),z[z>level].min()
            burial.extend([tube[:,2].min()-a,b-tube[:,2].max()])
            for height in (a,b):
                rim=vertices[z==height,:2]
                rim=rim[np.linalg.norm(rim-axis[label],axis=1)>.001]
                order=np.arctan2(*(rim-axis[label]).T[::-1])
                rim=rim[np.argsort(order)]
                edge=np.roll(rim,-1,axis=0)-rim
                inside=np.column_stack((-edge[:,1],edge[:,0]))/np.linalg.norm(edge,axis=1)[:,None]
                check(len(rim) in (10,16),'clip profile')
                burial.append(np.min(((tube[:,None,:2]-rim)*inside).sum(2)))
        check(min(burial)>.001,'uncovered cable ring')
        heights=[]
        for j in range(4):
            if 6*j<=k<=6*(j+1):
                result=gap(tri,head[track],anchors[track,j],anchors[track,j+1])
                heights.append((result[0],j,result[1],heads[track,result[-1]]))
        low,j,along,face=min(heights)
        rows.append([track,2*k,int(portal),len(tri),len(open_edge),low,100*(low/LIMIT-1),j,along,face,1000*min(burial)])
    save(out,'WireClips','track ring portal faces open_edges gap_m reserve_pct span along_m head_face recess_mm',rows)
    print('min clip clearance m',min(r[5] for r in rows))
    check(min(r[5] for r in rows)>LIMIT,'hanger clearance')


def run(opt):
    out=opt.out
    out.mkdir(exist_ok=True,parents=True)
    anchors,bounds=survey(opt.survey)
    head,heads,v,n,f=meshes(opt.before,opt.after)
    cables=rings(v,n,f,anchors,out)
    alignment(v,cables,head,anchors,out)
    norm=normal(v[f])
    size=np.linalg.norm(norm,axis=1)
    check(size.min()>1.e-9,'collapsed geometry')
    dot=(norm[:,None]*n[f]).sum(2)/size[:,None]
    print('min normal dot',dot.min(),'min area mm²',size.min()*5.e5)
    check(dot.min()>.7,'inverted geometry')
    raw=[]
    rounding=[]
    modes=[(0.,'source',lambda x:x)]
    for mm in (10.,5.,2.5,1.25,.625,.3125,.15625):
        modes.extend([(mm,'even',np.rint),(mm,'up',lambda x:np.floor(x+.5))])
    modes.extend([(.3125,'rail_even',np.rint),(.3125,'rail_up',lambda x:np.floor(x+.5))])
    for mm,mode,fn in modes:
        def quant(x):
            # Recover the exact binary float32 centimetres prior to rounding.
            return fn((x*100.).astype('f4').astype(float)*(10./mm))*(mm*.001) if mm else x
        p=v if mode.startswith('rail_') else quant(v)
        q=quant(head)
        g=normal(p[f])
        collapsed=np.linalg.norm(g,axis=1)<1.e-12
        turned=((norm*g).sum(1)<=0.)&~collapsed
        line=(f<PARTS).all(1)
        lows=[]
        dev=[]
        for w,cable in enumerate(cables):
            i,k=divmod(w,2)
            layer,_,_,diameter=LAYERS[k]
            tube=p[cable]
            ring=p[w*SIZE:(w+1)*SIZE].reshape(49,10,3)
            dev.append(np.max(abs(np.linalg.norm(ring[:,:5]-ring[:,5:],axis=2)-diameter))*1000)
            heights=[]
            for j in range(4):
                low,x,z,r,face,h=gap(tube,q[i],anchors[i,j],anchors[i,j+1])
                heights.append(low)
                if not mm:
                    bound=bounds[i,j,layer]
                    raw.append([i,layer,j,j+1,low,(low-LIMIT)*1000,100*(low/LIMIT-1),
                                x,z,r,face,heads[i,h],bound,1000*(low-bound)])
            lows.append(min(heights))
        row=[mm,mode,collapsed[line].sum(),turned[line].sum(),collapsed.sum(),turned.sum(),
             max(dev),*lows,(min(lows)-LIMIT)*1000]
        rounding.append(row)
        print(mm,mode,'wire/all collapse,flip',list(map(int,row[2:6])),'reserve mm',round(row[-1],3),flush=True)
    save(out,'WireClearance','track layer start end gap_m reserve_mm reserve_pct along_m low_z_m '
         'head_z_m tube_face head_face ideal_bound_m above_bound_mm',raw)
    save(out,'WireQuantization','grid_mm tie wire_flat wire_flip all_flat all_flip max_d_error_mm '
         'track0_contact_m track0_upper_m track1_contact_m track1_upper_m min_reserve_mm',rounding)
    fittings(v,f,anchors,head,heads,out)
    check(all(row[4]>LIMIT and row[-1]>-.03 for row in raw),'wire clearance or analytical bound')
    check(all(sum(row[2:6])==0 and row[-1]>0 for row in rounding if row[0]<=.3125),'precision 5')


if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--before',type=Path,default=Path('Saved/Platform/Line/Joint'))
    ap.add_argument('--after',type=Path,default=Path('Saved/Platform/Wires/After'))
    ap.add_argument('--survey',type=Path,default=Path('Saved/Catenary'))
    ap.add_argument('--out',type=Path,default=Path('Saved/Catenary/Check'))
    run(ap.parse_args())
