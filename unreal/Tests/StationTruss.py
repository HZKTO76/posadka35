"""Audit the five trusses on detail_39. Distances in mm, P35M tile-local.
From unreal/, python3 -B Tests/StationTruss.py [before after out]
© OpenStreetMap contributors, ODbL 1.0. Static analysis of the exported triangles.
"""
import argparse
from pathlib import Path

import numpy as np

from CatenaryCheck import decode, save
from NorthPlants import check, read


TOL = .03
N = 246
BASE = 23962
POST = 832 + 72*np.arange(5)
START = np.column_stack((POST,POST+24,POST+48,BASE+24*np.arange(5*(N-1)).reshape(5,-1)))
WINDING = np.array([[0,1,2],[0,2,3]])
QUADS = (4*np.arange(6)[:,None,None]+WINDING).reshape(12,3)


def source(before,after):
    check((before/'city_39.p35').read_bytes()==(after/'city_39.p35').read_bytes(),'city changed')
    old,new = [list(read(path/'detail_39.p35')) for path in (before,after)]
    check(len(old)==26 and old[:3]==new[:3] and old[4:]==new[4:],'detail sections')
    src,_,prev=decode(old[3])
    v,n,f=decode(new[3])
    check((len(src),len(prev))==(BASE,21214) and
          (len(v),len(f))==(BASE+245*5*24,21214+245*5*12),'counts')
    keep=np.ones(BASE,bool)
    keep[POST[:,None]+48+np.arange(24)]=False
    def raw(block):
        return np.frombuffer(block[3][1],'u1').reshape(-1,36)[:BASE][keep]
    check(np.array_equal(raw(old),raw(new)) and np.array_equal(prev,f[:len(prev)]),'prefix')
    check(np.array_equal(f[len(prev):].reshape(-1,12,3),
                         START[:,3:].reshape(-1,1,1)+QUADS),'new block topology')
    for k in START[:,:3].ravel():
        ids=(prev>=k)&(prev<k+24)
        check(np.array_equal(prev[ids.any(1)],k+QUADS),'old block topology')
    ids=START[:,:,None]+np.arange(24)
    # UVs run in metres along each planar face, including the two caps.
    uv=np.frombuffer(new[3][1],'<f4').reshape(-1,9)[ids[:,2:],6:8].astype(float)
    delta=np.array([1,2,3,0])+np.arange(6)[:,None]*4
    def edges(data):
        return np.linalg.norm(data[:,:,delta.ravel()]-data,axis=-1)
    check(np.max(abs(edges(uv)-edges(v[ids[:,2:]])))<=TOL*.001,'UV scale')
    return 1000*src,1000*src[prev[6334:]],n[ids],1000*v[ids]


def sat(p,n,tol=TOL):
    """Signed separation of the 15 OBB projections, in mm."""
    a,b=np.triu_indices(len(p),1)
    lo,hi=p.min(1),p.max(1)
    keep=np.all(np.maximum(lo[a],lo[b])<=np.minimum(hi[a],hi[b])+tol,axis=1)
    a,b=a[keep],b[keep]
    axes=n[:,[16,0,4]]
    x,y=axes[a],axes[b]
    d=np.cross(x[:,:,None,:],y[:,None,:,:]).reshape(-1,9,3)
    length=np.linalg.norm(d,axis=2,keepdims=True)
    dirs=np.concatenate((x,y,np.divide(d,length,out=np.zeros_like(d),where=length>1.e-7)),axis=1)
    def separation(u,v,axis):
        A=u@axis.transpose(0,2,1)
        B=v@axis.transpose(0,2,1)
        gap=np.maximum(A.min(1)-B.max(1),B.min(1)-A.max(1))
        gap[np.linalg.norm(axis,axis=2)<.5]=-np.inf
        return gap.max(1)
    gap=separation(p[a],p[b],dirs)
    a,b,gap=[arr[gap<=tol] for arr in (a,b,gap)]
    # Each truss must be connected within itself and also to both old masts.
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    edge=coo_matrix((np.ones(len(a)),(a,b)),shape=(len(p),len(p)))
    components=connected_components(edge,directed=False,return_labels=False)
    truss=connected_components(edge.tocsr()[2:,2:],directed=False,return_labels=False)
    return a,b,-gap,components,truss


