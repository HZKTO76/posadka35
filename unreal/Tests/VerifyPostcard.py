"""Check StationPreview --postcard, from unreal with Pillow."""
from hashlib import sha256
from pathlib import Path
import json
import sys

from PIL import Image


def check(export,render):
    manifest=json.loads((render/'manifest.json').read_bytes())
    for k,expected in (('width',1280),('samples',64),('seed',205),('ev',-.17),('tree_limit_m',125.),
                       ('sun',[-.72,.69,-.4]),('sun_strength',4.5),('sun_angle',1.1)):
        if manifest[k]!=expected:
            raise ValueError(f'unexpected {k}')
    if manifest['views']!={'Station':dict(eye=[-8.15,-5.72,3.04],target=[-.5,31.,2.56],lens_mm=25.,ortho_width_m=0.)}:
        raise ValueError('unexpected trackside camera')
    for name,count in (('city_39',22369),('detail_39',91912)):
        digest=sha256((export/(name+'.p35')).read_bytes()).hexdigest()
        if manifest['meshes'][name]!=dict(sha256=digest,instances=1,triangles=count):
            raise ValueError(f'unexpected {name} export')
    with Image.open(render/'Station.png') as image:
        if image.size!=(1280,720) or image.mode!='RGB':
            raise ValueError('expected an RGB still, 1280×720 pixels')
        if min(b-a for a,b in image.getextrema())<96:
            raise ValueError('underexposed or empty frame')
        print('Station RGB SHA-256',sha256(image.tobytes()).hexdigest())


if __name__=='__main__':
    check(*map(Path,sys.argv[1:]))
