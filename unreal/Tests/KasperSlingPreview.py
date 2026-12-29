"""Matched cameras for Kasper’s shoulder strap and red shirt. Blender CLI from unreal/."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview

preview.VIEWS = {
    'portrait': ((1.043, .0, 1.596), (.123, .017, 1.565), 56, 830, 780),
    'wear': preview.VIEWS['wear'],
    'full': preview.VIEWS['full'],
    'turn': ((1.35, 1.09, 1.482), (.086, 0, 1.263), 54, 736, 806),
    'binding': ((.577, .335, 1.563), (.167, .105, 1.405), 81, 824, 614),
    'pouch': ((-.976, -.265, 1.283), (-.172, -.053, 1.204), 72, 768, 676),
    'neck': ((.516, .341, 1.609), (.095, .093, 1.508), 76, 800, 612),
    'back': ((-1.53, -.54, 1.435), (.036, 0, 1.235), 55, 712, 798),
}

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    cli.add_argument('--samples', type=int, default=48)
    cli.add_argument('--lighting', action='store_true', help='Compare three synthetic light setups')
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:])
    lights = None
    if args.lighting:
        import KasperFacePreview
        # Offset the subject as in the outdoor red shirt image. The camera
        # distance and focal length are estimates, not EXIF measurements.
        frame = ((.82, .051, 1.70), (.107, .051, 1.642), 45, 786, 786)
        args.views = ['day', 'night', 'bay']
        preview.VIEWS = dict.fromkeys(args.views, frame)
        lights = KasperFacePreview.lighting
    preview.run(args, lights)
