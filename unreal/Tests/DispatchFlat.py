"""Read back float32 TYRE_CONTACT on the complete TyreOnset --partial sequence.
Use the same commands and optional dependency as DispatchGrade.py.
"""
import argparse
from contextlib import ExitStack
import csv
from pathlib import Path
import sys

import numpy as np

from PartialGrade import KEY, PROFILES, load, mesh, normals
from TyreDispatch import compile_contact, dispatch


def scan(root, shader, rows, model, side, reference=None):
    path = root/f"stock_{PROFILES[model]}_tyre_{'r' if side>0 else 'l'}.p35"
    vertices, faces = mesh(path)
    points = vertices[:, :3]
    used = np.unique(faces)
    valid = np.linalg.norm(normals(points,faces),axis=1)>1.e-6
    dims = ref = None
    for key,r in rows.items():
        if key[:2] != (model,side):
            continue
        scale = np.array([r["scale"], r["width"], r["scale"]])
        if dims is None or not np.array_equal(dims, scale):
            dims = scale
            ref = normals(points*dims,faces)
            ref /= np.maximum(1.e-12,np.linalg.norm(ref,axis=1))[:,None]
        normal = np.array([r["nx"],r["axis"],r["nz"]])
        plane = dims*normal
        h = r["height"]
        cpd = [r["drop"],r["tear"],0.,side,r["flange"],r["shift"],r["angle"],r["arc"],
               *([0.]*12),*plane,h,r["weight"],float(model==17),1.]
        result = shader(vertices,cpd,normal)
        if reference is not None and not np.array_equal(result, reference(vertices,cpd,normal)):
            raise ValueError(("partial tear vertex positions changed",key))
        n = normals(result*dims,faces)
        area = np.linalg.norm(n,axis=1)
        cosine = (n*ref).sum(1)/np.maximum(1.e-12,area)
        low = 10.*(result[used]@plane+h).min()
        turns = valid & (cosine<0.)
        worst = np.argmin(np.where(valid,cosine,100.))
        wpo = 10.*np.linalg.norm((result[used]-points[used])*dims,axis=1).max()
        # Cross length in cm² is twice the area. Both sides of the tear are included.
        yield (*key,low,wpo,turns.sum(),50.*area[valid].min(),cosine[worst],worst,
               50.*area[turns].max(initial=0.),50.*area[turns].sum())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("root", type=Path)
    cli.add_argument("--dxc", default="dxc")
    baseline = cli.add_mutually_exclusive_group()
    baseline.add_argument("--old", type=Path)
    baseline.add_argument("--unchanged-from", type=Path, help="Require matching vertices for every partial-tear pose")
    args = cli.parse_args()
    src = args.old or Path("Content/Python/make_materials.py")
    rows = load(args.root/"poses.csv")
    out = csv.writer(sys.stdout,lineterminator="\n")
    out.writerow((*KEY,"low_mm","max_wpo_mm","turns","min_area_mm2","min_cos","face",
                  "largest_turn_mm2","total_turn_mm2"))
    results = []
    with ExitStack() as stack:
        shader = dispatch(stack, compile_contact(args.dxc, src), 65536)
        reference = None
        if args.unchanged_from:
            reference = dispatch(stack, compile_contact(args.dxc, args.unchanged_from), 65536)
        for model in (3,17):
            for side in (-1,1):
                for row in scan(args.root,shader,rows,model,side,reference):
                    out.writerow(row)
                    results.append(row)
                sys.stdout.flush()
    if len(results)!=6336 or not np.isfinite(results).all():
        raise ValueError("incomplete trace")
    for model in (3,17):
        a = np.array([r for r in results if r[0]==model])
        print(model,"depth mm", -a[:,5].min(),"turns",a[:,7].sum(),"poses",np.count_nonzero(a[:,7]),
              "largest mm²",a[:,11].max(), file=sys.stderr)
        if not args.old and (a[:,5].min() < -4.77 or a[:,6].max()>120.):
            raise ValueError("contact out of bounds")
        if not args.old and a[:,11].max()>.002:
            raise ValueError("turned face exceeds 0.002 mm²")


if __name__=="__main__":
    main()
