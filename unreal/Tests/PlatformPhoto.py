"""Optional image-space comparison of the two central panel joints and pale stripe.
Station, Macs24 2013-08-15, CC BY-SA 3.0. Original is *not* an asset or distributed here.
https://commons.wikimedia.org/wiki/File:Kharovskaya_railway_station_2013.jpg
From unreal/ with the same local JPEG as StationFacade.py:
python3 -B Tests/PlatformPhoto.py --photo Saved/CityEvidence/Kharovskaya_railway_station_2013.jpg
"""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import numpy as np
from PIL import Image

# Manually matched dark joints nearest the two ends of one panel.
JOINTS=[((1055,1732),(1976,1646)),((1076,1739),(2002,1652)),
        ((1024,1720),(1917,1636)),((1005,1714),(1888,1631))]
# Image columns and rows for the two bright railheads of the first complete
# track in the foreground. The first bright pair at y=1762 belongs to the
# platform stripe and the far rail and must not be mistaken for a gauge.
RAILS=[(900,1865,2001),(1600,1789,1912),(2000,1744,1859),(2800,1649,1744),(3500,1563,1638)]
STRIPE=[(900,1762),(1200,1735),(1600,1699),(2000,1660),(2400,1619),(2800,1579),(3200,1540)]


def survey(photo,camera):
    c=json.loads(camera.read_bytes())
    if sha256(photo.read_bytes()).hexdigest()!=c['sha256']:
        raise ValueError('expected original Macs24 photograph')
    with Image.open(photo) as im:
        if im.size!=(3792,2007):
            raise ValueError('uncropped reference required')
        grey=np.asarray(im.convert('L'),dtype=float)
        rgb=np.asarray(im)
    def ray(x,y):
        # Unit camera clearance above a locally level surface. No georeferencing.
        v=np.array(c['forward'])+(np.array(c['right'])*(x-1896)+np.array(c['up'])*(1003.5-y))/c['focal_px']
        return -v[:2]/v[2]
    def level(x,y,y2):
        # Approximate local tangent in image space from the highlights in RAILS.
        along=ray(x+1,y-.11)-ray(x,y)
        delta=ray(x,y2)-ray(x,y)
        return abs(np.linalg.det([along,delta]))/np.linalg.norm(along)
    heights=[]
    for x,y,y2 in RAILS:
        for j in (y,y2):
            if grey[j,x-3:x+4].mean()<grey[j-7,x-3:x+4].mean()+30.:
                raise ValueError('rail highlight')
        heights.append(1.59/level(x,y,y2))
    # Prior of 1.590 m head-centre spacing and +200 mm platform from the game.
    # The fitted view has unknown pitch error, crop, track grade and intrinsics.
    # Consequently these are consistency checks, not surveyed panel dimensions.
    spacing=[]
    for a,b in JOINTS:
        for x,y in (a,b):
            center=grey[y-1:y+2,x-2:x+3].mean()
            shoulders=np.mean([grey[y-1:y+2,i-2:i+3].mean() for i in (x-13,x+13)])
            if center+4.>shoulders:
                raise ValueError(('joint contrast',x,y,center,shoulders))
        spacing.append(np.linalg.norm(ray(*a)-ray(*b)))
    print('eye above rail assuming 1590 mm centres, m',np.round(heights,3))
    for lift in (.1,.2,.3):
        print('platform above rail, m',lift,'joint pitch estimates, m',
              np.round(np.array(spacing)*(np.median(heights)-lift),3))
    for x,y in STRIPE:
        cut=rgb[y-7:y+8,x-4:x+5].mean(1)
        luma=cut.mean(1)
        span=np.count_nonzero(luma>(luma.min()+luma.max())*.5)
        bg=np.median(cut[[0,1,13,14]],axis=0)
        light=cut[luma.argmax()]
        if luma.max()-bg.mean()<20 or span>7:
            raise ValueError('stripe')
        print('stripe',x,y,'half contrast width px',span,'RGB',np.rint(light),'adjacent',np.rint(bg))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--camera',type=Path,default=Path('Docs/Handoff/Kharovsk/Grilles/Camera.json'))
    cli.add_argument('--photo',type=Path,required=True)
    args=cli.parse_args()
    survey(args.photo,args.camera)
