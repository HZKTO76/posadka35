"""Check every R13 landing pose on both sides, with full opening at 0 radians.
From unreal/: python3 -B Tests/R13Relief.py OLD_CUTS NEW_CUTS GUARD.csv OUTPUT
See Docs/Handoff/R13Relief.md. Old and new cuts use the same live HLSL.
"""
import argparse
from contextlib import ExitStack
import csv
import ctypes
import os
from pathlib import Path
import tempfile

import numpy as np

from LandingTrace import KEY, SOURCE, dims, load, read, shape
from SidewallCross import build
from StampCross import Tyre
from TrailDepth import events
from TrailMarks import crossings
from TyreDispatch import compile_contact, dispatch
from TyreFootprint import normals


def edges(v, faces, mask):
    # Two sectors on either side of the cut. Match the two bevels by XYZ
    # only for counting. Send the original render indices to the shader.
    f = faces[mask]
    e = f[:, [[0,1],[1,2],[2,0]]].reshape(-1,2)
    sector = (np.abs(np.degrees(np.arctan2(v[:,2],v[:,0])))<=15.001)
    sector &= np.hypot(v[:,0],v[:,2])>22.5
    e = e[sector[e].all(1)]
    groups = []
    for keep in (v[e,6] < -12.78999, v[e,6] > -12.60001):
        group = e[keep.all(1)]
        _,ids = np.unique(v[group,:3].reshape(-1,3),axis=0,return_inverse=True)
        _,first,count = np.unique(np.sort(ids.reshape(-1,2),axis=1),axis=0,
                                  return_index=True,return_counts=True)
        if not np.all(count==len(groups)+1):
            raise ValueError('unexpected open ridge or duplicate foot')
        groups.append(group[first])
    feet,ridges = groups
    if len(feet)<650 or len(ridges)<320:
        raise ValueError('missing mould marks')
    return np.vstack(groups),len(feet)


def boundaries(native, points, e, split, shell, rest=False):
    sections = np.ascontiguousarray(points[e],dtype=np.float64)
    surface = np.ascontiguousarray(points[shell],dtype=np.float64)
    hits = np.zeros(len(e),np.uint32)
    native(surface.ctypes.data,len(surface),sections.ctypes.data,len(e),hits.ctypes.data)
    if rest and not np.array_equal(hits,crossings(points,e,shell)):
        raise ValueError('edge test disagrees with independent plane intersections')
    return int(hits[:split].sum()),int(hits[split:].sum())


def clearance(scan,p,e,split,shell,side):
    # The wheel is not folded by WPO yet. Range on a degenerate triangle
    # clips the complete line segment to each finite support triangle in XZ.
    base = np.ascontiguousarray(p[shell],dtype=np.float64)
    lines = np.ascontiguousarray(p[e[:,[0,1,1]]],dtype=np.float64)
    dummy = np.empty(len(e),np.uint32)
    spans = np.empty((len(e),2),np.float64)
    scan(base.ctypes.data,len(base),lines.ctypes.data,len(e),side,dummy.ctypes.data,spans.ctypes.data)
    return spans[:split,1].max(),spans[split:,0].min()


def unchanged(before,after):
    # The shoulder shares U with the foot. Check all ordered triangle
    # positions, including tread, slit walls, cords and the opposite side.
    for side in (-1,1):
        def unmarked(folder):
            v,f = load(folder,3,side)
            return v[f[~Tyre(folder,3,side).prints],:3]
        if not np.array_equal(unmarked(before),unmarked(after)):
            raise ValueError(('geometry outside the relief changed',side))


def replay(folder,side,frames,shader,scan,measure,native,version):
    v,f = load(folder,3,side)
    tyre = Tyre(folder,3,side)
    if not np.array_equal(tyre.points[tyre.faces],v[f,:3]):
        raise ValueError('unexpected P35M indexing')
    tyre.faces = f
    e,split = edges(v,f,tyre.prints)
    shell = f[tyre.base]
    depth = np.empty((tyre.prints.sum(),2,4),np.float64)

    def capture(*args):
        measure(*args,depth.ctypes.data)

    rest = None
    for key,r in frames.items():
        if key[:2]!=(3,side):
            continue
        if rest is None:
            scale = dims(r)
            p = v[:,:3]*scale
            ref = normals(p,f)
            rest,initial = tyre.contact(scan,p)
            a,b = boundaries(native,p,e,split,shell,True)
            top,low = clearance(scan,p,e,split,shell,side)
            print(version,side,len(v),len(f),'edges',split,len(e)-split,'rest hits',a,b,
                  'foot max / crest min mm',top,low,flush=True)
            if not np.isfinite([top,low]).all() or (version=='after' and (a or b or top>=0 or low<=0)):
                raise ValueError('lost reference seat')
        if not np.array_equal(scale,dims(r)):
            raise ValueError('wheel size changed')
        q = shape(v,r,shader)*scale
        n = normals(q,f)
        status,spans = tyre.contact(capture,q)
        hits = list(events(tyre,v,rest,initial,status,spans,depth))
        feet,ridges = boundaries(native,q,e,split,shell)
        peak = max((event['normal_mm'] for event in hits),default=0.)
        if not np.isfinite(n).all() or np.linalg.norm(n,axis=1).min()<=0.:
            raise ValueError(('invalid normal',key))
        yield dict(version=version,**dict(zip(KEY,key)),facets=len(hits),
                   depth_mm=peak,feet=feet,ridges=ridges,turns=int(((n*ref).sum(1)<0.).sum()))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for k in ('before','after','guard','out'):
        cli.add_argument(k,type=Path)
    args = cli.parse_args()
    frames = read(args.guard)
    unchanged(args.before,args.after)
    args.out.mkdir(parents=True,exist_ok=True)
    with ExitStack() as stack, (args.out/'Poses.csv').open('w',newline='') as file:
        d = Path(stack.enter_context(tempfile.TemporaryDirectory()))
        scan = build(d)
        lib = ctypes.CDLL(str(d/'StampCross.so'))
        depth,segments = lib.StampDepth,lib.StampEdges
        depth.argtypes = [*scan.argtypes,ctypes.c_void_p]
        segments.argtypes = [*scan.argtypes[:4],ctypes.c_void_p]
        depth.restype = segments.restype = None
        shader = dispatch(stack,compile_contact(os.getenv('DXC','dxc'),SOURCE),65536)
        writer = None
        for version,folder in [('before',args.before),('after',args.after)]:
            rows = []
            for side in (-1,1):
                for row in replay(folder,side,frames,shader,scan,depth,segments,version):
                    if writer is None:
                        writer = csv.DictWriter(file,list(row),lineterminator='\n')
                        writer.writeheader()
                    rows.append(row)
                    writer.writerow(row)
                file.flush()
            totals = [sum(r[k] for r in rows) for k in ('facets','feet','ridges','turns')]
            print(version,len(rows),'facets, feet, ridges, turns',totals,
                  'max depth mm',max(r['depth_mm'] for r in rows),flush=True)
            if len(rows)!=672 or (version=='before' and not totals[0]) or (version=='after' and any(totals)):
                raise ValueError(('R13 relief regression',version,totals))


if __name__=='__main__':
    main()
