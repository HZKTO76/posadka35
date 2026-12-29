"""Matched views of the stitched P35H head. Blender CLI from unreal/."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview

# A fixed camera across the blink. The ear cameras share lens and elevation.
eyelids = ((.413, -.011, 1.655), (.145, 0., 1.659), 81, 898, 426)
preview.VIEWS = {
    'front': preview.VIEWS['front'],
    'angle': preview.VIEWS['angle'],
    'open': eyelids,
    'closed': eyelids,
    'mouth': ((.389, -.066, 1.587), (.157, .001, 1.601), 96, 796, 480),
    'earA': ((.109, -.277, 1.625), (.057, -.079, 1.649), 91, 672, 684),
    'earB': ((.109, .277, 1.625), (.057, .079, 1.649), 91, 672, 684),
}

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    cli.add_argument('--samples', type=int, default=48)
    preview.run(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
