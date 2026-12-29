"""Original 2.00 m stadium surfaces, no input images or scans.
Run from unreal/ with Python 3, Pillow, NumPy and SciPy.
Base is sRGB pigment and linear roughness alpha. Normal is tangent DirectX, +V
down the PNG. Import normals with BC5 and without a green channel flip.
"""
from pathlib import Path
import argparse
from hashlib import sha256
import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image,ImageDraw

SIZE=1024
MM=2000./SIZE
SUPERSAMPLE=3
PAD=112  # Guard pixels keep clipped polygons out of the periodic crop.


def smooth(field,mm):
    return gaussian_filter(field,mm/MM,mode='wrap')


def ramp(a,b,x):
    t=np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def field(rng,mm):
    a=rng.standard_normal((SIZE,SIZE),dtype=np.float32)
    a=smooth(a,mm)
    return (a-a.mean())/a.std()


def rgb(color):
    return np.array(color,dtype=np.float32)


def mix(a,b,q):
    return a+(b-a)*q[...,None]


def normal(height):
    # Centred differences from millimetre heights on a periodic grid.
    dx=(np.roll(height,1,axis=1)-np.roll(height,-1,axis=1))/(2.*MM)
    dy=(np.roll(height,1,axis=0)-np.roll(height,-1,axis=0))/(2.*MM)
    v=np.stack((dx,dy,np.ones_like(dx)),axis=2)
    return v/np.linalg.norm(v,axis=2,keepdims=True)


def pigment(base):
    return np.rint(np.clip(base,0.,255.)).astype('u1')


def encode(base,rough,height):
    albedo=pigment(np.dstack((base,255.*rough)))
    detail=pigment(127.5*(normal(height)+1.))
    return albedo,detail


def tile_polygons(x,y,radius):
    n=SIZE*SUPERSAMPLE
    # Every blade crossing an edge is also drawn on the opposite edge, with
    # the same ordering and attributes. At the corners we need all four copies.
    sx=() if radius<=x<n-radius else ((n,) if x<radius else (-n,))
    sy=() if radius<=y<n-radius else ((n,) if y<radius else (-n,))
    for a in (0,*sx):
        for b in (0,*sy):
            yield x+a+PAD,y+b+PAD


def leaves(rng,shift=(0,0)):
    # A 3x coverage buffer keeps 1.4–4.1 mm tips, folded faces and the
    # occasional straw. Several blades splay out from each short-cut plant.
    n=SIZE*SUPERSAMPLE
    canvas=Image.new('RGB',(n+2*PAD,n+2*PAD))
    draw=ImageDraw.Draw(canvas)
    groups,count=19200,6
    roots=rng.uniform(0,n,(groups,2))
    wind=rng.uniform(0.,2.*np.pi,(groups,1))
    angles=wind+rng.normal(0.,1.6,(groups,count))
    dry=np.clip(rng.beta(1.2,5.4,(groups,1))+rng.normal(0.,.12,(groups,count)),0.,1.)
    angles=angles.ravel()
    dry=dry.ravel()
    size=SUPERSAMPLE/MM
    length=size*rng.uniform(8.,36.,len(angles))*(1.+.24*dry)
    width=size*rng.uniform(1.4,4.1,len(angles))*.5
    bend=rng.uniform(-.26,.26,len(angles))
    off=np.repeat(roots,count,axis=0)+rng.normal(0.,8.*size,(len(angles),2))
    light=np.clip(138.+rng.normal(0.,39.,len(angles)),76.,208.)
    fold=rng.uniform(-29.,29.,len(angles))
    tangent=length[:,None]*np.stack((np.cos(angles),np.sin(angles)),axis=1)
    side=tangent[:,::-1]*np.array([-1.,1.])
    breadth=(width/length)[:,None]*side
    a=.46*tangent+.35*bend[:,None]*side
    b=tangent+bend[:,None]*side
    z=np.zeros_like(a)
    shape=np.stack((-breadth,a-.85*breadth,b,a,z,breadth,a+.85*breadth),axis=1)
    points=np.rint(np.remainder(off+np.array(shift)*SUPERSAMPLE,n)[:,None,:]+shape).astype(int)
    colors=np.stack((light,22.+222.*dry,122.+.45*light),axis=1)
    diff=fold[:,None]*[1.,0.,.96]
    l,r=pigment(colors+diff).tolist(),pigment(colors-diff).tolist()
    centres=np.rint(np.remainder(off+np.array(shift)*SUPERSAMPLE,n)).astype(int)
    for idx,((x,y),p) in enumerate(zip(centres.tolist(),points.tolist())):
        for px,py in tile_polygons(x,y,105):
            pts=[(u+px-x,v+py-y) for u,v in p]
            draw.polygon(pts[:5],fill=tuple(l[idx]))
            draw.polygon([pts[k] for k in (4,3,2,6,5)],fill=tuple(r[idx]))
    return np.array(canvas.crop((PAD,PAD,n+PAD,n+PAD)).resize((SIZE,SIZE),Image.Resampling.BOX),dtype=np.float32)/255.


