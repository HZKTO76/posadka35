"""Кадры досье №25. Лица из экспортированных игровых поз P35H, Cycles."""
import sys
import subprocess
from pathlib import Path

import bpy
from DuoPoseView import Source, studio
from RiverView import render


def portraits(data, out, utug, dest):
    dest.mkdir(exist_ok=True, parents=True)
    subprocess.run([out/'BulletinCast', data, utug, out, '-1'], check=True)
    for i, (name, folder) in enumerate([('hero', data), ('utug', utug)]):
        render(data, None, [], eye=(118, 5-10*i, 162), target=(0, 0, 158),
               lens=83, samples=10, threads=4)
        scene = bpy.context.scene
        scene.render.resolution_x = scene.render.resolution_y = 512
        scene.view_settings.exposure = -.85
        scene.render.image_settings.quality = 89
        studio.actor(Source(folder, name), out/(name+'.bin'), name)
        scene.render.filepath = str((dest/f'frame{i}.jpg').resolve())
        bpy.ops.render.render(write_still=True)


if __name__ == '__main__':
    portraits(*map(Path, sys.argv[1:]))
