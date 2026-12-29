"""Contact mesh of the restored MI167 stream. All lengths in metres.
From unreal/ with NorthEnd and station pairs as in StreamCross.py:
python3 -B Tests/StreamFit.py --end Saved/NorthEnd --out Saved/StreamFit
Source placements © OpenStreetMap contributors, ODbL 1.0. Heights from game MI78.
"""
import json
from collections import defaultdict
import numpy as np
from scipy.spatial import cKDTree

from NorthPlants import DATA,check,parts,write
from StationSash import read
from SpruceSoil import configure,files
from StreamCross import clip,cross,area

# Separate the almost opaque water from the underlying triangles by 16 mm.
# The outside 20 cm of each side recede into that bank. This is a contact
# surface, not a reconstruction of real discharge, slope or bridge soffits.
FILM=.016
COAST=.20
# Multiples of 1/256 cm stay exact in float32 on both sides of tile seams.
SCALE=25600
Z_SCALE=1000000


def fingerprint(vb,ib):
    h=14695981039346656037
    for b in vb+ib:
        h=((h^b)*1099511628211)&0xffffffffffffffff
    return h


def load(scene):
    """Order the 375 spans, retain their original faces and UVs. Kubena is separate."""
    records={}
    strips=[]
    for _,key,path,o in scene:
        if key!='deco' or path.stem=='detail_73':continue
        for mi,vb,ib in read(path):
            if mi!=167:continue
            v=np.frombuffer(vb,'<f4').reshape(-1,9)[:,:8].astype(float)
            f=np.frombuffer(ib,'<u4').reshape(-1,12)
            check(len(v)==6*len(f) and
                  np.all(f==np.arange(len(f))[:,None]*6+[0,1,2,1,3,2,1,4,3,4,5,3]),'stream topology')
            check((v[:,3:6]==[0.,0.,1.]).all() and
                  (np.frombuffer(vb,'u1').reshape(-1,36)[:,32:]==[2,3,3,255]).all(),'stream pigment')
            ref=[(a,b) for m,a,b in read(DATA/'meshes'/path.name) if m==167]
            check(path.stem not in records and ref==[(vb,ib)],'unexpected baked water change')
            records[path.stem]=(o,len(f),fingerprint(vb,ib))
            v[:,:3]=v[:,:3]*.01+o
            for q in v[:,[0,1,2,6,7]].reshape(-1,6,5):
                strips.append((path.stem,q))
    strips.sort(key=lambda p:-p[1][0,4])
    r=np.array([q for _,q in strips])
    check(len(records)==16 and len(r)==375 and abs(r[:-1,[2,3,5]]-r[1:,[0,1,4]]).max()<1.e-7,
          'stream alignment')
    axis=np.concatenate([r[:,1,:3],r[-1:,3,:3]])
    s=np.r_[0.,np.linalg.norm(np.diff(axis[:,:2],axis=0),axis=1).cumsum()]
    # Affine coordinates per triangle. A constant s cut spans both half-strips.
    a=np.zeros((*r.shape[:2],8))
    a[:,:,:5]=r
    a[:,:,5]=np.stack([s[:-1],s[:-1],s[1:],s[1:],s[:-1],s[1:]],axis=1)
    # Lateral elevation difference at stations relative to the central axis.
    a[:,:,6]=r[:,:,2]-r[:,[1,1,3,3,1,3],2]
    # At sharp bends a nominal U interval can shrink to centimetres.
    # Use the lesser triangle altitude on each adjacent half-strip to
    # feather the banks, never burying the centreline.
    tri=[[0,1,2],[1,3,2],[1,4,3],[4,5,3]]
    base=a[:,tri,:2]
    twice=abs(cross(base[:,:,1]-base[:,:,0],base[:,:,2]-base[:,:,0]))
    length=np.linalg.norm(a[:,[0,1,1,4],:2]-a[:,[2,3,3,5],:2],axis=2)
    narrow=np.maximum(.45,(twice/length).min(1))
    width=np.minimum(np.r_[2.4,narrow],np.r_[narrow,2.4])
    a[:,1,7],a[:,3,7]=width[:-1],width[1:]
    q=a[:,tri].reshape(-1,3,8)
    check(np.max(cross(q[:,1]-q[:,0],q[:,2]-q[:,0]))<-.5,'stream winding')
    check(abs(np.linalg.norm(r[:,4,:2]-r[:,0,:2],axis=1)-4.8).max()<.0001 and
          abs(r[:,:,3]-[-.8,0.,-.8,0.,.8,.8]).max()<.0001,'stream width')
    return records,[name for name,_ in strips],s,q


