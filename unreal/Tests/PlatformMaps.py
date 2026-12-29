"""Original maps for the station platform. No photograph or external texture input.
Run from unreal/ with NumPy, SciPy and Pillow.
PlatformBase (sRGB + linear roughness) and PlatformNormal (DirectX): 1.5 m, wrap both axes.
PlatformRuns (linear masks): 12 m x 550 mm, wrap U, clamp V, V=0 at the upper lip.
R dirt washed down the wall, G coating loss, B susceptibility to wetting.
"""
import argparse
from hashlib import sha256
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter, map_coordinates

SIZE=1024
MM=1500./SIZE
W,H=2048,256
DX,DY=12000./W,550./H


def ramp(a,b,x):
    t=np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def unit(a):
    return (a-a.mean())/a.std()


def field(rng,sx,sy=None,wall=False,warp=0.):
    # Cubic interpolation between independent knots at the requested spacing in mm.
    w,h,dx,dy=(W,H,DX,DY) if wall else (SIZE,SIZE,MM,MM)
    cols=max(3,round(w*dx/sx))
    rows=max(2,round(h*dy/(sy or sx)))
    padding=3 if wall else 0
    knots=rng.standard_normal((rows+padding*2,cols),dtype=np.float32)
    x=(np.arange(w,dtype=np.float32)[None,:]+.5+warp/dx)*(cols/w)
    y=(np.arange(h,dtype=np.float32)[:,None]+.5)*(rows/h)+padding
    return unit(map_coordinates(knots,np.array(np.broadcast_arrays(y,x)),order=3,mode='grid-wrap'))


def grains(rng,count,low,high,pores=False,shift=(0,0)):
    # Local coordinate patches with periodic addressing. Limit work per particle
    # by its maximum radius. A chipped stone is the intersection of five to eight
    # half planes; a pore has a curved profile and no directional shading.
    radius=high/(2.*MM)
    side=np.arange(-int(np.ceil(radius+1)),int(np.ceil(radius+1))+1,dtype=np.float32)
    x,y=np.meshgrid(side,side)
    x,y=x.ravel()[None,:],y.ravel()[None,:]
    cover=np.zeros(SIZE*SIZE,np.float32)
    index=np.zeros(SIZE*SIZE,np.int32)
    tone=rng.normal(0.,1.,count+1).astype(np.float32)
    z=rng.uniform(.45,1.,count+1).astype(np.float32)
    for first in range(0,count,1024):
        n=min(1024,count-first)
        def rand(a,b):
            return rng.uniform(a,b,(n,1)).astype(np.float32)
        r=rand(low,high)/(2.*MM)
        aspect=rand(.54 if pores else .39,1.)
        angle=rand(0.,np.pi)
        co,si=np.cos(angle),np.sin(angle)
        px,py=rand(0.,SIZE),rand(0.,SIZE)
        u,v=x-(px%1.),y-(py%1.)
        a,b=u*co+v*si,(v*co-u*si)/aspect
        if pores:
            dist=r-np.sqrt(a*a+b*b)
        else:
            dist=r.copy()
            for j in range(7):
                az=(j+rand(-.3,.3))*np.float32(2.*np.pi/7.)
                dist=np.minimum(dist,rand(.67,1.)*r-a*np.cos(az)-b*np.sin(az))
        mask=ramp(-.58,.77,dist*np.sqrt(aspect))
        ii=((py.astype(int)+y.astype(int)+shift[1])%SIZE)*SIZE+(px.astype(int)+x.astype(int)+shift[0])%SIZE
        active=mask>0
        where=ii[active]
        val=mask[active]
        ids=np.broadcast_to(np.arange(1+first,1+first+n)[:,None],ii.shape)[active]
        np.maximum.at(cover,where,val)
        take=val==cover[where]
        index[where[take]]=ids[take]
    idx=index.reshape(SIZE,SIZE)
    return cover.reshape(SIZE,SIZE),tone[idx],z[idx]


