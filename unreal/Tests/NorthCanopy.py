"""Static MI62 cutout test for the three firs close to lanes 6 and 7.
From unreal/, run with NorthContinuation.py. Does not edit the scene.
© OpenStreetMap contributors, ODbL 1.0. Engine coordinates, metres.
"""
from functools import lru_cache
import json
import math

import numpy as np
from PIL import Image

from CityLinks import interval
from NorthPlants import DATA, catalog, check, model, read, write

# Road, segment, station of each measured pose.
# The position of the front and rear bumper stays on a straight section.
TARGETS = {('nature_9',96):(151,0,-17.7),
           ('nature_10',65):(229,1,15.6),
           ('nature_10',66):(229,1,16.6)}


def nearest(pos,tri):
    # Distance to projected triangles including walls and enclosed points.
    d=np.roll(tri,-1,axis=1)-tri
    r=pos-tri
    side=d[:,:,0]*r[:,:,1]-d[:,:,1]*r[:,:,0]
    if ((side.min(1)>1.e-9)|(side.max(1)<-1.e-9)).any():
        return 0.
    t=np.clip((d*r).sum(2)/np.maximum(1.e-15,(d*d).sum(2)),0.,1.)
    return np.linalg.norm(r-t[:,:,None]*d,axis=2).min()


def z_at(pos,tri):
    use=((tri[:,:,:2].max(1)>=pos)&(tri[:,:,:2].min(1)<=pos)).all(1)
    return max(h[2] for t in tri[use] if (h:=interval(pos,pos,t)))


@lru_cache(maxsize=1)
def mask():
    mat=json.loads((DATA/'materials.json').read_bytes())[62]
    check(mat['type']=='Cutout' and mat['opacity']==1. and not mat.get('canopy'),'MI62 changed')
    # make_materials.py uses the generic 0.33 Cutout for MI62, not the
    # Canopy shader. Original texture at mip zero, no BC compression.
    image=np.asarray(Image.open(DATA/'textures'/(mat['base']+'.png')))[:,:,3]
    check(image.shape==(1024,640),'unexpected MI62 resolution')
    return image


@lru_cache(maxsize=64)
def texel_centres(uv):
    # Source texel centres on a four-pixel grid. The same UV may appear
    # on different triangles. Do not treat this count as visible area.
    alpha=mask()
    h,w=alpha.shape
    v=np.array(uv).reshape((3,2))*[w,h]
    a,b,c=v
    lo=v.min(0).astype(int)
    hi=np.ceil(v.max(0)).astype(int)
    j,i=np.mgrid[lo[1]:hi[1]:4,lo[0]:hi[0]:4]
    use=alpha[j,i]>=.33*255.
    x,y=i[use],j[use]
    uv=np.stack((x+.5,y+.5),axis=1)
    if abs(np.linalg.det([b-a,c-a]))<1.e-9:
        return np.empty((0,3)),np.empty((0,2))
    m=(uv-a)@np.linalg.inv([b-a,c-a])
    bary=np.column_stack((1.-m.sum(1),m))
    inside=(bary>=0.).all(1)
    return bary[inside],np.column_stack((x,y))[inside]


def witness(obj,axis,u,side,z):
    # Intersection with the solid interior of the nominal Niva box.
    # Width 1.68 m & length 3.74 m from PosadkaLineup::Layout(18).
    _,mesh,_,_,x,y,base,yaw,scale=obj
    c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    rot=scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
    longest=0.
    example=None
    hit_count=0
    faces=0
    for mat,buf,idx in read(DATA/'meshes'/(mesh+'.p35')):
        if mat!=62:
            continue
        vertices=np.frombuffer(buf,'<f4').reshape(-1,9)
        pos=vertices[:,:3].astype(float)*.01@rot+np.array([x,y,base])*.01
        local=pos.copy()
        local[:,:2]=(pos[:,:2]-axis)@np.stack((u,side),axis=1)
        local[:,2]-=z
        tris=np.frombuffer(idx,'<u4').reshape(-1,3)
        low=np.array([-1.87,-.84,.15])
        high=np.array([1.87,.84,2.15])
        hits=((local[tris].max(1)>=low)&(local[tris].min(1)<=high)).all(1)
        for i in np.flatnonzero(hits):
            indices=tris[i]
            weights,pixels=texel_centres(tuple(vertices[indices,6:8].ravel()))
            m=weights@local[indices]
            depth=np.minimum(m-low,high-m).min(1)
            accepted=depth>0.
            if not accepted.any():
                continue
            faces+=1
            hit_count+=accepted.sum()
            # Pick an opaque texel well inside the road vehicle volume.
            ok=mask()[pixels[:,1],pixels[:,0]]==255
            if not ok.any():
                continue
            best=np.argmax(np.where(ok,depth,-1.))
            if depth[best]>longest:
                example=(i,*pixels[best],*m[best],*list(weights[best]@pos[indices]))
                longest=depth[best]
    check(longest>.05,'no reliable cutout witness')
    return [hit_count,faces,*example,longest]


