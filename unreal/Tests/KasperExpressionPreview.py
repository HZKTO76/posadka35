"""Portrait comparisons using only exported P35H poses. Run in Blender from unreal/."""
from pathlib import Path
import argparse
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
import KasperPreview as preview

eyes = ((.413, -.011, 1.655), (.145, 0., 1.659), 81, 898, 426)
preview.VIEWS = {
    **{name: preview.VIEWS[name] for name in ('front', 'angle', 'side', 'glasses', 'full')},
    'open': eyes,
    'closed': eyes,
    'goatee': ((.593, .137, 1.553), (.141, .0, 1.574), 83, 792, 578),
    'part': ((.415, -.189, 1.925), (.048, .0, 1.736), 64, 804, 585),
}

if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'poses', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=preview.VIEWS, nargs='+', default=list(preview.VIEWS))
    cli.add_argument('--samples', type=int, default=48)
    preview.run(cli.parse_args(sys.argv[sys.argv.index('--')+1:]))
