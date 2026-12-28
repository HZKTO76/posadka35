"""Exercise separate rim hardware on the actual baked P35M coordinates.
After RimFittings and FittingClearance run from unreal/
python Tests/FittingSurface.py Saved/Valve/ready/marked Saved/Valve/ready/Clearance.csv
"""
import csv
from math import pi
from pathlib import Path
import sys
import numpy as np

from RimSurface import sections, groups, normals
from TyreSurface import fittings_offset


def hardware(path):
    raw=path.read_bytes()
    layers=list(sections(path))
    m,v,tri=layers[2]
    assert m==1 and len(layers)==3
    start=24+sum(12+36*len(nodes)+12*len(ids) for _,nodes,ids in layers[:2])
    tags=np.ndarray((len(v),),np.uint8,buffer=raw,offset=start+35,strides=(36,))
    assert np.all(tags[tri]==tags[tri[:,0],None])
    return v[:,:3],tags,tri


def compare(table):
    # One independent check for every distinct tag / side / loading state.
    cache={}
    worst=0.
    n=0
    for row in csv.DictReader(table):
        tag=int(row["tag"])
        side=1 if row["name"].endswith("_r") else -1
        dent=tuple(float(row[k]) for k in ("depth_cm","axis","arc"))
        key=(tag,side,dent)
        if key not in cache:
            x,y,z=fittings_offset([[0.,0.,0.]],[tag],side,[dent])[0]
            cache[key]=(10.*np.hypot(x,z),-side*y*10.)
        radial,axial=cache[key]
        worst=max(worst,abs(radial-float(row["radial_mm"])),abs(axial-float(row["axial_mm"])))
        assert int(row["seat_pairs"]) and not int(row["outer_pairs"])
        n+=1
    assert n==50694 and worst<.0001,(n,worst)
    print(f"contacts={n}, max disagreement with C++ {worst:.8f} mm",file=sys.stderr)


def profile(path):
    xyz,tags,tri=hardware(path)
    side=1 if path.stem.endswith("_r") else -1
    parts={int(t):tags==t for t in np.unique(tags) if 0<t<30}
    valve,=[t for t in parts if t in (1,2,27,28,29)]
    assert not fittings_offset(xyz,tags,side).any()
    assert not fittings_offset(xyz,tags,side,[(0.,2.,.42)]*4).any()
    cap=tri[tags[tri[:,0]]==30]
    old=normals(xyz,cap)
    lens=np.linalg.norm(old,axis=1)
    minimum=area=1.
    peak=0.
    cases=list(groups())
    phase=2. if side==1 else pi-2.
    if len(cap):
        assert min(lens)>1.e-9
        # Repeated sectors are intentionally harsher than normal wheel damage.
        for a in np.linspace(-pi,pi,72,endpoint=False):
            cases.append(((1.8,a,.8),)*4)
        for a in (0.,.10,-.10,.25,-.25,.45,-.45):
            for d in (.5,1.,1.55,1.8):
                cases.append(((d,phase+a,.42+.38*np.sqrt(d/1.8)),))
    for t,keep in parts.items():
        # Centre of the rings on the mesh, independent of the tag to phase conversion.
        pts=xyz[keep]
        x,_,z=(pts.min(axis=0)+pts.max(axis=0))*.5
        angle=np.arctan2(z,x)
        cases.append(((1.8,angle,.42),))
        other=(angle+2.*pi)%(2.*pi)-pi
        assert not fittings_offset(pts,tags[keep],side,[(1.8,other,.8)]).any()
        at=fittings_offset(pts,tags[keep],side,[(1.8,angle,.42)])[0]
        assert np.dot(at[[0,2]],[x,z])<0. and abs(at[0]*z-at[2]*x)<.0001
    for bends in cases:
        shift=fittings_offset(xyz,tags,side,bends)
        assert np.isfinite(shift).all() and not shift[tags==0].any()
        assert np.allclose(shift,fittings_offset(xyz,tags,side,bends[::-1]),atol=1.e-12,rtol=0.)
        for keep in parts.values():
            group=shift[keep]
            assert np.all(group==group[0]),"rigid fitting stretched"
        # Conservative bound using the largest radius and width scales in the fleet.
        bound=np.linalg.norm(shift*np.array([34.32/28.08,1.,34.32/28.08]),axis=1)
        peak=max(peak,bound.max())
        moved=xyz+shift
        if len(cap):
            new=normals(moved,cap)
            after=np.linalg.norm(new,axis=1)
            assert min(after)>1.e-9
            minimum=min(minimum,(np.sum(new*old,axis=1)/(lens*after)).min())
            area=min(area,(after/lens).min())
        if valve==29:
            stem=moved[parts[29]]
            bolts=moved[(tags>=3)&(tags<=26)]
            # A lower bound with the known cylindrical radii of the separate parts.
            centre=(stem.min(axis=0)+stem.max(axis=0))*.5
            assert np.linalg.norm(bolts[:,[0,2]]-centre[[0,2]],axis=1).min()>.56
    assert peak<2.7 and minimum>0.,(path,peak,minimum)
    print(f"{path.stem},{len(cases)},{len(parts)},{len(cap)},{peak*10:.6f},{minimum:.6f},{area:.6f}")
    return (len(cases),len(parts),int(len(cap)>0))


if __name__=="__main__":
    root=Path(sys.argv[1])
    with Path(sys.argv[2]).open() as table:
        compare(table)
    rows=[]
    print("rim,cases,rigid_parts,cover_triangles,bound_mm,min_cover_cos,min_cover_area_ratio")
    for path in sorted(root.glob("*.p35")):
        name=path.stem
        if name.startswith("mod_rims_0_"):continue
        if name.startswith("mod_rims_") or (name.startswith("stock_") and "_rim" in name):
            rows.append(profile(path))
    cases,parts,covers=np.sum(rows,axis=0)
    assert (len(rows),parts,covers)==(234,426,6)
    print(f"profiles={len(rows)}, cases={cases}, parts={parts}, covers={covers}",file=sys.stderr)
