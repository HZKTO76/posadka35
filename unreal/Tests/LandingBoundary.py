"""Sweep hub distance only, keeping one measured wheel orientation per slope.

From unreal/ with NumPy, python-vulkan, DXC, C++20 and the LandingTrace inputs:
python3 -B Tests/LandingBoundary.py CUT_DIR GUARD_CSV OLD_MATERIAL OUT --dxc PATH

The two small slopes are from Step. For the stress cases rotate gravity by
atan(±0.10) in the wheel's rolling plane. The comparison isolates WPO, not
the change due to rotation between ticks. Lengths are in cm inside this test.
In the CSV, distances are mm and areas are mm². Each of start, axis and
bevel compares two samples 0.002 mm apart. Ramp is the largest WPO step
between 20 successive subintervals of the projected chord. Rotation counts
are totals over all poses, including repeated instances of the same face.
"""
import argparse
from contextlib import ExitStack
import csv
import os
from pathlib import Path
import subprocess
import tempfile

import numpy as np
from LandingTrace import read, load, plane, dims, shape, normals
from TyreDispatch import dispatch, compile_contact

CPP = """
#include "PosadkaTyreSeat.h"
#include <iomanip>
#include <iostream>
int main()
{
    std::cout << std::setprecision(17);
    double w,drop,x,y,z,u,v,h;
    while (std::cin >> w >> drop >> x >> y >> z >> u >> v >> h)
        std::cout << PosadkaTyres::LandingWeight(w,drop,x,y,z,u,v,h) << '\\n';
    return std::cin.eof() ? 0 : 1;
}
"""
EPS = .0001  # bracket each boundary by ±0.001 mm


def build(folder):
    src = Path(folder)/'Weight.cpp'
    exe = src.with_suffix('.exe')
    src.write_text(CPP, encoding='utf-8')
    subprocess.run([os.getenv('CXX','g++'),'-std=c++20','-O2','-Wall','-Wextra','-Werror',
                    '-Wshadow','-pedantic','-ISource/Posadka35',str(src),'-o',str(exe)],check=True)
    return exe


def poses(rows, model, side):
    for slope in (.03, -.027, .10, -.10):
        grade = .03 if slope>0. else -.027
        tick = 36 if grade<0. else 28 if model==3 else 29
        row, = (r.copy() for r in rows.values() if (r['id'],r['side'],r['wet'],r['grade'],r['tick'])
                == (model,side,0,grade,tick))
        if row['support']>=0. or row['shift'] or not (.974 < row['weight'] < .976):
            raise ValueError(('expected unloaded torn tyre',row))
        if abs(slope)>.05:
            n = plane(row)/dims(row)
            up = n+slope*np.array([n[2],0.,-n[0]])
            row.update(zip(('ux','uy','uz'),up/np.linalg.norm(up)))
        yield slope,row


def sweep(exe,row):
    # Independent projection of a circular section clipped by the free
    # casing's horizontal chord. Only the C++ function sets the new weight.
    n = plane(row)
    axis = np.array([row['ux'],row['uz']])
    radial = np.hypot(n[0],n[2])
    cosine = np.clip(axis@n[[0,2]]/(np.linalg.norm(axis)*radial),-1.,1.)
    radius = 28.48
    chord = radius-row['drop']
    floor = chord*radial+10.23*abs(n[1])
    extent = chord*cosine+np.sqrt((radius**2-chord**2)*(1.-cosine**2))
    span = radial*((radius if cosine*radius<=chord else extent)-chord)
    if not .1 < span < 3.:
        raise ValueError(('review transition span',span))
    points = [('start',-span-EPS), ('start',-span+EPS)]
    points += [('ramp',-span*i/20.) for i in range(19,0,-1)]
    points += [('axis',-EPS), ('axis',EPS), ('bevel',.2-EPS), ('bevel',.2+EPS)]
    data = ''.join(' '.join(map(str,[row['weight'],row['drop'],*n,*axis,floor-d]))+'\n'
                   for _,d in points)
    weights = list(map(float,subprocess.check_output([str(exe)],input=data,text=True).splitlines()))
    if (len(weights)!=len(points) or not np.isfinite(weights).all() or weights[0]!=0.
            or weights[1]<=0. or min(np.diff(weights))<0. or weights[-3:]!=[row['weight']]*3):
        raise ValueError(('invalid landing weights',weights))
    return span,[(label,depth,floor-depth,w) for (label,depth),w in zip(points,weights)]