def turf(rng):
    blades=leaves(rng)
    value,straw,ridge=np.moveaxis(blades,2,0)
    broad=field(rng,53.)
    thatch=field(rng,15.)
    fold=field(rng,4.3)
    pores=field(rng,.9)
    worn=ramp(.82,2.31,.51*thatch+.21*broad+.51*fold)
    dry=np.clip(.88*straw+.041*thatch+.017*broad,0.,1.)
    # Root shadows and small pieces of dirt beneath the clipped leaves.
    grass=mix(rgb((65,89,45)),rgb((132,118,68)),dry)
    soil=mix(rgb((82,67,47)),rgb((112,90,66)),ramp(-1.5,2.,pores+.4*fold))
    blade_weight=1.-.82*worn
    pigment_shift=2.55*broad+3.65*thatch+4.5*fold+5.*pores
    albedo=mix(soil,grass+(47.*value-12.)[...,None],blade_weight)
    albedo+=pigment_shift[...,None]
    albedo+=rgb((4.,2.,1.))
    rough=np.clip(.854+.023*pores+.025*thatch-.094*ridge+.041*dry+.042*worn,.65,.98)
    height=1.15*broad+.88*thatch+.53*fold+.18*pores
    height+=blade_weight*(1.98*ridge+.43*value)-.70*worn
    return albedo,rough,smooth(height,.68)


def chips(rng,shift=(0,0)):
    # Irregular compacted brick and coarse mineral particles. Each stone has
    # its own colour and crest. Rounded edges come from area coverage.
    n=SIZE*SUPERSAMPLE
    canvas=Image.new('RGB',(n+2*PAD,n+2*PAD))
    draw=ImageDraw.Draw(canvas)
    count=95000
    radii=np.clip(rng.lognormal(.81,.48,count),.7,7.25)
    angles=(np.arange(9)[None,:]+rng.uniform(-.26,.26,(count,9)))*(np.pi*2./9.)
    p=radii[:,None]*SUPERSAMPLE/MM*rng.uniform(.71,1.19,angles.shape)
    u,v=p*np.sin(angles),p*np.cos(angles)*rng.uniform(.4,1.,(count,1))
    spin=rng.uniform(0.,np.pi,(count,1))
    cs,sn=np.cos(spin),np.sin(spin)
    verts=np.stack((cs*u-sn*v,sn*u+cs*v),axis=2)
    rock=rng.random(count)<.047
    center=np.remainder(rng.uniform(0.,n,(count,2))+np.array(shift)*SUPERSAMPLE,n)
    point=np.rint(center[:,None,:]+verts).astype(int)
    data=pigment(np.stack((rng.uniform(66.,230.,count),26.+rock*190.,
                           np.minimum(236.,rng.uniform(75.,109.,count)+radii*21.)),axis=1))
    for c,q,color in zip(np.rint(center).astype(int).tolist(),point.tolist(),data.tolist()):
        x,y=c
        for px,py in tile_polygons(x,y,20):
            draw.polygon([(u+px-x,v+py-y) for u,v in q],fill=tuple(color))
            draw.polygon([(q[k][0]+px-x,q[k][1]+py-y) for k in range(5)],
                         fill=(int(color[0]*.91),color[1],int(color[2]*.72)))
    return np.array(canvas.crop((PAD,PAD,n+PAD,n+PAD)).resize((SIZE,SIZE),Image.Resampling.BOX),dtype=np.float32)/255.


def cinder(rng):
    stone,flint,relief=np.moveaxis(chips(rng),2,0)
    base=field(rng,51.)
    chalk=field(rng,13.8)
    granules=field(rng,2.6)
    powder=field(rng,.75)
    x,y=np.meshgrid(np.arange(SIZE,dtype=np.float32),np.arange(SIZE,dtype=np.float32))
    # Shallow broken-up undulations, with integer periods over the two-metre tile.
    phase=2.*np.pi*(3.*x+27.*y)/SIZE+1.07*base+.43*chalk
    ripple=np.sin(phase)*ramp(-.9,1.4,field(rng,36.))
    dust=np.clip(.32+.083*base+.095*chalk+.059*granules+.035*powder,0.,1.)
    track=mix(rgb((125,63,45)),rgb((133,88,62)),dust)
    track=mix(track,rgb((135,115,93)),ramp(.20,.83,flint)*.87)
    track+=(1.8*base+2.5*chalk+3.3*granules+7.9*powder+2.4*ripple+31.*stone-7.2)[...,None]
    rough=np.clip(.867+.021*powder+.028*dust-.093*relief-.06*flint+.009*granules,.66,.97)
    height=1.45*base+.71*chalk+.21*granules+.185*powder+.63*ripple+1.18*relief
    return track,rough,smooth(height,.59)