def unit(d):
    return d/np.linalg.norm(d,axis=-1,keepdims=True)


def geometry(p,n):
    # Identical coordinates required across all six faces, even where UVs
    # or normals split. The two end caps are triangles 8..11 of each member.
    corners=[0,1,2,3,6,7,10,11]
    index=np.array([0,1,2,3, 3,2,4,5, 5,4,6,7, 7,6,1,0, 1,6,4,2, 7,0,3,5])
    check(np.array_equal(p,p[:,:,corners][:,:,index]),'open seam')
    tri=index[QUADS]
    edge=8*tri+np.roll(tri,-1,axis=1)
    rev=8*np.roll(tri,-1,axis=1)+tri
    check(len(np.unique(edge))==36 and np.array_equal(np.sort(edge.ravel()),
          np.sort(rev.ravel())),'incidence')
    t=p[:,:,QUADS]
    g=np.cross(t[:,:,:,2]-t[:,:,:,0],t[:,:,:,1]-t[:,:,:,0])
    norm=np.linalg.norm(g,axis=3)
    dot=(g[...,None,:]*n[:,:,QUADS]).sum(4)/np.maximum(norm,1.e-12)[...,None]
    offset=t[:,:,:,0]-p.mean(2)[:,:,None]
    inward=(g*offset).sum(3)<=0
    bad=inward|(dot.min(3)<=0)
    return t,int((norm==0.).sum()),int((bad&(norm>0.)).sum()),int(bad[:,:,8:].sum()),norm.min()/2,dot.min()


def coincident(t,a,b,n,tol=TOL):
    """All inter-member triangles. Limit both plane error and in-plane overlap."""
    lo,hi=t.min(2),t.max(2)
    m,i,j=np.where(np.all(np.maximum(lo[a,None],lo[b,:,None])<=
                            np.minimum(hi[a,None],hi[b,:,None])+tol,axis=-1))
    u,v=t[a[m],j],t[b[m],i]
    def normal(p):
        return unit(np.cross(p[:,2]-p[:,0],p[:,1]-p[:,0]))
    A,B=normal(u),normal(v)
    err1=abs(((v-u[:,:1])*A[:,None]).sum(2)).max(1)
    err2=abs(((u-v[:,:1])*B[:,None]).sum(2)).max(1)
    keep=np.maximum(err1,err2)<=tol
    # Float32 perturbations at the tips of long triangles can rotate the
    # geometric normal enough to fail a far-side extrapolation. Include
    # pairs that share a nominal axis and fit in the same thin slab.
    C,D=n[a[m],QUADS[j,0]],n[b[m],QUADS[i,0]]
    aligned=np.linalg.norm(np.cross(C,D),axis=1)<1.e-6
    slab=(np.concatenate((u,v),axis=1)*C[:,None]).sum(2)
    keep|=aligned&(np.ptp(slab,axis=1)<=tol)
    u,v=u[keep],v[keep]
    side=np.concatenate((np.roll(u,-1,axis=1)-u,np.roll(v,-1,axis=1)-v),axis=1)
    axis=unit(np.cross(A[keep,None],side)).transpose(0,2,1)
    x,y=u@axis,v@axis
    margin=np.minimum(x.max(1)-y.min(1),y.max(1)-x.min(1)).min(1)
    return np.column_stack((a[m],j,b[m],i))[keep][margin>tol]


