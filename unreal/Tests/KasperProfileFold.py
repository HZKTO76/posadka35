"""Measure the red tee submental fold on two exported P35H meshes.

From unreal/ run python3 Tests/KasperProfileFold.py Saved/KasperProfile.
Coordinates are in bind millimetres, with Y up and Z towards the viewer.
Projections use the aligned 920 px camera. No user images are read here.
"""
import argparse
import json
from pathlib import Path

import numpy as np

from KasperContoursScan import _cut, _front, _turn
from KasperFaceMetrics import packed
from KasperPortraitScan import ALIGNED, _column
from KasperSeatProjection import project


X = (-25, 0, 25)
Y = np.arange(1460., 1550.5, .5)


def _collar(meshes, column):
    """Use the visible skin-to-cloth boundary rather than the far shirt rim."""
    rows = np.arange(680., 790., .25)
    face, shirt = (_column(*meshes[key], column, rows) for key in ('Face', 'Body'))
    skin = face >= shirt
    edges = np.flatnonzero(skin[:-1] & ~skin[1:])
    if len(edges) != 1 or not np.isfinite(np.maximum(face, shirt)).all():
        raise ValueError(f'Ambiguous Kasper collar at column {column}')
    return float(rows[edges[0]])


def _section(meshes, x, z):
    # The neck retreats under the tee. Find a local valley between the
    # throat and chin, excluding the much deeper cut through the garment.
    troughs = np.flatnonzero((z[1:-1] < z[:-2]) & (z[1:-1] <= z[2:]))+1
    troughs = troughs[(Y[troughs] >= 1488.) & (Y[troughs] <= 1508.)]
    if not len(troughs):
        raise ValueError(f'No submental fold at X={x}')
    low = troughs[z[troughs].argmin()]
    high = np.argmax(np.where((Y > Y[low]) & (Y <= 1540.), z, -np.inf))
    # Width along Y at half the depth of the shallower lip. Interpolate
    # the nearest crossing on each side to avoid quantising a narrow fold.
    depth = min(z[:low].max(), z[high])-z[low]
    half = z[low]+depth*.5
    if depth <= 0.:
        raise ValueError(f'Unbounded submental fold at X={x}')
    i = np.flatnonzero(z[:low] > half)[-1]
    j = low+np.flatnonzero(z[low:] > half)[0]
    start = np.interp(half, z[[i+1, i]], Y[[i+1, i]])
    end = np.interp(half, z[[j-1, j]], Y[[j-1, j]])
    xyz = np.array([[x, Y[i], z[i]] for i in (low, high)])
    fold, peak = project(xyz, ALIGNED)
    collar = _collar(meshes, fold[0])
    turn = _turn(Y, z, 12)  # adjacent secants of 6 mm each
    dy, dz = xyz[1, 1:]-xyz[0, 1:]
    if not (15. < dy < 42. and 10. < dz < 24. and turn['degrees'] < 76.
            and peak[1] < fold[1] < collar):
        raise ValueError(f'Unexpected chin section at X={x}: {xyz}, {turn}, collar={collar}')
    return dict(fold_mm=xyz[0].round(4).tolist(), peak_mm=xyz[1].round(4).tolist(),
                fold_depth_mm=round(float(depth), 4), width_at_half_depth_mm=round(float(end-start), 4),
                pad_height_mm=float(dy), pad_depth_mm=round(float(dz), 4), peak_turn=turn,
                fold_px=fold.round(4).tolist(), peak_px=peak.round(4).tolist(),
                fold_height_pct=round(float(100.*fold[1]/ALIGNED[-1]), 4),
                fold_to_collar_fraction=round(float((collar-fold[1])/(collar-peak[1])), 5),
                collar_y_px=collar, skin_below_fold_px=round(float(collar-fold[1]), 4))


def measure(parts):
    meshes = {name: (parts[name][0]['p'].astype(float)*1000., parts[name][1])
              for name in ('Body', 'Face')}
    p, tri = meshes['Face']
    triangles = p[tri]
    lo, hi = triangles[:, :, 1].min(1), triangles[:, :, 1].max(1)
    sections = []
    for level in Y:
        cuts = _cut(triangles[(lo <= level) & (hi > level)], level)
        sections.append([_front(cuts, x) for x in X])
    profiles = {str(x): _section(meshes, x, z) for x, z in zip(X, np.array(sections).T)}
    return dict(sections=profiles)


def compare(root):
    a, b = (measure(packed(root/path)) for path in ('Before', 'After'))
    old, new = (m['sections']['0'] for m in (a, b))
    move = np.subtract(new['fold_mm'], old['fold_mm'])
    shifts = {key: round(s['fold_px'][1]-a['sections'][key]['fold_px'][1], 4)
              for key, s in b['sections'].items()}
    down = shifts['0']
    # Regression bounds for this mesh and camera, not a likeness score.
    if not (-9. < move[1] < -4. and 2. < move[2] < 7. and 9. < down < 18.
            and 720. < new['fold_px'][1] < 734. and 15. < new['skin_below_fold_px'] < 33.
            and 1. < new['pad_height_mm']-old['pad_height_mm'] < 7.
            and abs(new['pad_depth_mm']-old['pad_depth_mm']) < 2.
            and 3. < new['width_at_half_depth_mm'] < old['width_at_half_depth_mm']-1.
            and 1. < new['fold_depth_mm'] < old['fold_depth_mm']-1.
            and new['fold_to_collar_fraction'] < old['fold_to_collar_fraction']
            and 0. < shifts['-25'] < down and 0. < shifts['25'] < down):
        raise ValueError(f'Unexpected fold change: {old} -> {new}, shifts {shifts}')
    report = dict(source='P35H runtime/kasper.rig, neutral Face and Body', camera=ALIGNED,
                  y_step_mm=.5, before=a, after=b, central_shift_mm=move.round(4).tolist(),
                  central_down_px=down, down_px_by_x_mm=shifts)
    out = root/'Report'/'Fold.json'
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2, allow_nan=False)+'\n')
    print(out, 'central shift mm', report['central_shift_mm'], 'down px', report['central_down_px'])
    for x in X:
        print('X mm', x, 'fold px / width, pad height, depth mm / peak turn degrees',
              *[(s['fold_px'], s['width_at_half_depth_mm'], s['pad_height_mm'],
                 s['pad_depth_mm'], s['peak_turn']['degrees'])
                for s in (a['sections'][str(x)], b['sections'][str(x)])])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('root', type=Path)
    compare(parser.parse_args().root)
