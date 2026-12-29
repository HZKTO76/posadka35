"""Local quantization sensitivity after the three station passes.
python3 -B Tests/StationPrecision.py --joint Saved/Platform/Line/Joint --out Saved/RailSection
Geography © OpenStreetMap contributors, ODbL 1.0. No UE or Nanite clusters are simulated.
"""
import argparse
import json
from pathlib import Path

import numpy as np
from scipy.spatial import cKDTree

from CityPrecision import audit, quantize, sections
from NorthPlants import DATA, check, write


def boundary(parts,world):
    centers={t['mesh']:np.array(t['center']) for t in world['tiles'] if t['mesh']}
    # Preserve both the old and the appended MI70 instead of indexing twice by material.
    bank={}
    for mi,v,f in parts:
        bank.setdefault(mi,[]).append(v)
    vertices={mi:np.unique(np.concatenate(chunks),axis=0) for mi,chunks in bank.items()}
    trees={mi:cKDTree(v) for mi,v in vertices.items()}
    total=0
    for name,center in sorted(centers.items()):
        delta=center-centers['city_39']
        if not delta.any() or abs(delta).max()>26000:continue
        other=list(sections(DATA/'meshes'/(name+'.p35')))
        check(sum(len(f) for _,_,f in other)<50000,'review neighbour '+name)
        total+=1
        for mi,v,f in other:
            if mi not in trees:continue
            target=np.unique(v,axis=0)+delta
            d,idx=trees[mi].query(target,distance_upper_bound=.002)
            ok=np.isfinite(d)
            if not ok.any():continue
            pts=vertices[mi][idx[ok]]
            for p in (3,4,5,6):
                for rule in ('even','up'):
                    after=np.ldexp(quantize(pts,p,rule),-p)
                    gap=10*np.linalg.norm(after-target[ok],axis=1)
                    if p==5:check(gap.max()<.30,'boundary '+name)
                    yield [name,mi,p,rule,len(pts),round(float(d[ok].max())*10,6),
                           round(float(gap.max()),6),int((gap>.30).sum())]
    check(total==8,'neighbour count')


def main(opt):
    root=opt.joint/'city_39.p35'
    src=list(sections(root))
    check(len(src)==19 and src[5][0]==src[18][0]==70 and len(src[11][2])==30808,'integrated station')
    opt.out.mkdir(exist_ok=True,parents=True)
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    materials=json.loads((DATA/'materials.json').read_bytes())
    expected=58269 if opt.awning else 56293 if opt.door else 53397 if opt.forecourt else 53061
    report=list(audit(root,expected,0,materials))
    write(opt.out/'StationPrecision.csv','mesh stage nanite_eligible region faces precision step_mm rule '
          'zero_area reversed max_drift_mm bits_x bits_y bits_z largest_x largest_y largest_z',report)
    for row in report:
        if row[7]=='even' and row[5]>=3:print(*row)
    borders=list(boundary(src,world))
    write(opt.out/'StationBorders.csv','neighbour MI precision rule pairs initial_mm max_gap_mm over_030_mm',borders)
    for rule in ('even','up'):
        subset=[r for r in borders if r[2]==5 and r[3]==rule]
        print('Adjacent raw P35M, exponent 5',rule,'matched',sum(r[4] for r in subset),'worst mm',
              max(r[6] for r in subset))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--joint',type=Path,default=Path('Saved/Platform/Line/Joint'))
    cli.add_argument('--out',type=Path,default=Path('Saved/RailSection'))
    stage=cli.add_mutually_exclusive_group()
    stage.add_argument("--awning",action="store_true",help="after the sloped roof and supports")
    stage.add_argument("--door",action="store_true",help="after the town entrance door")
    stage.add_argument("--forecourt",action="store_true",help="include the 336 additional city stair faces")
    main(cli.parse_args())
