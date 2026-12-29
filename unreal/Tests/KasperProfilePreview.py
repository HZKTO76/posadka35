"""Unchanged, matched portrait lenses for the two fitted Kasper outfits."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperPortraitPreview import preview, base, aligned, profile, window, hero, day, night, workshop, low
from KasperNeckPreview import binding
from KasperContoursPreview import cheek


def render(args):
    grey = args.look == 'grey'
    if grey:
        preview.VIEWS = dict(portrait=hero, cheek=cheek, angle=base['angle'], profile=profile,
                             front=base['front'], night=hero, bay=hero)
    else:
        preview.VIEWS = dict(aligned=aligned, binding=binding, angle=base['angle'],
                             profile=profile, low=low, front=base['front'], full=base['full'],
                             night=aligned, bay=aligned)
    args.views = list(preview.VIEWS)
    lamps = dict.fromkeys(args.views, window)
    lamps.update(aligned=day, night=night, bay=workshop, low=day)
    args.glasses_views = set(args.views) if grey else set()
    args.tear_film = True
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--look', choices=['red', 'grey'], required=True)
    cli.add_argument('--samples', type=int, default=24)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
