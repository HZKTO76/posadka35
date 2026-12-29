"""Red portrait, P35H and fixed C++ gaze. Run in Blender from unreal/."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperContoursPreview import preview, base, aligned, profile, window, day, night, workshop
from KasperPortraitPreview import low

binding = ((.600, -.047, 1.682), (.133, .011, 1.499), 55, 984, 650)
strap = ((.685, .293, 1.658), (.162, .146, 1.434), 66, 910, 690)
cotton = ((.851, -.158, 1.673), (.155, -.047, 1.407), 57, 968, 656)
back = ((-.904, -.581, 1.764), (.002, .000, 1.419), 56, 794, 694)


def render(args):
    preview.VIEWS = dict(aligned=aligned, binding=binding, strap=strap, cotton=cotton, low=low,
                         front=base['front'], angle=base['angle'], profile=profile, back=back,
                         full=base['full'], night=aligned, bay=aligned)
    if not args.views:
        args.views = list(preview.VIEWS)
    lamps = dict.fromkeys(preview.VIEWS, window)
    lamps.update(aligned=day, night=night, bay=workshop, low=day)
    args.glasses_views = set()
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=28)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
