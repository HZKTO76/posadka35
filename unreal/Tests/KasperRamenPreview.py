"""Two standing outfits on the same C++ pose and the same lenses, outside UE."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperPortraitPreview import preview, base, day, night, workshop, window

torso = ((1.88, -.031, 1.56), (.112, .0, 1.236), 52, 830, 1010)
turn = ((1.63, -.978, 1.504), (.104, .0, 1.24), 54, 780, 926)
print_view = ((1.305, .027, 1.388), (.22, 0., 1.199), 52, 868, 822)
bracelet = ((.55, -.51, .933), (.085, -.31, .868), 68, 816, 564)
plaid = ((1.024, -.37, .863), (.107, -.073, .70), 62, 854, 618)
cuff = ((.748, .725, 1.373), (.064, .317, 1.28), 69, 826, 590)
back = ((-2.016, -.445, 1.356), (.05, 0., 1.261), 61, 740, 878)


# Additional lenses keep both elbow and fingertips in frame, including
# the newly relaxed fingers that extend below the original chest crop.
forearm = ((1.294, -.721, 1.088), (.045, -.269, .981), 59, 702, 942)
palm = ((.407, -.712, .829), (.119, -.345, .777), 55, 646, 884)
other = ((.676, .704, .897), (.156, .340, .794), 66, 702, 900)
lateral = ((.175, -1.793, 1.172), (.126, -.255, .995), 64, 722, 939)


# Match the raised hem and check the skin-to-waist seam from below.
waist = ((1.225, -.22, 1.08), (.243, 0., 1.041), 48, 980, 620)
under = ((1.12, .482, .518), (.237, 0., .951), 52, 912, 604)
flank = ((.433, -1.544, 1.11), (.118, -.15, 1.035), 58, 816, 842)
crease = ((.876, .133, 1.11), (.347, .0, 1.016), 60, 848, 546)


# Keep the tips inside the frame across the whole pronation of each hand.
right = ((.535, -.346, .762), (.103, -.358, .762), 58, 716, 948)
left = ((.551, .317, .774), (.144, .344, .774), 54, 716, 948)
tips = ((.377, -.458, .533), (.087, -.361, .731), 61, 838, 690)
thumb = ((.436, .204, .625), (.132, .315, .788), 63, 808, 711)


def render(args):
    preview.VIEWS = dict(torso=torso, print=print_view, bracelet=bracelet, plaid=plaid, cuff=cuff,
                         turn=turn, back=back, full=base['full'], night=torso, bay=torso)
    if args.arms:
        preview.VIEWS = dict(forearm=forearm, palm=palm, other=other, lateral=lateral)
    if args.hem:
        preview.VIEWS = dict(waist=waist, under=under, flank=flank, crease=crease)
    if args.hands:
        preview.VIEWS = dict(right=right, left=left, tips=tips, thumb=thumb)
    args.views = args.views or list(preview.VIEWS)
    lamps = dict.fromkeys(args.views, window)
    lamps.update(torso=day, night=night, bay=workshop)
    args.glasses_views = set()
    args.tear_film = True
    preview.run(args, lamps)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    group = cli.add_mutually_exclusive_group()
    group.add_argument('--hands', action='store_true')
    group.add_argument('--hem', action='store_true')
    group.add_argument('--arms', action='store_true')
    cli.add_argument('--views', nargs='+')
    cli.add_argument('--samples', type=int, default=20)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
