"""Classify all 57 existing P35M root contacts below the prior vertical cut.
From unreal/ after TreeStream.py and ForestCells.py:
python3 -B Tests/RootSurvey.py --sites Saved/ShrubRun/Sites.csv --out Saved/RootSurvey --end Saved/NorthEnd
Input TreeResidual.csv must be beside Sites.csv. No editing, UE traces or screen tests.
Metres. Source map © OpenStreetMap contributors, ODbL 1.0.
"""
from collections import Counter
import csv
from functools import lru_cache
import json
from pathlib import Path
from types import SimpleNamespace
import numpy as np

from ForestCells import WORLD, coordinates
from KharovskPoints import cell
from NorthPlants import DATA, check, parts, read, write
from ShrubSearch import heights
from SpruceCollar import contacts, mix
from SpruceSoil import configure, files
from TreeRoofs import geometry, matrix, objects
from TreeStream import alpha_mask, replay


def controls():
    src=Path('Source/PosadkaBake/Private/PosadkaBakeCommandlet.cpp').read_text(encoding='utf-8')
    mode=Path('Source/Posadka35/PosadkaMode.cpp').read_text(encoding='utf-8')
    for t in ('Info.bEnableCollision = bCity','bCity = Name.StartsWith(TEXT("city_"))',
              'Body->CollisionTraceFlag=CTF_UseSimpleAsComplex','Trunk.Center=FVector(0,0,350)',
              'Trunk.Radius=22.f','Trunk.Length=656.f','CTF_UseComplexAsSimple',
              'Nanite.FallbackPercentTriangles = 1.f'):
        check(t in src,'review collision shape '+t)
    for t in ('Place(Group->GetRootComponent(), Mesh, !bDetail, Error)',
              'bSolid ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision',
              'Trunk ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision'):
        check(t in mode,'review collision channel '+t)


def capsule(triangle,root,scale):
    """Signed radial clearance to the UE query capsule (negative means overlap).
    Find minimum surface distance to the finite vertical capsule axis.
    Cases: the axis pierces the triangle, axis end projects into a face,
    endpoint-edge, vertex-axis, or interior edge against interior axis.
    """
    tri=triangle-root
    low,high=.22*scale,6.78*scale
    a,b,c=tri
    n=np.cross(b-a,c-a)
    n/=np.linalg.norm(n)
    def inside(p):
        return all(np.cross(v-u,p-u)@n>=-1.e-10 for u,v in zip(tri,np.roll(tri,-1,axis=0)))
    if abs(n[2])>1.e-10:
        h=n@a/n[2]
        if low<=h<=high and inside([0.,0.,h]):
            return -.22*scale
    dist=np.inf
    for z in (low,high):
        p=np.array([0.,0.,z])
        gap=n@(p-a)
        if inside(p-gap*n):
            dist=min(dist,abs(gap))
        for u,v in zip(tri,np.roll(tri,-1,axis=0)):
            e=v-u
            t=np.clip((p-u)@e/(e@e),0.,1.)
            dist=min(dist,np.linalg.norm(u+t*e-p))
    for u,v in zip(tri,np.roll(tri,-1,axis=0)):
        d=(v-u)[:2]
        t=np.clip(-u[:2]@d/max(d@d,1.e-18),0.,1.)
        for p in (u,u+t*(v-u)):
            dist=min(dist,np.linalg.norm(p-[0.,0.,np.clip(p[2],low,high)]))
    return dist-.22*scale


def line_distance(pt,line):
    vertices=np.array(line)[:,::-1]*[1.,-1.]
    a=vertices[:-1]
    d=np.diff(vertices,axis=0)
    t=np.clip(((pt-a)*d).sum(1)/(d*d).sum(1),0.,1.)
    return np.linalg.norm(pt-a-t[:,None]*d,axis=1).min()