def contacts(scene,q):
    """Clip each water triangle by each actual MI78/63/75 face.
    Interpolate both surfaces at every intersection corner, including sides.
    """
    a,b=q[:,:,:2].min(1),q[:,:,:2].max(1)
    grid=cKDTree((a+b)*.5)
    for j,key,path,o in scene:
        if key!='mesh':continue
        for mi,v,f in parts(path):
            if mi not in (63,75,78):continue
            g=v[f]+o
            lo,hi=g[:,:,:2].min(1),g[:,:,:2].max(1)
            near=grid.query_ball_point((lo+hi)*.5,.5*((hi-lo).max(1)+(b-a).max()),p=np.inf)
            for face,n in enumerate(near):
                if not n:continue
                n=np.asarray(n)
                valid=((lo[face]<=b[n])&(hi[face]>=a[n])).all(1)
                if not valid.any():continue
                t=g[face]
                normal=np.cross(t[1]-t[0],t[2]-t[0])
                if abs(normal[2])<1.e-12:continue
                for i in n[valid]:
                    p=q[i]
                    for k in range(3):
                        v0=t[k-1]
                        p=clip(p,cross(t[k]-v0,p[:,:3]-v0)*np.sign(normal[2]))
                        if len(p)<3:break
                    if len(p)<3 or area(p[:,:2]-p[0,:2])<1.e-12:continue
                    z=t[0,2]-(p[:,:2]-t[0,:2])@normal[:2]/normal[2]
                    yield i,j,mi,face,p,z


