"""Inspect the actual P35M meshes emitted by PillarMesh at the driver's door.
Report vertex-weighted displacement (+Y points inwards) relative to stock.
These measurements include opening on hinges. They are not chassis-node data.
"""
import argparse
import csv
from pathlib import Path
import sys

import numpy as np

sys.path.insert(0, str(Path('Tests').resolve()))
from FlankView import sections


def measure(args):
    out = csv.writer(sys.stdout)
    out.writerow(['case', 'part', 'height_cm', 'vertices', 'min_mm', 'median_mm', 'max_mm'])
    for key in ('klassik_0', 'klassik_10', 'klassik_12'):
        original = args.split if key == 'klassik_10' else args.stock
        base = list(sections(original/(key+'.p35')))
        medians = {}
        for label in ('high', 'door', 'sill'):
            for version in ('before', 'after'):
                case = label+'_'+version
                shifted = sections(args.impact/case/(key+'.p35'))
                bands = []
                for (m0, a, _, f), (m, b, _, g) in zip(base, shifted, strict=True):
                    if m != m0 or not np.array_equal(f, g) or a.shape != b.shape or not np.isfinite(b).all():
                        raise ValueError(('invalid panel geometry', case, key))
                    local = (a[:, 0] > -60) & (a[:, 0] < -25) & (a[:, 1] < -50)
                    bands.append(np.column_stack((a[local, 2], (b[local, 1]-a[local, 1])*10)))
                samples = np.concatenate(bands)
                for z in (35., 76., 146.625):
                    y = samples[np.abs(samples[:, 0]-z) < 12., 1]
                    median = medians[case, z] = np.median(y)
                    out.writerow([case, key, z, len(y), *(f'{v:.4f}' for v in (y.min(), median, y.max()))])
        if key != 'klassik_0':
            for label, height in (('high', 146.625), ('door', 76.), ('sill', 35.)):
                if medians[label+'_after', height] <= 0.:
                    raise ValueError(('did not move inward', key, label))
            if (medians['high_after', 146.625] <= abs(medians['high_after', 35.]) or
                medians['sill_after', 35.] <= abs(medians['sill_after', 146.625])):
                raise ValueError(('not localised in height', key))


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for field in ('stock', 'split', 'impact'):
        cli.add_argument(field, type=Path)
    measure(cli.parse_args())
