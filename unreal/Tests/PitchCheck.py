"""Cross-check UE placement on a five-stop survey after the StadiumPreview exports."""
import argparse
import collections
import csv
import json
from pathlib import Path

import numpy as np
from ForestCells import coordinates
from PitchSurvey import check,excluded,outline,signed


def verify(out):
    _,xy,_=outline()
    check((out/'PosadkaPitch.h').read_bytes()==Path('Source/Posadka35/PosadkaPitch.h').read_bytes(),'stale contour')
    known=Path('Docs/Handoff/Kharovsk/Pitch')
    for table in ['Removed.csv','PitchNodes.csv']:
        check((out/table).read_bytes()==(known/table).read_bytes(),table)
    old=coordinates(out/'Before/Sites.csv')
    now=coordinates(out/'Sites.csv')
    missing={('detail_'+str(j),name,i) for j,name,i in excluded() if 5<=int(name[7:])<=10}
    check(len(missing)==23 and old.keys()-now.keys()==missing,'spurious tree change')
    check(all(old[k]==p for k,p in now.items()),'outside placement')
    def meadow(name):
        return json.loads((out/(name+'.json')).read_bytes())
    a,b=meadow('--before-pitch'),meadow('--json')
    v=np.array(a)[:,:2]
    d=np.concatenate([signed(chunk,xy) for chunk in np.array_split(v,10)])
    check(len(a)==16566 and len(b)==11190 and [x for x,k in zip(a,d) if k>0]==b,'meadow spill')
    print('Filtered meadow by species',collections.Counter(x[-1] for x,k in zip(a,d) if k<=0))
    print('Closest meadow sample to mapped edge in m',min(abs(d)))
    with (known/'Before.csv').open(encoding='utf8') as f:
        contacts=list(csv.DictReader(f))
    with (out/'TreeResidual.csv').open(encoding='utf8') as f:
        remaining=list(csv.DictReader(f))
    check(len(contacts)==57 and len(remaining)==36 and [r for r in contacts if r['mi']!='1']==remaining,
          'unexpected change in tree contacts')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--out',type=Path,default=Path('Saved/Pitch'))
    verify(cli.parse_args().out)