def positions(file):
    result={}
    for line in file.read_text(encoding='utf-8').splitlines():
        if not line.strip():
            continue
        name,i,x,y,z=line.split()
        key=name,int(i)
        xyz=np.array((float(x),float(y),float(z)))*.01
        check(key not in result and np.isfinite(xyz).all(),'bad position')
        result[key]=xyz
    check(result.keys()==TARGETS.keys(),'expected 3 positions from detail_96')
    return result


def static_pairs(tree,scene,margin=0.):
    """Conservative count of projected triangle overlaps in 3D.

    Test both face normals and all nine edge cross products. Nearly
    degenerate and coplanar cases may be flagged for review. Count the
    whole leaf cards, even if some of the texture is transparent.
    A nonnegative margin bounds arbitrary vertex displacement in metres.
    """
    check(math.isfinite(margin) and margin>=0.,'invalid displacement margin')
    lo,hi=tree.min(1)-margin,tree.max(1)+margin
    region=scene[((scene.max(1)>=lo.min(0))&(scene.min(1)<=hi.max(0))).all(-1)]
    count=0
    for first in range(0,len(region),32):
        part=region[first:first+32]
        i,j=np.nonzero(((hi[:,None]>=part.min(1)[None])&(lo[:,None]<=part.max(1)[None])).all(-1))
        if not len(i):
            continue
        a,b=tree[i],part[j]
        def normal(p):
            return np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
        axes=[normal(a),normal(b)]
        for u in range(3):
            for v in range(3):
                axes.append(np.cross(a[:,u]-a[:,u-1],b[:,v]-b[:,v-1]))
        vec=np.stack(axes,axis=1)
        lhs=(a[:,None]*vec[:,:,None]).sum(-1)
        rhs=(b[:,None]*vec[:,:,None]).sum(-1)
        # A displacement of length r can move a projection by r*|axis|.
        # A static separating axis with a larger gap still separates all poses.
        pad=1.e-8+margin*np.linalg.norm(vec,axis=-1) if margin else 1.e-8
        count+=int(((lhs.max(-1)>=rhs.min(-1)-pad)&(rhs.max(-1)>=lhs.min(-1)-pad)).all(-1).sum())
    return count