def compare(exe,shaders,model,side,slope,row,vertices,faces,log):
    n,s = plane(row),dims(row)
    valid = np.linalg.norm(normals(vertices[:,:3],faces),axis=1)>1.e-6
    ref = normals(vertices[:,:3]*s,faces)
    ids = np.unique(faces)
    previous = [None,None]
    span,points = sweep(exe,row)
    peaks = {}
    lows = np.full(2,np.inf)
    flips = np.zeros(2,int)
    worst = np.zeros(2)
    for j,(label,d,h,w) in enumerate(points):
        frame = {**row,'c20':n[0],'c21':n[1],'c22':n[2],'c23':h}
        a = row['weight'] if d>0. else 0.
        record = [model,side,slope,row['tick'],label,10.*span,10.*d,a,w]
        for k,(shader,weight) in enumerate(zip(shaders,(a,w))):
            q = shape(vertices,{**frame,'weight':weight},shader)
            normal = normals(q*s,faces)
            turns = valid & ((normal*ref).sum(1)<0.)
            low = 10.*(q[ids]@n+h).min()
            delta = 0. if j==0 else 10.*np.linalg.norm((q[ids]-previous[k])*s,axis=1).max()
            peak = 50.*np.linalg.norm(normal[turns],axis=1).max(initial=0.)
            if j>0 and points[j-1][0]==label:
                peaks[label,k] = max(peaks.get((label,k),0.),delta)
            if j>0 and (label=='ramp' or points[j-1][0]=='ramp'):
                peaks['ramp',k] = max(peaks.get(('ramp',k),0.),delta)
            lows[k] = min(lows[k],low)
            flips[k] += turns.sum()
            worst[k] = max(worst[k],peak)
            previous[k] = q[ids]
            record.extend([low,delta,int(turns.sum()),peak])
        log.writerow(record)
    values = [model,side,slope,int(row['tick']),10.*span,*lows,
              *(peaks[key,k] for key in ('start','ramp','axis','bevel') for k in (0,1)),
              *flips,*worst]
    if (not np.isfinite(values).all() or lows[1]<-2.15 or peaks['axis',0]<3.
            or any(peaks[key,1]>.02 for key in ('start','axis','bevel'))
            or peaks['ramp',1]>.10*peaks['axis',0] or worst[1]>.10
            or (model==17 and flips[1])):
        raise ValueError(('transition regression',values))
    return values


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ('cuts','guard','before','out'):
        cli.add_argument(name,type=Path)
    cli.add_argument('--after',type=Path,default=Path('Content/Python/make_materials.py'))
    cli.add_argument('--dxc',default=os.environ.get('DXC','dxc'))
    args = cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    rows = read(args.guard)
    with ExitStack() as stack:
        exe = build(stack.enter_context(tempfile.TemporaryDirectory()))
        shaders = [dispatch(stack,compile_contact(args.dxc,p),65536) for p in (args.before,args.after)]
        def output(name,header):
            file = stack.enter_context((args.out/name).open('w'))
            writer = csv.writer(file,lineterminator='\n')
            writer.writerow(header.split())
            return writer
        log = output('BoundaryTrace.csv','id side grade tick phase span_mm depth_mm old_w new_w '
                     'old_low old_step old_turns old_area new_low new_step new_turns new_area')
        summary = output('Boundary.csv','id side grade tick span_mm old_low new_low old_start new_start '
                         'old_ramp new_ramp old_zero new_zero old_bevel new_bevel '
                         'old_turns new_turns old_area new_area')
        for model in (3,17):
            for side in (-1,1):
                v,f = load(args.cuts,model,side)
                for slope,r in poses(rows,model,side):
                    summary.writerow(compare(exe,shaders,model,side,slope,r,v,f,log))


if __name__=='__main__':
    main()
