"""№60. Проверочный маршрут с финала №59 к «Северу» через Советскую.
Используем габариты ВАЗ-2114 и дорожную сеть игры. Дороги © участники OpenStreetMap, ODbL 1.0.
"""
import argparse
import json
import os
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

import numpy as np
from BankYardRoad import guide, path, playback, segments
from DawnRoad import HEADER, checks
from DitchRoute import lanes
from GateRoute import table
from StationRoad import project


def direction(poses, line):
    src = r"""
#include "PosadkaSuiteRun.h"
#include "PosadkaFundRun.h"
#include <cstdio>
int main()
{
    namespace R=PosadkaBankYard::Road;
    namespace X=PosadkaSuite;
    static_assert(R::Start.X==PosadkaFund::Venue.X && R::Start.Y==PosadkaFund::Venue.Y);
    double x,y;
    for (auto p:R::Approach) std::printf("%.8f %.8f\n",p.X,p.Y);
    while (std::scanf("%lf %lf",&x,&y)==2)
    {
        auto h=X::Guide(x,y);
        std::printf("%.9f %.9f %.9f %d\n",h.Ahead.X,h.Ahead.Y,h.Metres,X::Distance(x,y)<=X::Radius);
    }
}
"""
    with TemporaryDirectory() as d:
        cmd = Path(d)/"SuiteGuide"
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++20", "-O1", "-pipe", "-I", HEADER.parent,
                        "-x", "c++", "-", "-o", cmd], input=src, text=True, check=True)
        feed = "".join(f"{x:.9f} {y:.9f}\n" for x,y in poses[:,:2])
        found = np.fromstring(subprocess.check_output([cmd], input=feed, text=True), sep=" ")
    assert np.allclose(line, found[:line.size].reshape(line.shape), atol=1.e-7, rtol=0.)
    out = found[line.size:].reshape(len(poses),4)
    at = out[:,3].astype(bool)
    assert np.count_nonzero(np.diff(at))==1 and at[-1] and not at[0]
    assert np.isfinite(out).all() and (out[~at,2]>0.).all()
    dx, dy = (out[:,:2]-poses[:,:2]).T
    fx, fy = poses[:,2:].T
    angle = np.abs(np.degrees(np.arctan2(fx*dy-fy*dx, fx*dx+fy*dy)))
    assert angle[~at].max()<90.
    return angle, at


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("data", type=Path)
    parser.add_argument("out", type=Path)
    parser.add_argument("--ground", type=Path)
    a=parser.parse_args()
    a.out.mkdir(exist_ok=True,parents=True)
    world=json.loads((a.data/"runtime/world.json").read_bytes())
    assert world["vehicles"][3]["body"]=="torp"
    name, nodes=next(segments([np.array(r)*.01 for r in world["roads"]]))
    assert name=="Approach"
    track=path(nodes)
    xy, fw, s=track[:3]
    times, speed, yaw, poses=playback(name,*track)
    angle, at=direction(poses,guide(xy,poses))
    _, gap, wheels=checks(a.data,world,a.ground,np.vstack([np.c_[xy,fw],poses]))
    lane=min(project(line,xy[-1])[0] for line in lanes(a.data/"runtime/traffic.bin"))
    assert lane>1.9 and np.abs(np.diff(wheels[:len(xy)],axis=0)).max()<.05
    rows=[]
    for hz in (30,60,120):
        k=np.r_[np.arange(0,len(times)-1,120//hz),len(times)-1]
        assert np.diff(times[k]).max()<=1./hz+1.e-7
        assert np.abs(np.diff(yaw[k])).max()<.73/hz
        assert np.linalg.norm(np.diff(poses[k,:2],axis=0),axis=1).max()<50./3.6/hz+1.e-6
        dh=1000.*np.abs(np.diff(wheels[len(xy)+k],axis=0)).max()
        assert dh<50.
        rows.append([hz,len(k),len(xy),4*(len(k)+len(xy)),*np.round(
            [s[-1],times[-1],speed[k].max()*3.6,dh,gap.min(),lane,angle[k[~at[k]]].max()],6)])
    table(a.out/"suite-road.csv","hz poses nodes contacts metres seconds max_kph wheel_mm gap_m lane_m arrow_deg",rows)


if __name__=="__main__":
    main()
