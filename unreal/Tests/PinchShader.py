"""Read TYRE_CONTACT back through Vulkan for both Samara R13 or Niva MT tyres.
Pass TyreFlex output and CordCut output (same inputs, angle 0, amount 1, --heel).
Each row compares one arch contact with the same pose and zero CPD 30/31.
depth_mm is the local CPD input. Distances and normals use the installed wheel scale.
"""
import argparse
from contextlib import ExitStack
import csv
from math import cos, pi, sin
from pathlib import Path
import sys

import numpy as np
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import mesh, normals

FLANGE = 19.1
LIMIT = .4*(28.48-FLANGE-.5)


def length(v):
    return np.linalg.norm(v, axis=1)


def scan(shader, path, side, state, drop, sweep, scale, trail):
    vertices, faces = mesh(path)
    points = vertices[:, :3]
    used = np.unique(faces)
    tear = float(state == "cut")
    original = normals(points*scale, faces)
    valid = length(original) > 1.e-6
    # P35M stores OpenCasing lip and cord tags in the last byte of each vertex.
    tags = np.frombuffer(path.read_bytes(),np.uint8,36*len(vertices),offset=24)[35::36]
    if (250 in tags and 251 in tags) != bool(tear):
        raise ValueError(("wrong casing",path))
    # At 152.375° a narrow facet near the right cut straddles the start of the bulge.
    detail = 152.375*pi/180.
    spins = (0., pi/2., detail, pi, 1.5*pi)
    if sweep:
        spins = np.arange(144)*pi/72
        if trail:
            spins = np.append(spins, detail)
    for spin in spins:
        # The stationary body directions rotate by +spin in wheel-local XZ.
        up = np.array([-sin(spin), 0., cos(spin)])
        front = np.array([cos(spin), 0., sin(spin)])
        patch = [*up, 28.08-drop, .975, float(trail), 1., 0.] if tear else [0.]*8
        cpd = [drop, tear, 0., side, FLANGE, 0., 0., .45, *([0.]*12), *patch, 0., 0.]
        base = shader(vertices, cpd+[0., 0.], up)
        n0 = normals(base*scale, faces)
        a0 = length(n0)
        bead = used[length(base[used, ::2]) <= FLANGE+.5]
        pad = used[base[used]@up <= (base[used]@up).min()+.05]
        for region, axis in (("front",front), ("back",-front), ("top",up)):
            for depth in ((LIMIT,) if sweep else (.5*LIMIT, LIMIT)):
                q = shader(vertices, cpd+[depth*axis[0], depth*axis[2]], up)
                delta = (q-base)*scale
                inward = -delta[used]@axis
                if np.max(np.abs(delta[used,0]*axis[2]-delta[used,2]*axis[0])) > .0001:
                    raise ValueError(("transverse slip",state,side,spin,region,depth))
                lateral = delta[used,1]*np.sign(base[used,1])
                n = normals(q*scale, faces)
                areas = length(n)
                cosine = (n*n0).sum(1)/np.maximum(1.e-30, areas*a0)
                turned = valid & (cosine < 0.)
                new = valid & ((n*original).sum(1)<0.) & ((n0*original).sum(1)>=0.)
                ratio = areas[valid]/a0[valid]
                yield (state,side,spin,region,10.*depth,10.*inward.max(),10.*inward.min(),
                       10.*lateral.max(),10.*lateral.min(),10.*length(delta[bead]).max(),
                       10.*length(delta[pad]).max(),10.*length((q[used]-points[used])*scale).max(),
                       int(turned.sum()),int(new.sum()),ratio.min(),cosine[valid].min())


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("flex", type=Path)
    cli.add_argument("cut", type=Path)
    cli.add_argument("--dxc", default="dxc")
    cli.add_argument("--niva", action="store_true", help="Test intact and torn Niva MT tyres")
    cli.add_argument("--sweep", action="store_true", help="Full pinch every 2.5 degrees (Samara cut only, Niva also at 152.375 degrees)")
    args = cli.parse_args()
    full, cut = ("full",0.), ("cut",8.63)
    # PosadkaLineup::WheelScale and WheelWidthScale are independent.
    if args.niva:
        model = "niva_trail"
        scale = np.array([34.32/28.08, 1., 34.32/28.08])
        states = (full, cut)
    else:
        model = "samara"
        scale = np.array([1., 16.5/17.85, 1.])
        states = (cut,) if args.sweep else (full, ("flat",28.08*.215), cut)
    out = csv.writer(sys.stdout, lineterminator="\n")
    out.writerow(("state","side","spin","region","depth_mm","max_in_mm","min_in_mm",
                  "max_out_y_mm","min_out_y_mm","bead_mm","pad_mm","max_wpo_mm",
                  "turns","added_vs_rest","min_area_ratio","min_cos"))
    failures = []
    with ExitStack() as stack:
        shader = dispatch(stack,compile_contact(args.dxc,Path("Content/Python/make_materials.py")),65536)
        for side in (-1,1):
            name = f"stock_{model}_tyre_"+("l" if side<0 else "r")+".p35"
            for state,drop in states:
                path = (args.cut if state=="cut" else args.flex)/name
                for row in scan(shader,path,side,state,drop,args.sweep,scale,args.niva):
                    out.writerow(row)
                    depth,hi,lo,ymax,ymin,bead,pad,wpo,turns,added,ratio,cosine = row[4:]
                    depth *= scale[0]
                    if (not np.isfinite(row[4:]).all() or not .90*depth <= hi <= depth+.001
                            or lo<-.001 or not .04*depth < ymax < .12*depth or ymin<-.001
                            or bead>.001 or pad>.001 or wpo>120. or turns or added or ratio<.05 or cosine<.5):
                        failures.append(row)
    if failures:
        raise ValueError(("arch contact",len(failures),"failed, first",failures[0]))


if __name__ == "__main__":
    main()