def label(path,mi,p,tri,uv,color,city):
    # P35M material type alone does not identify an object.
    if mi==167:
        river=path=='detail_73'
        line='river' if river else 'stream'
        gap=line_distance(p[:2],city[line])
        check(gap<(5. if river else 2.4),'review water alignment')
        if river:
            check(np.allclose(tri[:,:,2],-2.),'review lower plane')
        else:
            check((abs(uv[:,:,1])>10.).all(),'review water strip')
        return line+'_plane' if river else line+'_strip',gap
    if mi==80:
        check(path.startswith('detail_') and np.ptp(tri[:,:,2])>1.,'low picket')
        return 'picket',''
    if mi==70 and path.startswith('detail_'):
        check(abs(np.ptp(tri[:,:,2])-.10)<1.e-4,'review pad')
        return 'low_pad',''
    if mi==70:
        width=np.ptp(uv[:,:,1])*2.
        check(2.19<width<2.61 or abs(width-15.)<.001,'review surface width')
        return 'wide_paving' if width>3. else 'narrow_paving',''
    check(path=='city_66' and mi==1,'unclassified source')
    return ('pitch_outer_red' if (color[:,:,0]==50).any() else 'pitch_turf'),''


def measure(t,origin,near,src,soil,alpha,city):
    path=src['file']
    mi=int(src['mi'])
    tri,uv,col=origin
    wood=geometry(near,t[1])[0]@matrix(t)
    p=np.array(t[3:6])
    wood+=p
    active=np.flatnonzero(((tri.max(1)>=wood.min((0,1)))&(tri.min(1)<=wood.max((0,1)))).all(1))
    i,j,u,w=contacts(wood,tri[active])
    j=active[j]
    ids=np.unique(j)
    check(len(i)==int(src['hits']) and ids.tolist()==list(map(int,src['faces'].split())),
          're-run TreeStream after geometry changes')
    check(len(i)%2==0 and (j[::2]==j[1::2]).all() and (i[::2]==i[1::2]).all(),'unpaired segment')
    pts=mix(wood[i],u)
    contact_uv=mix(uv[j],w)
    close=soil[((soil[:,:,:2].min(1)<=p[:2]+2.)&(soil[:,:,:2].max(1)>=p[:2]-2.)).all(1)]
    h=pts[:,2]-heights(close,pts[:,:2])
    expected=[float(src[x+'_above_ground_m']) for x in ('min','max')]
    check(np.allclose([h.min(),h.max()],expected,atol=1.e-6),'ground mismatch')
    # Midpoints every <=0.5 mm, length-weighted. Mip 0 before BC compression.
    lengths=np.linalg.norm(pts[1::2]-pts[::2],axis=1)
    counts=np.maximum(1,np.ceil(lengths/.0005).astype(int))
    seg=np.repeat(np.arange(len(counts)),counts)
    frac=((np.arange(len(seg))-np.repeat(np.cumsum(counts)-counts,counts)+.5)/counts[seg])[:,None]
    samples=pts[2*seg]*(1.-frac)+pts[2*seg+1]*frac
    z=samples[:,2]-heights(close,samples[:,:2])
    check(np.isfinite(z).all(),'missing MI78 support')
    lookup=contact_uv[2*seg]*(1.-frac)+contact_uv[2*seg+1]*frac
    mask=alpha(lookup) if mi==80 else np.ones(len(seg))
    ok=(z>0.)&(mask>.9)
    ref=np.flatnonzero(ok)
    high=ref[np.argmax(z[ref])] if len(ref) else int(z.argmax())
    frag=np.bincount(seg,weights=ok*lengths[seg]/counts[seg],minlength=len(counts))
    # Exact capsule test against all triangles of the reported contact patch.
    gaps=np.array([capsule(tri[k],p,t[-1]) for k in ids])
    query=path.startswith('city_')
    name,line_gap=label(path,mi,p,tri[ids],uv[ids],col[ids],city)
    detail=[]
    for k,gap in zip(ids,gaps):
        b=j==k
        n=np.cross(tri[k,1]-tri[k,0],tri[k,2]-tri[k,0])
        detail.append([*t[:3],path,mi,k,abs(n[2])/np.linalg.norm(n),h[b].min(),h[b].max(),
                       frag[b[::2]].sum(),gap])
    row=[*t[:3],cell(*p[:2]),*p,t[-1],path,mi,name,line_gap,len(ids),len(i)//2,h.min(),h.max(),
         z[high] if len(ref) else '',frag.sum(),*samples[high],gaps.min(),int(query),int(query and gaps.min()<0.)]
    return row,detail


