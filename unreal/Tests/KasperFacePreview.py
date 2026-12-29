"""Additional P35H comparisons in Blender, with synthetic lighting rigs only."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview

# Match camera and framing across three independent lighting checks.
portrait = ((.848, .011, 1.655), (.117, .001, 1.633), 51, 790, 790)
preview.VIEWS = {
    'day': portrait, 'night': portrait, 'bay': portrait,
    'eyes': ((.495, -.033, 1.67), (.138, .001, 1.66), 87, 792, 426),
    'beard': ((.593, .137, 1.553), (.141, .0, 1.574), 83, 792, 578),
}
# Area offsets relative to the head in metres, radiant watts, linear RGB,
# size in metres. These are comparison lights, not measurements in UE.
day = ((.23, .28, .36), [
    ((1.4, -.92, .72), 54., (1., .873, .76), 1.37),
    ((1.27, .98, .33), 10., (.71, .80, 1.), 1.48),
    ((-.54, .90, 1.14), 26., (1., .94, .86), 1.36)])
night = ((.013, .025, .054), [
    ((.52, .97, .86), 12., (1., .55, .26), .51),
    ((.87, -.39, .11), 4., (.41, .65, 1.), .89),
    ((-.61, -.56, .61), 16., (.34, .51, 1.), .46)])
workshop = ((.047, .055, .061), [
    ((.45, .11, 1.18), 23., (.78, .89, 1.), .86),
    ((.97, -.49, -.09), 9., (1., .66, .42), .60),
    ((-.29, .73, .42), 13., (.66, .86, 1.), .52)])
lighting = dict(day=day, night=night, bay=workshop, eyes=day, beard=day)

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    cli.add_argument('--samples', type=int, default=48)
    preview.run(cli.parse_args(sys.argv[sys.argv.index('--')+1:]), lighting)
