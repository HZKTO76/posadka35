"""Tender check for the Kch4 wheel contact fixture, dimensions in mm."""
import argparse
import math
from pathlib import Path

import numpy as np
from Kch4Contact import check, near, circle, strip, section, load, select
from KharovskScale import save


def run(folder):
    body,_=load(folder)
    rows=[]
    for label,x in enumerate([3650.,5150.]):
        shaft=select(body,[x-39,-346,311],[x+39,346,389])
        center,r,_=circle(shaft,16)
        near([*center,r],[x,350,38])
        for side in [1.,-1.]:
            g=body*[1,side,1]
            rail=select(g,[-5801,340,-1],[5801,490,121])
            rail=rail[np.ptp(rail[:,:,0],axis=1)>11000.]
            head=section(rail,center[0])
            high=head[:,2].max()
            top=head[head[:,2]>=high-.01,1]
            near([high,top.min(),top.max()],[120,380,450])
            tread,(axis,rad,err)=strip(g,x,350,370,465,231,32)
            flange,(fc,fr,_)=strip(g,x,350,350,360,251,32)
            near([*axis,rad,*fc,fr],[x,350,230,x,350,250])
            low=tread[:,:,2].min()
            contact=tread[tread[:,:,2]<low+.01]
            width=min(top.max(),contact[:,1].max())-max(top.min(),contact[:,1].min())
            near([low-high,width],[0.,70.])
            near(contact[:,0],center[0])
            _,(hub,radius,_)=strip(g,x,350,526,626,73,12)
            near([*hub,radius],[x,350,72])
            center_error=max(math.dist(center,c) for c in (fc,axis,hub))
            check(center_error<.01,'off-centre axle')
            rows.append([label,'A' if side>0 else 'B',*center,2*rad,err,low-high,width,center_error])
    return rows


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('mechanism',type=Path)
    cli.add_argument('out',type=Path)
    args=cli.parse_args()
    data=run(args.mechanism)
    save(args.out,'axle side u axis_z diameter radius_error wheel_gap contact_span center_error',
         [row[:2]+[round(float(x),5) for x in row[2:]] for row in data])
