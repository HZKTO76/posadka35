"""Original crushed-stone ballast. No photos or external textures.
python -B Tests/BallastMaps.py --out Saved/BallastMaps [--check]
1 metre, periodic UV. Base RGB sRGB, roughness A linear, normal DirectX.
"""
import argparse
from hashlib import sha256
from pathlib import Path

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

N=1024
MM=1000./N
SEED=402501


def check(ok,why):
    if not ok:
        raise ValueError(why)


def ramp(a,b,v):
    t=np.clip((v-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def blur(a,s):
    return gaussian_filter(a,s/MM,mode='wrap')


def field(rng,mm):
    a=rng.standard_normal((N,N),dtype=np.float32)
    v=blur(a,mm) if mm else a
    return (v-v.mean())/v.std()


def pack(rng,n,lo,hi):
    # Random order with partial overlap. Exclusion applies only to centres
    # within this surface layer. The smaller pieces have their own depths.
    r=rng.triangular(lo,(lo+hi)*.45,hi,n)*.5
    if lo<20:
        return np.column_stack((r,rng.uniform(0,N,(n,2))))
    p=np.zeros((n,2))
    for j,radius in enumerate(r):
        for _ in range(16):
            q=rng.uniform(0,N,2)
            d=np.abs(p[:j]-q)
            d=np.minimum(d,N-d)
            if np.all(np.sum(d*d,1)>((r[:j]+radius)*.40/MM)**2):
                break
        p[j]=q
    return np.column_stack((r,p))


def bed(shift=(0,0)):
    rng=np.random.default_rng(SEED)
    # Height in mm. Tilt and chipped edges vary per clast, not per cell.
    chip=field(rng,.91)
    cx=.37*field(rng,1.6)+.16*field(rng,.42)
    cy=.37*field(rng,1.6)+.16*field(rng,.42)
    height=np.roll(np.clip(.62*field(rng,1.7)+.35*chip,-1.5,1.5),shift,(0,1))
    label=np.zeros((N,N),np.int32)
    ridge=np.zeros_like(height)
    fracture=np.zeros_like(height)
    properties=[(0.,0.,0.,0.,0.,0.)]
    coarse=0
    # Fines and partially buried gravel, then the large exposed stones.
    for count,low,high,burial in [(6500,4.,16.,-.3),(2700,12.,30.,-.75),(1780,25.,60.,-.65)]:
        if low==25.:
            coarse=len(properties)
        for r,x,y in pack(rng,count,low,high):
            uniform=rng.uniform
            angle=uniform(0.,np.pi)
            c,s=np.cos(angle),np.sin(angle)
            ratio=uniform(.53,1.01)
            if rng.random()<.12:
                ratio=uniform(.32,.56)
            side=int(np.ceil(r*1.38/MM+2.))
            line=np.arange(-side,side+1,dtype=np.float32)
            jj=(line.astype(int)+int(y))%N
            ii=(line.astype(int)+int(x))%N
            src=np.ix_(jj,ii)
            dx=(line[None,:]-float(x%1))*MM+cx[src]
            dy=(line[:,None]-float(y%1))*MM+cy[src]
            a=c*dx+s*dy
            b=(c*dy-s*dx)/ratio
            # The footprint is clipped by independently inclined fracture planes.
            # One or two broad cleavage faces dominate the exposed upper surface.
            k=int(rng.integers(5,10))
            theta=(np.arange(k)+uniform(-.34,.34,k))*2.*np.pi/k
            depth=burial+uniform(-.12,.035)*r
            top=r*uniform(.34,.85)+depth
            tilt=uniform(0.,np.pi*2.)
            cap=top+uniform(.04,.48)*(dx*np.cos(tilt)+dy*np.sin(tilt))
            for t in theta[:int(rng.integers(1,4))]:
                upper=top+r*uniform(-.08,.28)-(dx*np.cos(t+tilt)+dy*np.sin(t+tilt))*uniform(.23,.82)
                cap=np.minimum(cap,upper)
            sidewall=1.65*np.minimum(r-np.abs(a),(r-np.abs(b))*ratio)
            for t in theta:
                inset=uniform(.62,1.)*r
                slope=uniform(1.01,2.22)/np.hypot(np.cos(t),np.sin(t)/ratio)
                sidewall=np.minimum(sidewall,(inset-a*np.cos(t)-b*np.sin(t))*slope)
            raw=np.minimum(sidewall+depth,cap)
            seam=0.
            # Irregular splits and small scarps are discontinuous across clasts.
            if r>8. and rng.random()<.40:
                u=uniform(0.,2.*np.pi)
                along=dx*np.cos(u)+dy*np.sin(u)
                cross=dx*np.sin(u)-dy*np.cos(u)+uniform(-.55,.55)*r+chip[src]*.29
                seam=np.exp(-1.7*np.abs(cross))*ramp(-.8*r,.04*r,along)
                raw=raw-seam*uniform(.45,1.25)-ramp(-.6,.7,cross)*seam*.65
            # Wrap the destination, never truncate stones that cross an image edge.
            dst=np.ix_((jj+shift[0])%N,(ii+shift[1])%N)
            z=height[dst]
            active=(raw>z)&(sidewall>0.)
            height[dst]=np.where(active,raw,z)
            label[dst]=np.where(active,len(properties),label[dst])
            fracture[dst]=np.where(active,seam,fracture[dst])
            ridge[dst]=np.where(active,np.exp(-np.abs(cap-sidewall-depth)*1.4),ridge[dst])
            tint=uniform(-1.,1.)
            if rng.random()<.13:
                tint=uniform(1.25,2.3)
            properties.append((2.*r,rng.normal(),tint,rng.normal(),uniform(.35,1.8),uniform(.1,1.)))
    return height,label,ridge,fracture,np.asarray(properties,np.float32),coarse


def make():
    clasts=bed()
    h,ids,ridge,split,props,coarse=clasts
    rng=np.random.default_rng(SEED+1)
    size,colour,warm,roughness,crystals,vein=props[ids].transpose((2,0,1))
    dust,ore,cloud,grain,fine=[field(rng,m) for m in (48.,12.,3.,.79,0.)]
    # Generative mineral flecks and quartz streaks. No lighting direction in RGB.
    mica=ramp(1.02,2.22,.68*grain+.85*fine+.27*cloud)
    dark=ramp(1.,2.27,-.86*grain-.62*fine+.26*ore)
    quartz=ramp(1.45,2.25,.87*cloud+.40*grain+.24*fine)*vein
    noise=4.2*cloud+5.*grain+4.6*fine+crystals*(25.*mica-22.*dark)+22.*quartz
    # Lower layers carry more fines. A shallow, isotropic cavity term models
    # the darker substrate, without a preferred direction or baked cast shadows.
    clear=ramp(-2.,8.,h)
    pocket=ramp(.35,5.5,blur(h,4.8)-h)
    exposed=ramp(6.,31.,size)
    tone=89.+16.*np.clip(colour,-2.2,2.2)+17.*clear+8.*exposed-18.*pocket
    tone+=noise+4.*dust+2.9*ore+4.5*ridge-17.*split
    hue=warm+.21*ore+.18*cloud+.13*dust
    rgb=np.stack((tone+3.+6.5*hue,tone+.55*hue,tone-3.-6.2*hue),axis=2)
    rgb=gaussian_filter(rgb,(.34,.34,0.),mode='wrap')
    rough=.86+.035*roughness+.021*grain+.018*fine-.077*clear+.051*pocket-.078*mica-.055*quartz
    rough=np.clip(rough,.59,.976)
    h=blur(h+.17*cloud+.112*grain+.118*fine+.106*mica-.115*dark,.53)
    slopes=[(np.roll(h,1,axis=a)-np.roll(h,-1,axis=a))/(2.*MM) for a in (1,0)]
    normals=np.stack((*slopes,np.ones_like(h)),axis=2)
    normals/=np.linalg.norm(normals,axis=2,keepdims=True)
    def u8(x):
        return np.clip(np.rint(x),0,255).astype(np.uint8)
    base=u8(np.dstack((rgb,255.*rough)))
    normal=u8(127.5*(1.+normals))
    return {'BallastBase':base,'BallastNormal':normal},(h,slopes,clasts)


def preview(out,maps):
    # Diagnostic only. Both UV boundaries run through the image interior.
    base=maps['BallastBase']/255.
    rgb=base[:,:,:3]
    linear=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    n=maps['BallastNormal']/127.5-1.
    light=np.array([-.75,-.44,.48])
    light/=np.linalg.norm(light)
    half=light+[0.,0.,1.]
    half/=np.linalg.norm(half)
    diffuse=np.maximum(0.,n@light)
    spec=np.maximum(0.,n@half)**(12.+32.*(1.-base[:,:,3]))
    lit=linear*(.34+1.76*diffuse)[:,:,None]+(.07*spec*diffuse*(1.1-base[:,:,3]))[:,:,None]
    rgb8=np.uint8(np.clip(255.*(1.055*lit**(1./2.4)-.055),0.,255.))
    Image.fromarray(np.roll(rgb8,(512,512),(0,1))).save(out/'BallastSide.jpg',quality=96,subsampling=0)


def span(ids,coarse):
    # Project the visible silhouette of each stone onto 18 axes at 10-degree
    # intervals. Unwrap around one sample of that stone before measuring.
    y,x=np.where(ids>=coarse)
    index=ids[y,x]-coarse
    n=index.max()+1
    def local(p):
        ref=np.zeros(n,dtype=int)
        ref[index]=p
        return (((p-ref[index]+N//2)%N)-N//2)*MM
    x,y=local(x),local(y)
    diameter=np.zeros(n)
    for a in np.arange(18)*np.pi/18.:
        p=x*np.cos(a)+y*np.sin(a)
        hi,lo=np.zeros(n),np.zeros(n)
        np.maximum.at(hi,index,p)
        np.minimum.at(lo,index,p)
        diameter=np.maximum(diameter,hi-lo+MM)
    return diameter


def verify(maps,stats,replay):
    h,slopes,clasts=stats
    _,ids,_,_,props,coarse=clasts
    if replay:
        offset=(347,613)
        shifted=bed(offset)
        for a,b in zip(clasts[:4],shifted[:4]):
            check(np.array_equal(np.roll(a,offset,(0,1)),b),'stone wrap mismatch')
        print('shifted raster match',offset)
    coverage=(ids>=coarse).mean()
    counts=np.bincount(ids.ravel(),minlength=len(props))
    check(N*MM==1000. and np.all((props[coarse:,0]>=25.)&(props[coarse:,0]<=60.)),'nominal scale')
    check(.68<coverage<.81 and np.count_nonzero(counts[coarse:]>=100)>1600,'surface coverage')
    visible=span(ids,coarse)
    pct=np.percentile(visible[counts[coarse:coarse+len(visible)]>=100],[10,50,90])
    check(24.<pct[1]<45.,'visible fragment scale')
    print('visible major span in mm p10/50/90',pct)
    print('nominal mm and visible fraction',np.percentile(props[coarse:,0],[0,50,100]),coverage,
          'visible clasts >=100 pixels',np.sum(counts[coarse:]>=100))
    print('height mm',np.percentile(h,[0,1,50,99,100]))
    print('roughness',np.percentile(maps['BallastBase'][:,:,3]/255.,[1,50,99]))
    n=maps['BallastNormal']/127.5-1.
    err=np.abs(np.linalg.norm(n,axis=2)-1.).max()
    print('normal z',np.percentile(n[:,:,2],[0,1,50,99]),'unit error',err)
    z=np.sqrt(np.maximum(1.-(n[:,:,:2]**2).sum(2),0.))
    check(err<.007 and z.min()>.24 and np.max(abs(z-n[:,:,2]))<.023,'unit vector or Z reconstruction')
    print('decoded XY -> Z min and error',z.min(),np.max(abs(z-n[:,:,2])))
    rgba=maps['BallastBase'].astype(float)
    check(95.<rgba[:,:,:3].mean()<118. and .75<rgba[:,:,3].mean()/255.<.85,'albedo or roughness')
    check(np.all(np.abs(n[:,:,:2].mean((0,1)))<.012),'normal bias')
    for i,slope in enumerate(slopes):
        check((slope*n[:,:,i]).min()>=0.,'DirectX slope')
        # Independent central derivatives along increasing U, V.
        dh=np.gradient(h,MM,axis=1-i)[1:-1,1:-1]
        check(np.allclose(slope[1:-1,1:-1],-dh),'axis swap')
        corr=np.corrcoef(n[:,:,i].ravel(),rgba[:,:,1].ravel())[0,1]
        print('normal and green correlation',i,corr)
        check(abs(corr)<.03,'directional bias in albedo')
    for k,array in maps.items():
        a=array.astype(float)
        print(k,'mean',a.mean((0,1)),'std',a.std((0,1)))
        for d in (0,1):
            delta=np.abs(a-np.roll(a,1,axis=d))
            ratio=np.take(delta,0,axis=d).mean(0)/delta.mean((0,1))
            print('seam',d,ratio)
            check(np.all(np.abs(ratio-1.)<.20),k+' contrast at seam')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--out',type=Path,default=Path('Saved/BallastMaps'))
    p.add_argument('--check',action='store_true')
    args=p.parse_args()
    maps,stats=make()
    verify(maps,stats,args.check)
    if not args.check:
        args.out.mkdir(exist_ok=True,parents=True)
        preview(args.out,maps)
    for key,pixels in maps.items():
        path=args.out/(key+'.png')
        if not args.check:
            Image.fromarray(pixels).save(path)
        with Image.open(path) as image:
            check(image.size==(N,N) and image.mode==('RGBA' if key=='BallastBase' else 'RGB'),key)
            check(np.array_equal(np.asarray(image),pixels),key+' regeneration')
        print(path,sha256(path.read_bytes()).hexdigest())


if __name__=='__main__':
    main()
