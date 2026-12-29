"""Matched standing and seated P35H views from the actual C++ pose stream."""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperMelangePreview import preview, lights, window

# Head-aligned, as in the UE portrait actor. No studio furniture is added.
prior = preview.VIEWS
preview.VIEWS = {key: prior[key] for key in ('room', 'full', 'chest', 'seam', 'day', 'night', 'bay')}
preview.VIEWS.update({
    'front': ((2.626, .0, 1.152), (.135, 0, .918), 47, 710, 880),
    'angle': ((2.302, 1.89, 1.402), (.21, .0, .935), 53, 780, 918),
    'profile': ((.281, -2.73, 1.015), (.265, 0., .928), 50, 748, 888),
    'lap': ((1.637, .399, 1.336), (.253, 0., .876), 46, 860, 660),
    'hands': ((1.273, .932, 1.037), (.294, .264, .92), 64, 808, 670),
})
for key in preview.VIEWS:
    lights.setdefault(key, window)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    parser.add_argument('--samples', type=int, default=36)
    parser.add_argument('--tear-film', action='store_true', help='Use the current Kasper M_Eye finish')
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    args.glasses_views = set(args.views)
    preview.run(args, lights)