def main():
    opt=configure()
    opt.out.mkdir(parents=True,exist_ok=True)
    controls()
    run=opt.sites.parent
    with (run/'TreeResidual.csv').open(encoding='utf-8') as f:
        rows=list(csv.DictReader(f))
    world=json.loads(WORLD.read_bytes())
    city=json.loads((DATA/'osm.json').read_bytes())
    alpha=alpha_mask(json.loads((DATA/'materials.json').read_bytes()))
    trees,old=objects(world,opt)
    # Replay writes only a temporary executable. Copy the four small input
    # tables to a private directory to leave the upstream exports read-only.
    import shutil
    import tempfile
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        for name in ('BranchMoves','TreeMoves','YardMoves','ShrubMoves'):
            shutil.copyfile(run/(name+'.csv'),Path(folder)/(name+'.csv'))
        xyz,_,_=replay(world,SimpleNamespace(out=Path(folder)),trees,old,before_walk=True)
    sites=coordinates(opt.sites)
    lookup={t[:3]:(*t[:3],*pt,*t[-2:]) for t,pt in zip(trees,xyz)}
    check(all(np.allclose(t[3:6],sites[world['tiles'][t[0]]['deco'] or f'tile_{t[0]}',t[1],t[2]],
                          atol=1.e-8,rtol=0.) for t in lookup.values()),'tree sites drift')
    scene={path.stem:(path,o) for _,_,path,o in files(opt,world)}
    @lru_cache(maxsize=None)
    def section(stem,mi):
        path,base=scene[stem]
        (_,vb,ib),=[r for r in read(path) if r[0]==mi]
        v=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
        f=np.frombuffer(ib,'<u4').reshape(-1,3)
        return (v[f,:3]*.01+base,v[f,6:8],np.frombuffer(vb,'u1').reshape(-1,36)[f,32:])
    soil=np.vstack([v[f]+o for name,(path,o) in scene.items() if name.startswith('city_')
                    for mi,v,f in parts(path) if mi==78])
    summary,faces=[],[]
    for src in rows:
        key=int(src['tile']),src['name'],int(src['instance'])
        data=section(src['file'],int(src['mi']))
        line,group=measure(lookup[key],data,opt.near,src,soil,alpha,city)
        summary.append(line)
        faces.extend(group)
    check(len(summary)==len({tuple(x[:3]) for x in summary})==57,'review contacts')
    write(opt.out/'RootSurvey.csv','tile name instance cell x_m y_m z_m scale file mi class '
          'axis_gap_m faces segments min_height_m max_height_m top_exposed_m sampled_exposed_line_m '
          'sample_x_m sample_y_m sample_z_m capsule_gap_m query_enabled query_overlap',summary)
    write(opt.out/'RootFaces.csv','tile name instance file mi face abs_normal_z min_height_m max_height_m '
          'sampled_exposed_line_m capsule_gap_m',faces)
    print('57 trees,',len(faces),'individual triangles, by material geometry and collision')
    print(Counter((r[10],int(r[-7]>0.),r[-1]) for r in summary))
    for key in sorted({r[10] for r in summary}):
        part=[r for r in summary if r[10]==key]
        print(key,len(part),'capsule clearance',round(min(r[-3] for r in part),4),
              round(max(r[-3] for r in part),4),'max Z above MI78',round(max(r[15] for r in part),4))


if __name__=='__main__':
    main()