def test(world,groups,lines,out,after,paths=None):
    expected=positions(after)
    tile,=[t for t in world['tiles'] if t['deco']=='detail_96']
    origin=np.array(tile['center'][:2])*.01
    objects=list(catalog(world))
    pavement=np.concatenate([p[f]for kind,_,mat,p,f in groups if kind=='mesh' and mat==63])
    ground=np.concatenate([p[f]for kind,_,mat,p,f in groups if kind=='mesh' and mat==78])
    solid=np.concatenate([p[f] for kind,_,mat,p,f in groups if kind=='mesh' and mat not in (63,75,78)])
    decor=np.concatenate([p[f] for kind,_,mat,p,f in groups if kind=='deco'])
    decor=decor[decor[:,:,2].max(1)>-.3]  # submerged plane MI167 is at -2 m
    roots=np.array([o[4:6] for o in objects])*.01
    original=roots.copy()
    for j,o in enumerate(objects):
        if o[0]=='detail_96' and o[1:3] in expected:
            roots[j]=expected[o[1:3]][:2]
    trunk=np.array([o[3] for o in objects])
    radii=.22*np.array([o[-1] for o in objects])
    route=np.loadtxt(paths,delimiter=',',skiprows=1) if paths else None
    if route is not None:
        for lane in (6,7):
            data=route[route[:,0]==lane]
            check(len(data)>1400 and np.diff(data[:,1]).max()<=.201,'review sampled lane')
    records=[]
    locations=[]
    for idx,o in enumerate(objects):
        tile,mesh,inst,_,x,y,z,yaw,scale=o
        if tile!='detail_96' or (mesh,inst) not in TARGETS:
            continue
        road,k,station=TARGETS[mesh,inst]
        _,_,a,b,start,length=next(line for line in lines if line[:2]==(road,k))
        u=(b-a)/length
        right=np.array([-u[1],u[0]])
        root=np.array([x,y])*.01
        sign=np.sign((root-a)@right)
        n=right*sign
        center=a+u*(station-start)+n*1.30
        check(2.34<station-start<length-2.34,'pose crosses a polyline bend')
        lane=7 if sign>0. else 6
        candidate=u*sign
        chainage=''
        if route is not None:
            data=route[route[:,0]==lane]
            sample=data[np.linalg.norm(data[:,2:4]-center,axis=1).argmin()]
            check(math.dist(sample[2:4],center)<.65,'review route offset')
            center=sample[2:4]
            chainage=sample[1]
            candidate=np.array([math.cos(sample[4]),math.sin(sample[4])])
        z0=z_at(center,pavement)
        lateral=np.array([-candidate[1],candidate[0]])
        evidence=witness(o,center,candidate,lateral,z0)
        records.append([mesh,inst,road,k,station,lane,chainage,*center,z0,*candidate,*evidence])
        angle=math.radians(yaw)
        c,s=math.cos(angle),math.sin(angle)
        rot=scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        radius=model(mesh)[0]*scale
        for stage,xyz in enumerate((np.array([x,y,z])*.01,expected[mesh,inst])):
            pos=xyz[:2]
            tree=np.concatenate([(v@rot+xyz)[f] for _,v,f in model(mesh)[1]])
            # Stream() uses the distance to the square in the max norm.
            # Root only, ignoring camera offset and travel between frames.
            if stage:
                over=max(0.,np.max(abs(pos-origin))-130.)
                print(mesh,inst,'beyond 96 m',round(over,4),'root loading distance m',round(330.-over,4))
                check(330.-over-12.>310.,'review streaming margin')
            gap_wall=nearest(pos,solid[:,:,:2])-radius
            gap_deco=nearest(pos,decor[:,:,:2])-radii[idx]
            active=roots if stage else original
            gap_tree=np.min((np.linalg.norm(active-pos,axis=1)-radii-radii[idx])[trunk&(np.arange(len(objects))!=idx)])
            gap_road=min(math.dist(pos,A+np.clip((pos-A)@(B-A)/(L*L),0.,1.)*(B-A))
                         for _,_,A,B,_,L in lines)-2.75-radius
            gap_paths=''
            if route is not None:
                # Conservative disc about the nominal traffic box. This also
                # covers both front corners, for every reported heading.
                gap_paths=np.linalg.norm(route[:,2:4]-pos,axis=1).min()-radius-math.hypot(2.34,.95)
            city_hits,detail_hits=static_pairs(tree,solid),static_pairs(tree,decor)
            depth=z_at(pos,ground)-xyz[2]
            print(mesh,inst,'after',stage,'static pairs',city_hits,detail_hits,
                  'margins',*(round(g,4) for g in (gap_wall,gap_deco,gap_tree,gap_road)))
            locations.append([mesh,inst,stage,*xyz,(pos-root)@n,(pos-root)@u,depth,
                              gap_wall,gap_deco,gap_tree,gap_road,city_hits,detail_hits,gap_paths])
    check(len(records)==3,'missing selected canopy')
    write(out/'Canopy.csv','tree instance road segment control_s_m lane actual_s_m car_x car_y car_z dx dy alpha_samples alpha_faces '
          'tri texel_x texel_y local_x local_y local_z leaf_x leaf_y leaf_z inset_m',records)
    write(out/'Trees.csv','tree instance after root_x root_y root_z outward_m along_m embed_m '
          'crown_to_city_m trunk_to_decor_m trunk_to_trunk_m crown_to_strip_m city_pairs detail_pairs crown_to_paths_m',locations)
    for a,b in zip(locations[::2],locations[1::2]):
        check(abs(a[8]-b[8])<.001,'root depth changed')
        if route is not None:
            check(b[-1]>.1,'tree overlaps traffic corridor')
        check(min(b[9:13])>.1 and b[13]==b[14]==0,'tree obstruction after displacement')
