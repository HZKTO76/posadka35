"""Seven world-space C++ captures, all on one fixed Blender 4.3 Cycles camera.
blender -b --python-exit-code 1 -P Tests/CarryWalkView.py -- Data Stills Frames
"""
import argparse
import json
from pathlib import Path
import sys
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import CarryView

# In metres, with Y mirrored once by hero_preview. The wider field includes
# both planted soles from the crouch to the final stop 50 cm downstage.
WALK = ((4.26, -3., 2.23), (.10, .11, .81), 82, 960, 960)


def render(args):
    times = CarryView.digest(args.stills/'times.csv')
    # Reuse the exact P35H reader, materials, lighting and framing checks of
    # the original static pair. Leave CarryView's own comparison lenses alone.
    captures = argparse.Namespace(data=args.data, poses=args.stills, out=args.frames,
                                  states=[f'{i:03d}' for i in range(7)], views=['walk'],
                                  samples=args.samples, scale=args.scale)
    with patch.dict(CarryView.VIEWS, walk=WALK):
        CarryView.render(captures)
    file = args.frames/'cameras.json'
    report = json.loads(file.read_text())
    report['times_csv_sha256'] = times
    file.write_text(json.dumps(report, indent=2)+'\n')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'stills', 'frames'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--samples', type=int, default=18)
    cli.add_argument('--scale', type=int, default=100)
    render(cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else sys.argv[1:]))
