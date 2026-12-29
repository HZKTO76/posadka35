"""Kasper in glasses, including a low camera based on photograph three."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview
base = preview.VIEWS.copy()
from KasperFacePreview import day, night, workshop

# Standing portrait. The phone position, lens and indirect lighting are
# estimates. The reference picture itself is not loaded or redistributed.
window = ((.19, .184, .178), [
    ((.73, 1.12, .46), 44., (1., .921, .84), 1.32),
    ((1.21, -.89, .31), 9., (.83, .89, 1.), 1.16),
    ((-.59, .23, 1.01), 16., (1., .94, .83), 1.12)])
hero = ((.966, .365, 1.442), (.11, .034, 1.45), 40, 702, 936)
preview.VIEWS = {
    'room': hero,
    'front': base['front'], 'angle': base['angle'], 'side': base['side'],
    'close': ((.628, .136, 1.589), (.136, .0, 1.614), 69, 806, 764),
    'chest': ((1.083, .109, 1.30), (.164, 0., 1.285), 51, 816, 680),
    'seam': ((.517, -.695, 1.395), (.116, -.234, 1.366), 64, 786, 620),
    'full': base['full'], 'day': hero, 'night': hero, 'bay': hero,
}
lights = dict.fromkeys(preview.VIEWS, window)
lights.update(day=day, night=night, bay=workshop)

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        parser.add_argument(key, type=Path)
    parser.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    parser.add_argument('--samples', type=int, default=36)
    args = parser.parse_args(sys.argv[sys.argv.index('--')+1:])
    args.glasses_views = set(args.views)
    preview.run(args, lights)
