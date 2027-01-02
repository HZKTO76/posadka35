"""Inspect the P35M gangway at a fixed lens. Blender 4.3, outside UE."""
import csv
import math
import subprocess
import sys
import tempfile
from pathlib import Path

import bpy
from mathutils import Matrix

sys.path.insert(0, str(Path(__file__).resolve().parent))
from RiverView import point, render


def main(data, props, trace, out, still=False):
    with trace.open() as source:
        rows = list(csv.DictReader(source))
    assert len(rows) == 229 and float(rows[138]['t_s']) == 2.3
    _, deck = render(data, None, [props/'rail.p35', props/'ramp.p35'],
                     eye=(-304, 375, 202), target=(-96, 0, 73),
                     lens=49., samples=16, threads=4)
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = 480, 328
    scene.cycles.use_denoising = False
    scene.render.use_persistent_data = True
    pivot = Matrix.Translation(point((0., 0., 96.)))
    cache = {}

    def picture(dip):
        if dip not in cache:
            angle = -math.asin(float(dip)/196.)
            deck.matrix_world = pivot @ Matrix.Rotation(angle, 4, 'Y') @ pivot.inverted()
            bpy.ops.render.render(write_still=True)
            cache[dip] = Path(scene.render.filepath).read_bytes()
        return cache[dip]

    with tempfile.TemporaryDirectory(dir=out) as temp:
        scene.render.filepath = str(Path(temp).resolve()/'check.jpg')
        if still:
            for when in (0, 146):
                (out/f'plank{when}.jpg').write_bytes(picture(rows[when]['new_drop_cm']))
            return

        def label(text, x, y, color, size):
            return (f"drawtext=font=DejaVu Sans:text='{text}':fontsize={size}:"
                    f"fontcolor={color}:x={x}:y={y}")

        filters = ','.join([
            'tile=2x1:nb_frames=2:padding=4:color=0x101a24',
            'pad=964:428:0:54:0x101a24',
            label('ДО', 24, 16, '0xffb773', 22),
            label('ПОСЛЕ', 508, 16, '0x68e4ca', 22),
            label('КУБЕНА   /   ПОДХВАТ ТРАПА', 216, 20, '0xc5d6e5', 16),
            label('ЗАМЕДЛЕНО В 2 РАЗА', 739, 20, '0xc5d6e5', 16),
            label('Геометрия игры P35M    •    60 Гц    /    Blender Cycles, вне UE', 24, 397, '0xc5d6e5', 16),
            label('ПОСАДКА 35', 825, 397, '0x68e4ca', 16),
            'format=yuv420p'])
        args = ['ffmpeg', '-v', 'error', '-nostdin', '-n', '-f', 'mjpeg', '-framerate', '30',
                '-i', 'pipe:0', '-an', '-vf', filters, '-c:v', 'libx264', '-threads', '2',
                '-crf', '20', '-movflags', '+faststart', str(out/'Gangway.mp4')]
        with subprocess.Popen(args, stdin=subprocess.PIPE) as movie:
            for row in rows[60::2]:
                for col in ('old_drop_cm', 'new_drop_cm'):
                    movie.stdin.write(picture(row[col]))
            movie.stdin.close()
            if movie.wait():
                raise RuntimeError('ffmpeg failed')


if __name__ == '__main__':
    options = sys.argv[sys.argv.index('--')+1:]
    main(*map(Path, options[:4]), still='--still' in options[4:])