def profile(scene,q,end):
    ground=[]
    road=[]
    floor=np.full(len(q),np.inf)
    for i,_,mi,_,p,z in contacts(scene,q):
        dz=p[:,2]-z
        if mi==78:
            floor[i]=min(floor[i],dz.min())
            p=p.copy()
            p[:,2]=z
            ground.append((i,p))
        else:
            road.append((i,mi,p[:,5].min(),p[:,5].max(),dz.max()))
    check(np.isfinite(floor).all() and floor.min()>.1,'unexpected baseline water depth')
    # Join consecutive spans of the same road surface to form three crossing masks.
    groups=[]
    prev=-2
    for i,mi,lo,hi,top in sorted(road):
        if i//4>prev+1 or mi!=groups[-1][0]:
            groups.append([mi,i//4,i//4,lo,hi,0.])
        prev=i//4
        c=groups[-1]
        c[2]=prev
        c[3]=min(c[3],lo)
        c[4]=max(c[4],hi)
        # Guaranteed separation estimate from extrema on the same old triangle.
        c[5]=max(c[5],top-floor[i])
    check([g[:3] for g in groups]==[[63,216,217],[75,227,231],[63,244,246]],'review crossings')
    # Hide under the existing deck plus 0.8 m. Ease in on both sides.
    knots=[(0.,.04),(.24,0.)]
    for _,_,_,lo,hi,margin in groups:
        sink=FILM+.12+margin
        entry=[(-2.,0.),(-1.4,.15*sink),(-.8,sink)]
        knots.extend((lo+x,d) for x,d in entry)
        knots.extend((hi-x,d) for x,d in reversed(entry))
    knots.extend([(end-.24,0.),(end,.04)])
    knots=np.array(knots)
    check((np.diff(knots[:,0])>0.).all(),'crossing masks overlap')
    return ground,groups,knots


def split(polys,k,x):
    result=[]
    for p in polys:
        h=p[:,k]-x
        if h.min()<-1.e-10 and h.max()>1.e-10:
            result.extend((clip(p,h),clip(p,-h)))
        else:result.append(p)
    return result


def mesh(ground,knots,names):
    tiles=defaultdict(dict)
    faces=defaultdict(list)
    for i,p in ground:
        name=names[i//4]
        table=tiles[name]
        sections=split([p],7,COAST)
        a,b=p[:,5].min(),p[:,5].max()
        for s in knots[(knots[:,0]>a)&(knots[:,0]<b),0]:
            sections=split(sections,5,s)
        for c in sections:
            # Ground is affine in each polygon. Along upward banks a wider
            # margin is covered, on low banks only the very edge disappears.
            t=np.clip(1.-c[:,7]/COAST,0.,1.)
            edge=.009+.32*np.clip(c[:,6],0.,.28)
            z=c[:,2]+FILM-t*(FILM+edge)-np.interp(c[:,5],*knots.T)
            coord=np.stack([c[:,0]*SCALE,c[:,1]*SCALE,z*Z_SCALE,
                            c[:,3]*1.e7,c[:,4]*1.e5],axis=1)
            coord=np.rint(np.round(coord,5)).astype(np.int64)
            indices=[]
            for row in coord:
                key=tuple(row[:2])
                if key not in table:table[key]=(len(table),row)
                k,r=table[key]
                check(abs(r[2]-row[2])<=1,'height discontinuity')
                if k not in indices:indices.append(k)
            if len(indices)<3:continue
            xy=np.array(list(dict.fromkeys(map(tuple,coord[:,:2]))))
            # Prefer the fan with the largest minimum projected face area.
            options=[]
            for j in range(len(indices)):
                d=np.roll(xy,-j,axis=0)-xy[j]
                options.append(-cross(d[1:-1],d[2:]).max())
            j=int(np.argmax(options))
            ids=indices[j:]+indices[:j]
            check(options[j]>0,'degenerate polygon')
            faces[name].extend((ids[0],a,b) for a,b in zip(ids[1:],ids[2:]))
    return {name:collapse(np.array([p for k,p in tile.values()]),np.array(faces[name]))
            for name,tile in tiles.items()}


def collapse(v,f):
    """Weld sub-3 mm slivers locally. Preserve seams, station pins and the banks."""
    uv=v[:,3:]/[1.e7,1.e5]
    level=np.isin(v[:,3],[-8000000,0,8000000])
    end=(v[:,4]==v[:,4].min())|(v[:,4]==v[:,4].max())
    stations=np.unique(v[v[:,3]==0,4])
    priority=end*10+level*5+np.isin(v[:,4],stations)*2+(np.abs(v[:,3])==7333333)
    for _ in range(50):
        edges=np.stack([f,np.roll(f,1,axis=1)],axis=2).reshape(-1,2)
        edges=np.unique(np.sort(edges,axis=1),axis=0)
        d=np.linalg.norm(v[edges[:,0],:2]-v[edges[:,1],:2],axis=1)
        short=np.where(d<.003*SCALE)[0]
        if not len(short):break
        for i in short[np.argsort(d[short])]:
            a,b=edges[i]
            if priority[b]>priority[a]:a,b=b,a
            if end[b]:continue
            changed=np.where(f==b,a,f)
            changed=changed[(np.diff(np.sort(changed,axis=1),axis=1)>0).all(1)]
            xy=v[changed,:2]
            if (cross(xy[:,1]-xy[:,0],xy[:,2]-xy[:,0])>=0.).any():continue
            u=uv[changed].astype('f4').astype(float)
            if (cross(u[:,1]-u[:,0],u[:,2]-u[:,0])>=0.).any():continue
            f=changed
            break
        else:break
    keep,remap=np.unique(f,return_inverse=True)
    return v[keep],improve(v[keep],remap.reshape(f.shape))


def improve(v,f):
    """Flip sliver diagonals if their height interpolation changes by <0.5 mm."""
    xyz=v[:,:3]/[SCALE,SCALE,Z_SCALE]
    uv=(v[:,3:]/[1.e7,1.e5]).astype('f4').astype(float)
    def altitude(tri):
        q=xyz[tri,:2]
        lengths=np.linalg.norm(np.roll(q,1,axis=1)-q,axis=2)
        return -cross(q[:,1]-q[:,0],q[:,2]-q[:,0])/lengths.max(1)
    for i in np.where(altitude(f)<.001)[0]:
        for a,b,c in (np.roll(f[i],k) for k in range(3)):
            shared=np.where((f==a).any(1)&(f==b).any(1))[0]
            if len(shared)!=2 or uv[a,0]==uv[b,0]==0.:continue
            j=next(k for k in shared if k!=i)
            d=next(k for k in f[j] if k!=a and k!=b)
            new=np.array([[a,d,c],[b,c,d]])
            u=uv[new]
            if altitude(new).min()<.001 or (cross(u[:,1]-u[:,0],u[:,2]-u[:,0])>=0.).any():continue
            da,dc=xyz[b]-xyz[a],xyz[d]-xyz[c]
            t=np.linalg.solve(np.stack([da[:2],-dc[:2]],axis=1),xyz[c,:2]-xyz[a,:2])
            if abs(xyz[a,2]+da[2]*t[0]-xyz[c,2]-dc[2]*t[1])>.0005:continue
            f[i],f[j]=new
            break
    return f


def header(folder,out,records):
    # Store local XY in 1/256 cm. World Z in micrometres. Preserve source UV
    # orientation and sub-texel alignment at both ends of each tile.
    def rows(items,n):
        for i in range(0,len(items),n):
            yield '    '+''.join('{'+','.join(map(str,p))+'},' for p in items[i:i+n])+'\n'
    nodes=[]
    faces=[]
    tiles=[]
    for name,(v,f) in sorted(out.items()):
        origin,count,h=records[name]
        a=v.copy()
        a[:,:2]-=np.rint(origin[:2]*SCALE).astype(np.int64)
        check(origin[2]==0 and abs(a[:,:2]).max()<2**24 and abs(a).max()<2**31 and len(v)<65536,'node bounds')
        tiles.append(f'    {{"{name}",{count},0x{h:016x}ULL,{len(nodes)},{len(a)},{len(faces)},{len(f)}}},\n')
        nodes.extend(a)
        faces.extend(f)
    text="""// Generated by Tests/StreamFit.py from in-game MI78, MI167 and crossing decks.
// Placements © OpenStreetMap contributors, ODbL 1.0. No surveyed elevations.
#pragma once
#include <cstdint>
#include <string_view>
namespace PosadkaBake::StreamFit::Data
{
struct Tile
{
    std::string_view Name;
    uint32_t Spans;
    uint64_t Hash;
    uint32_t FirstVertex,VertexCount,FirstFace,FaceCount;
};
inline constexpr Tile Tiles[]={
"""+''.join(tiles)+"};\ninline constexpr int32_t Nodes[][5]={\n"+''.join(rows(nodes,2))
    text+="};\ninline constexpr uint16_t Faces[][3]={\n"+''.join(rows(faces,6))+"};\n}\n"
    (folder/'P35StreamData.h').write_bytes(text.encode('utf-8'))


def main():
    opt=configure()
    check(opt.end,'pass --end')
    opt.out.mkdir(exist_ok=True,parents=True)
    scene=list(files(opt,json.loads((DATA/'runtime/world.json').read_bytes())))
    records,names,s,q=load(scene)
    ground,groups,knots=profile(scene,q,s[-1])
    out=mesh(ground,knots,names)
    check(set(records)==set(out),'missing tile')
    header(opt.out,out,records)
    write(opt.out/'StreamCovers.csv','mi span_first span_last s0_m s1_m bury_below_ground_m',
          [[*g[:3],*np.round([*g[3:5],g[5]+.12],6)] for g in groups])
    print('MI167 length m',round(s[-1],6),'tiles',len(out),'ground intersections',len(ground))
    print('vertices',sum(len(v) for v,f in out.values()),'triangles',sum(len(f) for v,f in out.values()))


if __name__=='__main__':
    main()