def concrete():
    rng=np.random.default_rng(390015)
    coarse,c_color,c_z=grains(rng,6500,7.,25.)
    sand,s_color,s_z=grains(rng,45000,1.7,7.4)
    pit,_,p_z=grains(rng,11300,1.1,5.5,pores=True)
    cloud,patch,cement,grit=[field(rng,mm) for mm in (245.,67.,16.,4.)]
    grain=rng.standard_normal((SIZE,SIZE),dtype=np.float32)
    # Aggregate appears through a partially worn cement paste, with occasional
    # quartz-rich patches and a few dark inclusions. No occlusion baked into RGB.
    wear=ramp(-1.2,1.45,.48*cloud+.72*patch+.47*cement+.21*grit)
    rock=coarse*(.24+.76*wear)
    fines=sand*(.52+.48*wear)*(1.-.73*rock)
    pore=pit*(1.-.75*coarse)*(.66+.34*ramp(-1.1,1.,cement))
    iron=field(rng,98.)*.81+field(rng,24.)*.34
    tint=.88*iron+.81*patch+rock*c_color*.83+fines*s_color*.47
    quartz=np.clip(c_color,-1.85,1.78)
    shade=(3.9*cloud+3.7*patch+4.9*cement+5.8*grit+5.3*grain
           +rock*(27.*quartz-5.)+fines*(24.*np.clip(s_color,-2.,2.)-3.)-23.*pore)
    shade=148.+shade-shade.mean()
    base=np.stack((shade+1.1+1.9*tint,shade+.2*tint,shade-2.1-1.7*tint),axis=2)
    rough=np.clip(.835+.018*cement+.014*patch+.022*grain+.018*grit
                  -.092*rock-.041*fines+.095*pore,.58,.987)
    height=(.36*cloud+.18*patch+.107*cement+.053*grit+.066*grain
            +rock*c_z*.60+fines*s_z*.35-pore*p_z*1.62)
    height=gaussian_filter(height,.38,mode='wrap')
    return base,rough,height


def runs():
    rng=np.random.default_rng(391200)
    def noise(sx,sy,warp=0.):
        return field(rng,sx,sy,True,warp)
    y=(np.arange(H,dtype=np.float32)[:,None]+.5)*DY
    # Broad and thin runnels meander below an uneven top edge. Independent
    # wetting lengths avoid horizontal cutoffs or a regular corrugation pattern.
    warp=4.3*noise(126.,240.)+1.8*noise(64.,59.)+.73*noise(35.,24.)
    patch=noise(176.,204.)
    pits=noise(11.,9.)
    grain=rng.standard_normal((H,W),dtype=np.float32)
    water=np.zeros((H,W),dtype=np.float32)
    for count,w0,w1,h0,h1,amp in ((187,9.,48.,130.,700.,.65),(563,3.,15.,25.,415.,.79)):
        for _ in range(count):
            x0=rng.uniform(0,W)
            span=rng.uniform(w0,w1)
            length=rng.uniform(h0,h1)
            strength=rng.uniform(.13,amp)
            j=np.arange(int(x0)-int(span*4/DX)-4,int(x0)+int(span*4/DX)+5)
            d=(j+.5-x0)*DX+warp[:,j%W]+rng.uniform(-.028,.028)*y
            width=span*(1.-.45*ramp(.2,1.,y/length))
            flow=np.exp(-.5*(d/width)**2)*(1.-ramp(.18,1.06,y/length))
            water[:,j%W]+=strength*flow
    splash=np.exp(-(550.-y)/75.)*(.3+.18*noise(41.,24.)+.08*pits)
    raw=(.82*water+.16*noise(38.,263.,warp)+.11*patch+.087*pits+.053*grain+
         .13*np.exp(-y/53.)+splash)
    dirt=ramp(-.11,1.28,raw)
    # Chipped coating combines small detached flakes with larger worn patches.
    chips=(.44*patch+.62*noise(48.,65.)+.56*noise(22.,18.)+.43*pits+.39*grain+
           .24*water+.35*np.exp(-y/21.)+.15*splash)
    loss=.18*ramp(-1.4,1.2,chips)+.82*ramp(.74,1.93,chips)
    wet=ramp(-1.32,1.98,.71*noise(215.,196.)+.31*noise(59.,93.)+.18*pits+
             .48*water+.68*splash+.37*loss+.11*grain)
    # Put U=0 inside a region of average vertical contrast. The shifted seam is
    # only a cyclic change of origin; no row is interpolated or duplicated.
    return np.roll(np.stack((dirt,loss,wet),axis=2),-288,axis=1)


