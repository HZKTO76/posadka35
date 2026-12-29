"""Read the actual P35M buffers back from TYRE_CONTACT and compare with the CPU fixture.

From unreal with NumPy, SciPy, DXC, a Vulkan 1.0 device and vulkan==1.3.275.1:
python3 -B Tests/DispatchGrade.py Saved/Partial.XXXXXX --dxc /path/to/dxc > Saved/dispatch.csv
The optional --old path must name make_materials.py from 961805f.
"""
import argparse
from contextlib import ExitStack
import csv
from pathlib import Path
import sys

import numpy as np

from PartialGrade import KEY, PROFILES, load, mesh, normals, offset, seated, smooth, tread_mask, unit
from TyreDispatch import compile_contact, dispatch


def run(root, shader, rows, model, side, linear, *, free_lugs=True):
    path = root/f"stock_{PROFILES[model]}_tyre_{'r' if side>0 else 'l'}.p35"
    vertices, f = mesh(path)
    p = vertices[:, :3]
    used = np.unique(f)
    ref = normals(p, f)
    valid = np.linalg.norm(ref,axis=1)>1.e-6
    lugs = tread_mask(vertices, f, np.arange(len(p))) if model==17 else None
    for key,r in rows.items():
        if key[:2]!=(model,side) or key[-1] not in (1, 3, 10, 17, 82, 192, 238):
            continue
        s, w = r["scale"], r["width"]
        dims = np.array([s,w,s])
        metric = np.array([s*w, s*s, s*w])**2
        normal = np.array([r["nx"],r["axis"],r["nz"]])
        plane = normal*dims
        along = unit(np.array([normal[2], 0., -normal[0]]))
        road = -unit(plane[[0,2]])
        height, drop, rim = (r[k] for k in ("height","drop","flange"))
        for grade in (-10., -2.95, 0., 2.95, 10.):
            up = unit(normal+along*(grade*.01))
            gravity = -unit(up[[0,2]])
            weights = [r["weight"]]
            # Include transitions for small loads, which do not appear in this trace.
            if key[2:]==(0,10,3) and abs(grade)==10.:
                weights.extend((0., .025, .1, .15, .24, .25, .5, 1.))
            for weight in weights:
                cpd = [drop,r["tear"],0.,side,rim,r["shift"],r["angle"],r["arc"],
                       *([0.]*12),*plane,height,weight,float(model==17),1.]
                # Clear() only resets CPD24. A stale plane must have no effect.
                result = shader(vertices,cpd,up)
                if not weight:
                    cleared = cpd.copy()
                    cleared[20:24] = [0.]*4
                    if not np.array_equal(result,shader(vertices,cleared,up)):
                        raise ValueError(("stale plane",key))
                blend = weight if linear else weight+(1.-weight)*float(smooth(0.,.25,weight))
                axis = unit((1.-blend)*gravity+blend*road)
                q = p+offset(p,drop,r["tear"],0.,side,rim,axis,True,r["shift"],r["angle"],r["arc"],heel=not linear)
                expected = seated(p,q,plane,height,drop,rim,side,weight,lugs=lugs,first_down=axis,
                                  heel=not linear,free_lugs=free_lugs,tear=r["tear"])
                delta = 10.*np.linalg.norm((expected-result)*dims,axis=1)
                low = 10.*(result[used]@plane+height).min()
                turns = valid & (((normals(result,f)*ref)@metric)<0.)
                yield (*key,grade,weight,int(weight!=r["weight"]),len(p),delta.max(),
                       low,turns.sum(),10.*(expected[used]@plane+height).min())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root", type=Path)
    cli.add_argument("--dxc", default="dxc")
    cli.add_argument("--old", type=Path)
    args = cli.parse_args()
    src = args.old or Path("Content/Python/make_materials.py")
    rows = load(args.root/"poses.csv")
    out = csv.writer(sys.stdout,lineterminator="\n")
    out.writerow((*KEY,"grade_pct","weight","synthetic_weight","vertices","max_delta_mm",
                  "low_mm","turns","reference_low_mm"))
    bad, count = [], 0
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(args.dxc, src), 65536)
        for model in (3,17):
            for side in (-1,1):
                for row in run(args.root,shader,rows,model,side,args.old is not None,free_lugs=not args.old):
                    count += 1
                    out.writerow(row)
                    if (not np.isfinite(row).all() or row[9]>.1 or abs(row[10]-row[12])>.001
                            or (not args.old and not row[7] and (row[10]<-4.77 or row[11]))):
                        bad.append(row)
                sys.stdout.flush()
                if not args.old:
                    # CPD26 belongs to a mesh. Force the other input on the same
                    # buffer to check that its previous response is preserved.
                    def unreinforced(vertices,cpd,up):
                        return shader(vertices,cpd[:-1]+[0.],up)
                    for row in run(args.root,unreinforced,rows,model,side,True):
                        if not np.isfinite(row).all() or row[9]>.1 or abs(row[10]-row[12])>.001:
                            bad.append(row)
    if bad or count!=904:
        raise ValueError((count,len(bad),bad[:2]))


if __name__=="__main__":
    main()