def synthesize():
    return {'Grass':turf(np.random.default_rng(352324)),
            'Track':cinder(np.random.default_rng(357657))}


def files(kind):
    key='Pitch'+kind
    return key+'Base.png',key+'Normal.png'


def write(folder,sources):
    folder.mkdir(parents=True,exist_ok=True)
    for key,source in sources.items():
        for name,buf in zip(files(key),encode(*source)):
            Image.fromarray(buf).save(folder/name,compress_level=7)


def review(folder):
    # Two 4x repeated tiles above, 1:1 details below. Simulated oblique
    # illumination to inspect the folds and aggregate in tangent space.
    im=Image.new('RGB',(1024,1024))
    for j,k in enumerate(('Grass','Track')):
        b,n=(np.asarray(Image.open(folder/key),dtype=np.float32) for key in files(k))
        xyz=n[:,:,:3]/127.5-1.
        light=np.clip((xyz*[-.79,-.32,.52]).sum(2),0.,1.)
        shade=(.39+1.16*light[...,None])**.46
        patch=Image.fromarray(pigment(b[:,:,:3]*shade))
        repeat=patch.resize((128,128),Image.Resampling.LANCZOS)
        for x in range(4):
            for y in range(4):im.paste(repeat,(512*j+x*128,y*128))
        im.paste(Image.fromarray(np.roll(np.array(patch),(256,256),(0,1))[:512,:512]),(512*j,512))
    im.save(folder/'PitchMaps.jpg',quality=95,subsampling=0)


def require(condition,label):
    if not condition:raise ValueError(label)


def check(folder,sources):
    # A second rasterization displaced by 137 x 253 texels makes both original
    # seams interior to the new image. All supersampled marks must agree.
    for draw,seed in ((leaves,352324),(chips,357657)):
        a=draw(np.random.default_rng(seed))
        b=draw(np.random.default_rng(seed),(137,253))
        require(np.array_equal(a,np.roll(b,(-253,-137),(0,1))),draw.__name__+' boundary')
    for kind,source in sources.items():
        base,detail=encode(*source)
        for name,data in zip(files(kind),(base,detail)):
            with Image.open(folder/name) as image:
                require(image.size==(1024,1024) and image.mode==('RGB' if data is detail else 'RGBA'),name)
                require(np.array_equal(np.asarray(image),data),name+' regeneration')
            rgb8=data.astype(np.float32)
            ratios=[]
            for axis in (0,1):
                delta=np.abs(rgb8-np.roll(rgb8,1,axis=axis))
                ratio=np.take(delta,0,axis=axis).mean(0)/delta.mean((0,1))
                require(np.all((ratio>.75)&(ratio<1.25)),name+' seam contrast')
                ratios.extend(ratio.tolist())
            print(name,sha256((folder/name).read_bytes()).hexdigest(),
                  'seam ratios',round(min(ratios),4),round(max(ratios),4))
        n=detail.astype(np.float32)/127.5-1.
        require(np.abs(np.linalg.norm(n,axis=2)-1.).max()<.007,kind+' normals')
        z=np.sqrt(np.maximum(0.,1.-np.sum(n[:,:,:2]**2,axis=2)))
        require(z.min()>.45 and np.abs(z-n[:,:,2]).max()<.015,kind+' two-channel reconstruction')
        # Green and red point downhill along the V and U texture directions.
        height=source[2]
        dx=np.roll(height,-1,axis=1)-np.roll(height,1,axis=1)
        dy=np.roll(height,-1,axis=0)-np.roll(height,1,axis=0)
        require((dx*n[:,:,0]).max()<=1e-6 and (dy*n[:,:,1]).max()<=1e-6,kind+' DirectX sign')
        albedo=base[:,:,:3].astype(float)
        rough=base[:,:,3].astype(float)/255.
        require(.74<rough.mean()<.89 and .015<rough.std()<.09,kind+' roughness')
        require(np.all((albedo.std((0,1))>8.)&(albedo.std((0,1))<26.)),kind+' contrast')
        print(kind,'RGB',np.round(albedo.mean((0,1)),2),'roughness',round(rough.mean(),5),
              'minimum Z',round(float(z.min()),4))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--out',type=Path,default=Path('Saved/PitchMaps'))
    cli.add_argument('--check',action='store_true',help='Verify a published set without writing')
    args=cli.parse_args()
    maps=synthesize()
    if not args.check:
        write(args.out,maps)
        review(args.out)
    check(args.out,maps)