def make():
    base,rough,height=concrete()
    slopes=[(np.roll(height,1,axis=i)-np.roll(height,-1,axis=i))/(2.*MM) for i in (1,0)]
    n=np.stack((*slopes,np.ones_like(height)),axis=2)
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    def pack(a):
        return np.rint(a.clip(0.,255.)).astype('u1')
    return {'PlatformBase':pack(np.dstack((base,rough*255.))),
            'PlatformNormal':pack((n.astype(np.float64)+1.)*127.5),
            'PlatformRuns':pack(255.*runs())},slopes


def require(condition,reason):
    if not condition:
        raise ValueError(reason)


def verify(maps,slopes):
    rgba=maps['PlatformBase'].astype(float)
    mean=rgba.mean((0,1))
    require(np.all(abs(mean[:3]-147.)<10.),'concrete tone')
    require(np.all((rgba.std((0,1))>8.)&(rgba.std((0,1))<23.)),'aggregate contrast')
    require(.80<mean[3]/255.<.86,'roughness')
    n=maps['PlatformNormal']/127.5-1.
    z=np.sqrt(np.maximum(0.,1.-np.sum(n[:,:,:2]**2,axis=2)))
    error=np.abs(np.linalg.norm(n,axis=2)-1.).max()
    require(error<.007 and z.min()>.62 and np.abs(z-n[:,:,2]).max()<.015,'unit normal')
    for i,slope in enumerate(slopes):
        require((slope*n[:,:,i]).min()>=0.,'DirectX sign')
        require(.04<n[:,:,i].std()<.16,'normal response')
    print('roughness',round(mean[3]/255.,6),'normal Z',round(z.min(),5),
          'max length error',round(error,6))
    masks=maps['PlatformRuns']/255.
    require(np.all(masks.std((0,1))>.18),'weak mask')
    corr=np.corrcoef(masks.reshape(-1,3).T)
    require(np.max(np.abs(corr-np.eye(3)))<.50,'duplicated masks')
    dirt=masks[:,:,0]
    require(dirt[:25].mean()>dirt[117:140].mean()+.20,'run-off coverage')
    require(np.abs(np.diff(dirt,axis=1)).mean()>1.25*np.abs(np.diff(dirt,axis=0)).mean(),
            'run-off direction')
    print('runs percentiles',np.round(np.percentile(masks,[10,50,90],axis=(0,1)),3))
    # Crossing the tile boundary must preserve individual grain IDs and coverage.
    for pores in (False,True):
        a=grains(np.random.default_rng(4),1600,1.5,17.,pores)
        b=grains(np.random.default_rng(4),1600,1.5,17.,pores,(231,522))
        for layer,other in zip(a,b):
            require(np.array_equal(layer,np.roll(other,(-522,-231),(0,1))),'particle seam')


def main():
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/PlatformMaps'))
    cli.add_argument('--check',action='store_true',help='Verify without rewriting')
    args=cli.parse_args()
    maps,slopes=make()
    if not args.check:
        args.out.mkdir(exist_ok=True,parents=True)
        for name,pixels in maps.items():
            Image.fromarray(pixels).save(args.out/(name+'.png'))
    for name,pixels in maps.items():
        path=args.out/(name+'.png')
        with Image.open(path) as im:
            require(im.mode==('RGBA' if name=='PlatformBase' else 'RGB'),'channel count')
            require(im.size==((W,H) if name=='PlatformRuns' else (SIZE,SIZE)),'map size')
            if not np.array_equal(np.asarray(im),pixels):
                raise ValueError('regeneration failed for '+name)
        data=pixels.astype(np.float32)
        print(name,sha256(path.read_bytes()).hexdigest())
        print('mean',np.round(data.mean((0,1),dtype=float),3),'std',np.round(data.std((0,1),dtype=float),3))
        for axis in ([1] if name=='PlatformRuns' else [0,1]):
            diff=np.abs(data-np.roll(data,1,axis=axis))
            ratio=np.take(diff,0,axis=axis).mean(0)/diff.mean((0,1))
            print('axis',axis,'seam ratios',np.round(ratio,3))
            require(np.all(abs(ratio-1.)<.25),name+' seam contrast')
    verify(maps,slopes)


if __name__=='__main__':main()
