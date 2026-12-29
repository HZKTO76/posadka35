"""Fixed portrait and inspection lenses for the outdoor haircut, in Blender."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperPortraitPreview import preview, base, aligned, profile, window, day, night, workshop, low
from KasperContoursPreview import crown

fringe = ((.527, -.112, 1.815), (.104, -.003, 1.721), 70, 920, 650)
side = ((.344, .421, 1.747), (.083, .049, 1.708), 73, 878, 636)
rear = ((-.597, -.312, 1.826), (.018, -.014, 1.689), 82, 784, 676)


def render(args):
    preview.VIEWS = dict(aligned=aligned, fringe=fringe, crown=crown, side=side,
                         angle=base['angle'], profile=profile, rear=rear, low=low,
                         front=base['front'], full=base['full'], night=aligned, bay=aligned)
    args.views = args.views or list(preview.VIEWS)
    lamps = dict.fromkeys(args.views, window)
    lamps.update(aligned=day, night=night, bay=workshop, low=day)
    args.glasses_views = set()
    args.tear_film = True
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=24)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
