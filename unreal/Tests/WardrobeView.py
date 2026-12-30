"""Studio comparison after the C++ WALK export. Run from unreal/ using Python
with bpy 4.3 or blender -b --factory-startup -P Tests/WardrobeView.py -- ...

python Tests/WardrobeView.py DATA OUT --utug UTUGDATA --role hero --slot 0
python Tests/WardrobeView.py DATA OUT --utug UTUGDATA --role hero --sheet

Use --role utug for the second lead. Omit --slot to render all four in sequence.
Each finished PNG is retained. --sheet only reads those PNGs and needs ffmpeg
with drawtext and DejaVu Sans, but no Blender installation.
"""
import argparse
from contextlib import contextmanager
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryFile

WIDTH, HEIGHT = 496, 760
ROLES = {
    'hero': (0, 'Царёв', ('Обычный', 'Север', 'Спорт', 'Клетка')),
    'utug': (1, 'Утюг', ('Свадьба', 'Бирюза', 'Бордо', 'Кардиган')),
}


def body_size(stream, offset):
    n, indices, keys = struct.unpack_from('<3I', stream, offset)
    if not 0 < n <= 160000 or not 0 < indices <= 12*n or indices % 3 or keys:
        raise ValueError('Invalid body counts in P35H or P35W')
    return 12 + 60*n + 4*indices


class Costume:
    """Route the shared hero_preview reader to the correct rig and atlases."""
    def __init__(self, args, slot):
        self.role = args.role
        self.slot = slot
        self.data = args.utug if self.role == 'utug' and args.utug else args.data
        self.folder = args.out/self.role/str(slot)
        self.wear = self.folder/'body.wear'

    def __truediv__(self, key):
        if key in ('runtime/hero.rig', 'hero'):
            return self
        if self.slot and key in ('body.png', 'body_n.png'):
            return self.folder/key
        return self.data/self.role/key

    @contextmanager
    def open(self, mode):
        # hero_preview uses numpy.fromfile, which needs a real file descriptor.
        # The Linux job assembles the rig in RAM. Neither source is modified.
        path = self.data/'runtime'/(self.role+'.rig')
        if mode != 'rb':
            raise ValueError('Read-only rig')
        if self.slot == 0:
            with path.open(mode) as rig:
                yield rig
            return
        original = path.read_bytes()
        wear = self.wear.read_bytes()
        if struct.unpack_from('<4sII', original) != (b'P35H', 2, 7):
            raise ValueError(f'Unexpected rig in {path}')
        if struct.unpack_from('<4sIII', wear) != (b'P35W', 1, ROLES[self.role][0], self.slot):
            raise ValueError(f'Costume/actor mismatch in {self.folder}')
        if len(wear) != 16 + body_size(wear, 16):
            raise ValueError(f'Invalid body size in {self.folder}')
        end = 36 + body_size(original, 36)
        with (os.fdopen(os.memfd_create('P35H'), 'w+b') if hasattr(os, 'memfd_create')
              else TemporaryFile('w+b')) as rig:
            rig.write(original[:36])
            rig.write(memoryview(wear)[16:])
            rig.write(memoryview(original)[end:])
            rig.seek(0)
            yield rig


def render(args, slot):
    import bpy
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import CarryView as studio

    source = Costume(args, slot)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.render.resolution_x, scene.render.resolution_y = WIDTH, HEIGHT
    scene.render.resolution_percentage = 100
    scene.render.threads_mode = 'FIXED'
    scene.render.threads = args.threads
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGB'
    scene.cycles.seed = 35
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = not args.no_denoise
    studio.studio()
    # A fixed portrait camera for both players, independent of clothing bounds.
    studio.aim(scene.camera, (3.15, -.79, 1.405), (.018, 0., 1.22))
    scene.camera.data.lens = 94.
    studio.actor(source, source.folder/'pose.bin', args.role)
    scene.render.filepath = str((source.folder/'wardrobe.png').resolve())
    bpy.ops.render.render(write_still=True)


def sheet(args):
    _, name, names = ROLES[args.role]
    margin, gap, top = 24, 12, 80
    width = 2*margin+4*WIDTH+3*gap
    height = top+HEIGHT+72
    command = ['ffmpeg', '-y', '-hide_banner', '-loglevel', 'error']
    layers = [f'color=c=0x101a24:s={width}x{height}:d=1[base]']
    prev = 'base'
    for i in range(4):
        path = args.out/args.role/str(i)/'wardrobe.png'
        with path.open('rb') as f:
            header = f.read(24)
        if header[:8] != b'\x89PNG\r\n\x1a\n' or struct.unpack_from('>II', header, 16) != (WIDTH, HEIGHT):
            raise ValueError(f'Expected a {WIDTH}x{HEIGHT} render in {path}')
        command += ['-i', str(path)]
        x = margin + i*(WIDTH+gap)
        layers.append(f'[{prev}][{i}:v]overlay={x}:{top}:format=rgb:shortest=1[p{i}]')
        prev = 'p'+str(i)
    labels = [(margin, 20, 36, 'white', 'Гардероб   /   '+name),
              ('w-text_w-24', 27, 25, '0xbcd2df', 'Blender Cycles   /   P35H из C++   /   вне UE')]
    for i, title in enumerate(names):
        x = margin + i*(WIDTH+gap) + WIDTH//2
        labels.append((f'{x}-text_w/2', top+HEIGHT+19, 30, '0xe5f7fe', title))
    text = ','.join(f"drawtext=font=DejaVu Sans:fontsize={size}:fontcolor={color}:x={x}:y={y}:text='{s}'"
                    for x,y,size,color,s in labels)
    layers.append(f'[{prev}]'+text)
    target = args.out/(args.role.capitalize()+'.jpg')
    subprocess.run(command+['-filter_complex_threads', '1', '-filter_complex', ';'.join(layers),
                            '-frames:v', '1', '-threads', '1', '-pix_fmt', 'yuvj444p', '-q:v', '2',
                            str(target)], check=True)


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('data', type=Path)
    cli.add_argument('out', type=Path)
    cli.add_argument('--utug', type=Path)
    cli.add_argument('--role', choices=ROLES, required=True)
    mode = cli.add_mutually_exclusive_group()
    mode.add_argument('--slot', type=int, choices=range(4))
    mode.add_argument('--sheet', action='store_true')
    cli.add_argument('--samples', type=int, default=24)
    cli.add_argument('--threads', type=int, default=3)
    cli.add_argument('--no-denoise', action='store_true')
    options = cli.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else None)
    if options.sheet:
        sheet(options)
    else:
        for index in range(4) if options.slot is None else [options.slot]:
            render(options, index)
