"""Render the C++ neutral stance under the same lights before and after a clothing change."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview

VIEWS = {
    'legs': ((1.55, .29, .625), (.045, 0., .557), 50, 668, 806),
    'belt': ((1.30, -.389, .755), (.064, .008, .872), 59, 744, 504),
    'seat': ((-1.28, .38, .79), (.0, 0., .821), 57, 744, 504),
    'shoes': ((.738, -.491, .226), (.044, .0, .106), 58, 744, 456),
    'heels': ((-.497, .391, .183), (.005, .073, .109), 63, 744, 456),
    'wrist': ((.83, -.445, .921), (.095, -.304, .833), 71, 732, 778),
    'wristR': ((.643, .868, .917), (.113, .314, .833), 63, 732, 778),
    'elbow': ((.372, -1.302, 1.050), (.035, -.315, 1.017), 55, 632, 852),
    'grip': ((.628, -.866, .868), (.081, -.284, .812), 65, 624, 696),
    'chest': ((1.118, .076, 1.696), (.128, .0, 1.537), 46, 790, 772),
    'collar': ((.72, .39, 1.67), (.091, .008, 1.505), 71, 744, 510),
    'cuff': ((.876, -.749, 1.179), (.046, -.32, 1.23), 64, 648, 670),
    'standing': ((3.49, .38, 1.108), (.076, 0., .905), 61, 690, 930),
    'figure': ((2.09, .266, 1.452), (.095, .0, 1.237), 53, 766, 794),
    'turn': ((1.69, -1.081, 1.344), (.095, .0, 1.222), 49, 766, 794),
}

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=VIEWS, nargs='+', default=list(VIEWS))
    cli.add_argument('--samples', type=int, default=36)
    preview.VIEWS = VIEWS
    preview.STUDIO = preview.STUDIO+[
        ((.81, -.65, -1.12), 14., (.96, .87, .76), 1.05),
        ((-.56, .43, -1.05), 13., (.72, .87, 1.), .64)]
    preview.run(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
