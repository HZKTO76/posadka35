"""Matched C++ Kasper portraits. Red holds the fourth reference's gaze target."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperContoursPreview import preview, base, aligned, profile, window, hero, day, night, workshop

fringe = ((.527, -.112, 1.815), (.104, -.003, 1.737), 77, 880, 535)
mouth = ((.452, -.021, 1.594), (.149, 0., 1.598), 83, 880, 565)
chin = ((.482, .192, 1.517), (.144, .001, 1.577), 81, 820, 622)
low = ((.824, -.394, 1.204), (.106, -.01, 1.606), 65, 786, 748)


def render(args):
    grey = args.look == 'grey'
    if grey:
        preview.VIEWS = dict(portrait=hero, front=base['front'], angle=base['angle'], mouth=mouth)
    else:
        preview.VIEWS = dict(aligned=aligned, fringe=fringe, mouth=mouth, chin=chin, low=low,
                             front=base['front'], angle=base['angle'], profile=profile,
                             full=base['full'], night=aligned, bay=aligned)
    if not args.views:
        args.views = list(preview.VIEWS)
    lamps = dict.fromkeys(preview.VIEWS, window)
    lamps.update(aligned=day, night=night, bay=workshop, low=day)
    args.glasses_views = set(args.views) if grey else set()
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--look', choices=['red', 'grey'], required=True)
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=28)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
