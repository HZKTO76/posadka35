"""Compare two DispatchFlat reports for the same partial-tear sequence."""
import csv
import itertools
import math
from pathlib import Path
import sys

KEY = ('id','side','wet','camber','tick')


def load(path):
    with path.open() as src:
        data = [{k:float(v) for k,v in row.items()} for row in csv.DictReader(src)]
    rows = {tuple(row[k] for k in KEY):row for row in data}
    expected = set(itertools.product((3,17),(-1,1),(0,1),(0,10,20),range(1,265)))
    if (rows.keys()!=expected or len(data)!=len(expected) or
            not all(math.isfinite(v) for row in data for v in row.values())):
        raise ValueError(('incomplete or duplicate partial tyre trace',path))
    return rows


def compare(before, after):
    old, new = map(load,(before,after))
    for key,r in new.items():
        if (r['turns'] or r['min_area_mm2'] <= 0. or r['min_cos'] <= 0. or
                r['low_mm'] < old[key]['low_mm']-.001 or r['max_wpo_mm'] > 120.):
            raise ValueError(('partial tear regression',key,r))
    for model in (3,17):
        for camber in (0,10,20):
            keys = [key for key in new if key[0]==model and key[3]==camber]
            yield (model,camber,len(keys),sum(old[k]['turns']>0 for k in keys),
                   sum(int(old[k]['turns']) for k in keys),sum(int(new[k]['turns']) for k in keys),
                   max(old[k]['largest_turn_mm2'] for k in keys),min(new[k]['min_cos'] for k in keys),
                   min(old[k]['low_mm'] for k in keys),min(new[k]['low_mm'] for k in keys),
                   min(new[k]['low_mm']-old[k]['low_mm'] for k in keys))


if __name__=='__main__':
    rows = list(compare(*map(Path,sys.argv[1:])))
    out = csv.writer(sys.stdout,lineterminator='\n')
    out.writerow('id camber poses old_bad_poses old_turns new_turns old_max_mm2 new_min_cos old_low_mm new_low_mm worst_delta_mm'.split())
    out.writerows(rows)
