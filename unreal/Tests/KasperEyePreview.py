"""Kasper's two P35H exports in controlled Cycles light. Run from unreal/."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperContoursPreview import preview, base, window, hero, day, night, workshop, aligned, profile

eyes = ((.419, -.007, 1.662), (.145, 0., 1.663), 86, 1060, 456)
oblique = ((.401, .228, 1.673), (.146, .02, 1.664), 106, 958, 510)


def render(args):
    grey = args.look == 'grey'
    if grey:
        preview.VIEWS = dict(portrait=hero, glasses=eyes, open=eyes, angle=base['angle'])
    else:
        preview.VIEWS = dict(open=eyes, oblique=oblique, closed=eyes, aligned=aligned,
                             front=base['front'], angle=base['angle'], profile=profile,
                             full=base['full'], day=eyes, night=eyes, bay=eyes)
    if not args.views:
        args.views = list(preview.VIEWS)
    lamps = dict.fromkeys(preview.VIEWS, window)
    lamps.update(day=day, night=night, bay=workshop, aligned=day)
    args.glasses_views = (set(args.views)-{'open'}) if grey else set()
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--look', choices=['red', 'grey'], required=True)
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=32)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
