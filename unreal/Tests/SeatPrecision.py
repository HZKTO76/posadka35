"""Post-rounding contact if only city_39 uses position precision 5. Diagnostic, outside UE.
python3 -B Tests/SeatPrecision.py Saved/Platform/Line/Joint Saved/Platform/Line/SeatPrecision.csv
© OpenStreetMap contributors, ODbL 1.0.
"""
from pathlib import Path
import sys

import numpy as np

from CityPrecision import quantize
from NorthPlants import check,write
from SleeperEnds import section


def main(base,out):
    v,_,_,f=section(base/'city_39.p35',71)
    b,_,_,i=section(base/'detail_39.p35',1)
    plates=b[i[698:41354]].reshape(2,154,2,66,3,3)
    rows=[]
    for rule in ('even','up'):
        snapped=np.ldexp(quantize(v*100.,5,rule),-5)*.01
        rails=snapped[f[2736:]].reshape(2,2,7018,3,3)
        pads=[]
        toes=[]
        for track in range(2):
            for rail in range(2):
                anchor=plates[track,:,1-rail]
                for side in range(2):
                    start=3349*side+120
                    spans=rails[track,rail,start:start+2568].reshape(321,8,3,3)
                    edge=spans[2*(track+1+np.arange(154)),6:8]
                    points=edge.reshape(len(anchor),6,3)
                    low=points[:,:,2].min(1)
                    high=points[:,:,2].max(1)
                    pads.extend(1000*(low-anchor[:,0,2,2]))
                    toes.extend(1000*(anchor[:,44 if side==0 else 14,0,2]-high))
        check(len(pads)==len(toes)==1232 and np.max(np.abs(pads+toes))<.157,'review vertical clearance')
        rows.append([rule,len(pads),*np.round([min(pads),max(pads),min(toes),max(toes)],6)])
    print(rows)
    write(out,'rule samples plate_min_mm plate_max_mm toe_min_mm toe_max_mm',rows)


if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]))
