"""Verify both game exports and expose the optional outfit to the P35H test readers."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil


def stage(source, dest):
    # These are read-only inputs to the stand-alone tests. Use a fresh directory
    # so a failed or repeated run can never overwrite a different rig.
    base = json.loads((source/'kasper.json').read_text())
    variant = json.loads((source/'kasper_melange.json').read_text())
    if base['inputs'] != variant['inputs']:
        raise ValueError('Outfits have different sources')
    shared = {'kasper/'+name+'.png' for name in ('face', 'face_n', 'face_r')}
    for record, name in [(base, 'kasper'), (variant, 'kasper_melange')]:
        folder = 'kasper/melange' if record is variant else 'kasper'
        required = shared | {f'runtime/{name}.rig', folder+'/body.png', folder+'/body_n.png'}
        if set(record['outputs']) != required:
            raise ValueError('Unexpected file list for '+name)
        for filename, expected in record['outputs'].items():
            if hashlib.sha256((source/filename).read_bytes()).hexdigest() != expected:
                raise ValueError('Output mismatch for '+filename)
    dest.mkdir(parents=True, exist_ok=False)
    files = {}
    for path, digest in variant['outputs'].items():
        alias = path.replace('kasper_melange', 'kasper').replace('kasper/melange/', 'kasper/')
        (dest/alias).parent.mkdir(exist_ok=True)
        try:
            os.link((source/path).resolve(), dest/alias)
        except OSError:
            shutil.copyfile(source/path, dest/alias)
        files[alias] = digest
    variant['outputs'] = files
    (dest/'kasper.json').write_text(json.dumps(variant, indent=2)+'\n')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('dest', type=Path)
    stage(**vars(parser.parse_args()))
