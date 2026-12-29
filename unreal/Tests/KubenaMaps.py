"""Original river slope tiles and optical depth from game terrain, no photo inputs.
World metric positions in metres UE. Map data © OpenStreetMap contributors, ODbL 1.0.
Run from unreal/ after RestoreData. SciPy, NumPy, Pillow.
"""
import argparse
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import distance_transform_edt
from NorthPlants import DATA,check,parts

WIDTH,HEIGHT=2048,1024


def encode(*channels):
    return np.round(255.*np.clip(np.stack(channels,axis=2),0.,1.)).astype(np.uint8)


def waves():
    # Periodic spectrum in cycles / metre. Broader low-frequency wind streaks
    # and crossed capillary bands are advected on independent UV bases in UE.
    n=1024
    rng=np.random.default_rng(341975)
    y,x=np.meshgrid(np.fft.fftfreq(n,12./n),np.fft.fftfreq(n,12./n),indexing='ij')
    def layer(a,b,angle):
        u=x*np.cos(angle)+y*np.sin(angle)
        v=y*np.cos(angle)-x*np.sin(angle)
        power=np.exp(-.5*(((abs(u)-a)/(.37*a))**2+(v/b)**2))
        spectrum=np.fft.fft2(rng.standard_normal((n,n)))*np.sqrt(power)
        h=np.fft.ifft2(spectrum).real
        return h/h.std()
    pattern=layer(1.4,.68,.52)+.26*layer(4.,1.7,.17)+.086*layer(9.,3.7,.68)+.034*layer(16.,7.,1.1)
    # Difference slopes for a tileable height graph. U,V are mesh tangent axes.
    h=pattern*.0036
    slopes=np.array([(np.roll(h,1,i)-np.roll(h,-1,i))*(n/24.) for i in (1,0)])
    print('RMS height mm',h.std()*1000.,'RMS slopes',slopes.std((1,2)))
    broad=layer(.38,.21,.34)
    rgba=encode(.5+slopes[0]*2.,.5+slopes[1]*2.,.5+.185*broad,.5+.15*pattern)
    for axis in (0,1):
        q=np.diff(rgba[:,:,:2].astype(float),axis=axis,append=rgba[:1,:,:2] if axis==0 else rgba[:,:1,:2])
        ratio=abs(q.take(-1,axis=axis)).mean()/abs(q).mean()
        check(.7<ratio<1.3,'visible slope seam')
        print('periodic slope ratio',axis,ratio)
    check(((rgba[:,:,:2]==0)|(rgba[:,:,:2]==255)).mean()<.0005,'saturated normal')
    return rgba


def depth():
    world=json.loads((DATA/'runtime/world.json').read_bytes())
    check(world['tiles'][73]['center']==[-143000,-39000,0],'river placement')
    # UV.x is -Y, UV.y is +X. Origin at (-1990,430) in the project frame.
    scale=4
    rows,cols=HEIGHT*scale,WIDTH*scale
    h=np.full((rows,cols),-np.inf)
    dx=1100./rows
    dy=1700./cols
    for tile in world['tiles']:
        o=np.array(tile['center'])*.01
        if not tile['mesh'] or abs(o[0]+1430.)>780. or abs(o[1]+390.)>1090.:continue
        for mi,v,f in parts(DATA/'meshes'/(tile['mesh']+'.p35')):
            if mi!=78: continue
            tri=v[f]+o
            for a,b,c in tri[(tri[:,:,2].min(1)<-2.)&(tri[:,:,0].max(1)>-1990.)]:
                lo,hi=np.minimum(np.minimum(a,b),c),np.maximum(np.maximum(a,b),c)
                i0=max(0,int(np.ceil((lo[0]+1990.)/dx-.5)))
                i1=min(rows,int(np.floor((hi[0]+1990.)/dx-.5))+1)
                j0=max(0,int(np.ceil((430.-hi[1])/dy-.5)))
                j1=min(cols,int(np.floor((430.-lo[1])/dy-.5))+1)
                if i0>=i1 or j0>=j1:continue
                p,q=b-a,c-a
                cross=p[0]*q[1]-p[1]*q[0]
                if abs(cross)<1.e-12:continue
                x=-1990.+(np.arange(i0,i1)[:,None]+.5)*dx-a[0]
                y=430.-(np.arange(j0,j1)[None,:]+.5)*dy-a[1]
                u,vv=(x*q[1]-y*q[0])/cross,(y*p[0]-x*p[1])/cross
                inside=(u>=-1.e-8)&(vv>=-1.e-8)&(u+vv<=1.+1.e-8)
                part=h[i0:i1,j0:j1]
                part[inside]=np.maximum(part[inside],(a[2]+u*p[2]+vv*q[2])[inside])
    wet=(h< -2.)&np.isfinite(h)
    metres=np.where(wet,-2.-h,0.)
    check(abs(wet.sum()*dx*dy-266204.37)<120. and .0<=metres.min() and max(metres.ravel())<=3.501,'water footprint')
    print('water area in raster m²',wet.sum()*dx*dy,'max depth m',metres.max())
    metres=metres.reshape(HEIGHT,scale,WIDTH,scale).mean((1,3))
    distance=distance_transform_edt(metres>0.,sampling=(dx*scale,dy*scale))
    s=np.clip((distance-.5)/10.,0.,1.)
    return encode((1.-np.exp(-1.15*metres))/(1.-np.exp(-1.15*3.5)),s*s*(3.-2.*s),metres/3.5)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--out',type=Path,default=Path('Saved/Ripple'))
    cli.add_argument('--check',action='store_true')
    opt=cli.parse_args()
    opt.out.mkdir(parents=True,exist_ok=True)
    for name,make in [('KubenaFlow',waves),('KubenaDepth',depth)]:
        path=opt.out/(name+'.png')
        arr=make()
        if not opt.check:
            Image.fromarray(arr).save(path)
        check(np.array_equal(np.asarray(Image.open(path)),arr),'stale map '+name)
        print(path,hashlib.sha256(path.read_bytes()).hexdigest())
