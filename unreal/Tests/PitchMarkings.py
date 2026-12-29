"""Original, worn pitch layout in metres. The internal markings are an art direction choice.
RGB = chalk, running track, uncovered soil. A = low-frequency variation. Linear BC7.
Run from unreal/ with NumPy, SciPy, Pillow. No photographs or external textures.
"""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import map_coordinates

from PitchSurvey import outline,signed,check

WIDTH=4096
HEIGHT=2048
STEP=160./WIDTH


def layout():
    _,outline_xy,_=outline()
    basis=np.array([[.9947373368701024,.1024579456976205],[-.1024579456976205,.9947373368701024]])
    poly=(outline_xy+[530.,27.])@basis.T
    # Make sure both paths and the four pitch corners stay inside the mapped area.
    t=np.linspace(0.,2.*np.pi,2001)
    arc=np.column_stack((np.cos(t),np.sin(t)))
    track=np.vstack([arc*32.1+[k,0.] for k in [-39.,39.]])
    track=np.vstack([track]+[np.column_stack([np.linspace(-39.,39.,501),np.full(501,k)]) for k in [-32.1,32.1]])
    check(max(signed(track,poly))<-.1,'running track outside the site')
    print('Minimum mapped margin of a two-lane track in m',-max(signed(track,poly)))
    rng=np.random.default_rng(92330)
    # Generate a single field-wide mask. Pixel centres avoid the half-texel shift at goals.
    def lattice(k):
        return rng.standard_normal((int(80./k)+5,int(160./k)+5),dtype=np.float32)
    scales=(.069,.28,.71,2.7,9.2)
    grids=[lattice(k) for k in scales]
    packed=np.empty((HEIGHT,WIDTH,4),np.uint8)
    def sat(a):
        return np.clip(a,0.,1.)
    for start in range(0,HEIGHT,128):
        v,u=np.mgrid[start:start+128,:WIDTH].astype(np.float32)
        u=(u+.5)*STEP-80.
        v=(v+.5)*STEP-40.
        s,z,m,b,f=[map_coordinates(g,[(v+40.)/k+1.,(u+80.)/k+1.],order=1) for k,g in zip(scales,grids)]
        x,y=abs(u),abs(v)
        r=np.hypot(x,y)
        dist=np.minimum(abs(x-48.)+np.maximum(0.,y-27.),abs(y-27.)+np.maximum(0.,x-48.))
        dist=np.minimum(dist,x+np.maximum(0.,y-27.))
        dist=np.minimum(dist,abs(r-9.15))
        dist=np.minimum(dist,r-.0675)
        for depth,half in [(5.5,9.16),(16.5,20.16)]:
            end=48.-depth
            dist=np.minimum(dist,np.hypot(x-end,np.maximum(0.,y-half)))
            dist=np.minimum(dist,np.hypot(y-half,np.maximum(0.,np.maximum(end-x,x-48.))))
        mark=np.hypot(37.-x,y)
        dist=np.minimum(dist,mark-.0675)
        dist=np.minimum(dist,abs(mark-9.15)+np.maximum(0.,x-31.5))
        corner=np.hypot(x-48.,y-27.)
        dist=np.minimum(dist,abs(corner-1.)+np.maximum(0.,np.maximum(x-48.,y-27.)))
        radius=np.hypot(np.maximum(0.,x-39.),y)
        belt=abs(radius-30.80)
        track=sat(.5+(1.25-belt+.028*z+.037*m+.018*s)/.10)
        lanes=sat(.5+(.031-np.minimum(belt,abs(1.22-belt))+.008*z)/STEP)
        # Worn goalmouths and centre, scuffed touchlines, scattered patches.
        bare=1.14*np.exp(-((x-46.8)/2.65)**2-(y/4.12)**2)
        bare+=.57*np.exp(-(mark/1.03)**2)+.39*np.exp(-(r/3.1)**2)+.34*np.exp(-(corner/1.95)**2)
        bare+=.17*np.exp(-((y-26.7)/.92)**2)*sat(49.-x)
        bare=sat(bare+.25*z+.24*m+.12*b+.12*f+.095*s-.31)
        wear=sat(.87+.12*z+.19*s+.05*b-.42*bare)
        paint=np.maximum(sat(.5+(.0525-dist+.008*s+.005*z)/STEP)*wear,
                         lanes*sat(.45+.22*s+.14*m+.10*b))
        stripe=np.tanh(3.*np.sin((u+.025*m)*np.pi/5.33))*sat(30.-radius)
        tint=sat(.50+.08*f+.086*b+.061*m+.052*z+.038*s+.052*stripe-.045*track)
        packed[start:start+128]=np.rint(255.*np.stack([paint,track,bare,tint],axis=-1)).astype(np.uint8)
    for x,y in [(0.,0.),(-48.,0.),(48.,0.),(37.,0.),(-37.,0.),(0.,9.15),(31.5,20.16),(42.5,9.16),(48.,27.)]:
        i,j=round((y+40.)/STEP),round((x+80.)/STEP)
        check(packed[i-1:i+2,j-1:j+2,0].max()>65 and packed[i,j,1]==0,'bad chalk control')
    print('Channel mean',packed.mean(axis=(0,1))/255.)
    return packed


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--out',type=Path,default=Path('Content/Python/Pitch/PitchLayout.png'))
    cli.add_argument('--check',action='store_true')
    opt=cli.parse_args()
    array=layout()
    if opt.check:
        check(np.array_equal(array,np.asarray(Image.open(opt.out))),'stale pitch layout')
    else:
        Image.fromarray(array).save(opt.out)