def fittings(src,p,wiremesh):
    rings=[]
    get=[]
    for j,post in enumerate(POST):
        old=src[post+48:post+72]
        first,second=p[j,:2].mean(1)
        axis=unit(second-first)
        base=np.r_[first[:2],old[:,2].min()]
        check(abs(np.linalg.norm(second-first)-28600)<TOL and abs(axis[2])<1.e-6,'mast centres')
        # Positive Y is perpendicular to the span and on the first lower chord side.
        frame=np.stack((axis,[-axis[1],axis[0],0],[0,0,1]),axis=1)
        local=(p[j,2:]-base)@frame
        check(abs(local[0].mean(0)-[14300,230,42]).max()<TOL and
              abs(local.min((0,1))-[-120,-280,0]).max()<TOL and
              abs(local.max((0,1))-[28720,280,900]).max()<TOL,'truss bounds')
        # Conservative rejection of ALL wire triangles against the new steel.
        # Project the entire truss footprint including both mounting plates.
        mask=(wiremesh[:,:,:2].max(1)>=p[j,2:,:,:2].min((0,1))).all(1)
        mask&=(wiremesh[:,:,:2].min(1)<=p[j,2:,:,:2].max((0,1))).all(1)
        candidates=wiremesh[mask]
        clearance=p[j,2:-2,:,2].min()-candidates[:,:,2].max()
        check(clearance>2.-TOL,'unintended wire contact')
        # Recover the actual open terminal rings, not nominal samples.
        wire=src[10872+4*490:BASE]
        for k,x in enumerate((3200,8000)):
            centre=base+x*axis
            end=wire[(abs(wire[:,2]-centre[2]-2)<TOL)&
                     (np.linalg.norm(wire[:,:2]-centre[:2],axis=1)<35)]
            check(len(end)==16,'socket end ring')
            radius=np.linalg.norm(end[:,:2]-centre[:2],axis=1)
            check(np.max(abs(radius-32.5))<TOL,'socket radius')
            plate=local[-2+k]
            check(abs(plate.mean(0)-[x,0,34.5]).max()<TOL and
                  abs(np.ptp(plate,axis=0)-[105,456,69]).max()<TOL,'plate')
            seat=p[j,-2+k]
            match=(candidates.max(1)>=seat.min(0)).all(1)&(candidates.min(1)<=seat.max(0)).all(1)
            terminal=candidates[match]
            check(len(terminal)==32 and np.all(terminal[:,:,2].min(1)<seat[:,2].min()) and
                  np.all(terminal[:,:,2].max(1)>seat[:,2].min()) and
                  np.max(np.linalg.norm(terminal[:,:,:2]-centre[:2],axis=2))<=32.5+TOL,
                  'plate contacts outside socket')
            get.append([j,1-k,x,*centre,*end.mean(0),radius.min(),radius.max(),len(terminal),clearance])
            rings.append(end)
    return np.array(rings),get


def bearing(p,rings):
    # Plate bottom is face 2 (+Y of a plate points up). Check its
    # four side half-planes against every socket end, with either winding.
    bottom=p[:,-2:,8:12].reshape(-1,4,3)
    check(np.all(np.ptp(bottom[:,:,2],axis=1)==0),'sloping plate underside')
    u=bottom[:,:,:2]
    edges=np.roll(u,-1,axis=1)-u
    side=unit(np.stack((-edges[:,:,1],edges[:,:,0]),axis=2))
    side*=np.sign((side*(u.mean(1,keepdims=True)-u)).sum(2))[:,:,None]
    inset=((rings[:,:,None,:2]-u[:,None])*side[:,None]).sum(3).min((1,2))
    recess=rings[:,:,2].min(1)-bottom[:,:,2].max(1)
    # Also check a full nominal circle, including space between sampled corners.
    circle=((rings[:,:,:2].mean(1,keepdims=True)-u)*side).sum(2).min(1)-32.5
    return np.stack((inset,circle,recess),axis=1)


