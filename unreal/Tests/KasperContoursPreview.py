"""Render the two outfits separately, using P35H positions from Kasper.cpp."""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperMelangePreview import preview, base, window, hero, day, night, workshop

# Photo four is slightly above the face. The grey portrait keeps the low
# camera from the previous seated comparison. Distances are Blender metres.
garden = ((.772, .014, 1.731), (.119, .005, 1.586), 51, 860, 860)
# Approximate eye line, midpoint and spacing on the fourth image.
# This is a framing constraint, not a known phone calibration.
aligned = ((1.05, -.0402, 1.708), (.119, .0488, 1.6331), 66.8235, 920, 920)
profile = ((.088, -1.04, 1.602), (.071, 0., 1.618), 92, 778, 812)
cheek = ((.553, .318, 1.573), (.111, .053, 1.602), 81, 824, 690)
crown = ((.522, .222, 1.843), (.084, .010, 1.714), 58, 824, 552)


def render(args):
    grey = args.look == 'grey'
    primary = hero if grey else garden
    preview.VIEWS = dict(portrait=primary, front=base['front'], angle=base['angle'],
                         profile=profile, cheek=cheek, crown=crown, full=base['full'],
                         day=primary, night=primary, bay=primary)
    if not grey:
        preview.VIEWS['aligned'] = aligned
    if not args.views:
        args.views = list(preview.VIEWS)
    lamps = dict.fromkeys(preview.VIEWS, window if grey else day)
    lamps.update(day=day, night=night, bay=workshop, cheek=window, crown=window)
    if not grey:
        lamps['portrait'] = window
    args.glasses_views = set(args.views) if grey else set()
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--look', choices=['red', 'grey'], required=True)
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=36)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
