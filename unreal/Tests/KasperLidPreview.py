"""Detail cameras on actual C++ eyelid captures, for Blender 4.3."""
import argparse
from pathlib import Path
import sys

sys.path.insert(0, str(Path('Tests').resolve()))
from KasperEyePreview import preview, eyes, window, night, workshop, aligned, day, oblique

# Blender X corresponds to P35H Z. Look at the left edge of the fold
# near Face[6101] and the tear duct of the opposite eye.
outer = ((.328, .1084, 1.6668), (.142, .0396, 1.6592), 276, 874, 508)
inner = ((.331, .010, 1.6676), (.143, -.014, 1.6584), 256, 874, 508)
preview.VIEWS = dict(rest=eyes, tear=inner, sweep=outer, seal=eyes, bay=outer, night=outer,
                     grey=inner, shades=eyes, aligned=aligned, oblique=oblique,
                     iris=((.347, -.114, 1.670), (.145, -.0265, 1.660), 234, 976, 556))
lamps = dict.fromkeys(preview.VIEWS, window)
lamps.update(bay=workshop, night=night, aligned=day)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for key in ('data', 'out'):
        cli.add_argument(key, type=Path)
    cli.add_argument('--views', choices=preview.VIEWS, nargs='+', required=True)
    cli.add_argument('--samples', type=int, default=32)
    cli.add_argument('--tear-film', action='store_true')
    args = cli.parse_args(sys.argv[sys.argv.index('--')+1:])
    args.glasses_views = {'shades'}
    args.poses = args.data
    # KasperPreview creates a default Blender camera (near plane at 10 cm).
    # Reject a macro shot that starts inside the skin before tracing any rays.
    from mathutils import Vector
    import numpy as np
    import struct
    with (args.data/'runtime/kasper.rig').open('rb') as stream:
        stream.seek(36)
        body, indices, keys = struct.unpack('<III', stream.read(12))
        stream.seek(60*body+4*indices+28*keys, 1)
        count = struct.unpack('<I', stream.read(4))[0]
    face = np.fromfile(args.data/'neutral.bin', '<f4', count=count*6, offset=4+24*body)
    xyz = face.reshape(count, 6)[:, :3].astype(float)*[.01, -.01, .01]
    for key in args.views:
        eye, target, lens, width, height = preview.VIEWS[key]
        axis = (Vector(target)-Vector(eye)).normalized()
        delta = xyz-eye
        depth = delta@np.array(axis)
        radial = np.linalg.norm(delta-depth[:, None]*np.array(axis), axis=1)
        near = radial < .004+depth*(18./lens)*(1.+(height/width)**2)**.5
        if not near.any() or depth[near].min() <= .105:
            raise ValueError('Face outside safe camera range: '+key)
    preview.run(args, lamps)