def controls(p,n):
    # Negative controls on in-memory copies only. Restore the previous
    # alignment of neighbouring diagonals and detach a different brace.
    q=p[0].copy()
    q[5]-=6*n[0,5,0]
    q[155,:,2]+=3000.
    a,b,_,whole,inner=sat(q,n[0])
    check(whole==2 and inner==2,'missed detached brace')
    pairs=coincident(q[:,QUADS],a,b,n[0])
    check(((pairs[:,0]==4)&(pairs[:,2]==5)).any(),'missed coplanar brace')


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    for key,default in zip(('before','after','out'),('Wires/After','Truss/After','Truss/Audit')):
        ap.add_argument(key,type=Path,nargs='?',default=Path('Saved/Platform')/default)
    args=ap.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    src,wiremesh,n,p=source(args.before,args.after)
    controls(p,n)
    rings,where=fittings(src,p,wiremesh)
    check(abs(np.linalg.norm(n,axis=3)-1.).max()<1.e-6,'normal length')
    axes=n[:,:,[16,0,4]]
    q=(p-p.mean(2,keepdims=True))@axes.swapaxes(-1,-2)
    check(abs(abs(q)-abs(q).mean(2,keepdims=True)).max()<TOL,'rectangular section')
    support=bearing(p,rings)
    save(args.out,'TrussSockets','portal track station_mm x_mm y_mm old_bottom_mm '
         'ring_x_mm ring_y_mm ring_z_mm radius_min_mm radius_max_mm plate_faces steel_gap_mm edge_mm circle_edge_mm recess_mm',
         [a+list(b) for a,b in zip(where,support)])
    check(support[:,:2].min()>20-TOL and abs(support[:,2]-2).max()<TOL,'socket support')
    rows=[]
    table=[]
    reference=[]
    for k in range(-1,7):
        step=10.*2.**(-k) if k>=0 else 0.
        for rule in (('even','up') if step else ('source',)):
            def quant(x):
                if not step:return x
                z=(x*.1).astype('f4').astype(float)*(10./step)
                return step*(np.rint(z) if rule=='even' else np.floor(z+.5))
            grid=quant(p)
            t,flat,flip,caps,area,dot=geometry(grid,n)
            inset,circle,recess=bearing(grid,quant(rings)).min(0)
            if not step:check(dot>.99999,'triangle normals')
            drift=np.linalg.norm(grid-p,axis=3).max()
            pairs=seams=0
            components=inside=0
            minimum=float('inf')
            for j in range(5):
                a,b,depth,whole,inner=sat(grid[j],n[j])
                co=coincident(t[j],a,b,n[j])
                pairs+=len(a)
                seams+=len(co)
                components+=whole
                inside+=inner
                minimum=min(minimum,depth.min())
                if not step:
                    reference.append(np.column_stack((a,b)))
                    counts=np.bincount(a,minlength=N+2)+np.bincount(b,minlength=N+2)
                    rows.append([j,len(a),whole,inner,counts[0],counts[1],counts[2:].min(),
                                 depth.min(),a[depth.argmin()],b[depth.argmin()],len(co)])
                    check(counts[:2].min()==2 and counts[2:].min()>=2,'weak connection')
                elif step<=.3125:
                    check(np.array_equal(reference[j],np.column_stack((a,b))),'contact graph')
            table.append([step,rule,flat,flip,caps,area,dot,drift,pairs,components,inside,
                          minimum,seams,inset,circle,recess])
            print(' '.join(str(round(x,5)) if isinstance(x,float) else str(x) for x in table[-1]))
    save(args.out,'TrussContacts','portal contacts components truss_components mast0 mast1 '
         'min_neighbours min_sat_mm a b coplanar_tri_pairs',rows)
    save(args.out,'TrussPrecision','grid_mm tie flat flipped broken_cap_faces min_area_mm2 '
         'min_normal_dot max_drift_mm contacts components truss_components min_sat_mm '
         'coplanar_tri_pairs socket_edge_mm circle_edge_mm recess_mm',table)
    for row in table:
        if row[0]<=.3125:
            check(not sum(row[2:5]) and row[8:11]==[3470,5,5] and row[11]>18 and
                  not row[12] and min(row[13:15])>19 and row[15]>1.5,('precision',row))

if __name__=='__main__':
    main()
