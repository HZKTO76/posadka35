"""Original, fully procedural MI_Fence sheets. No image or scan input.
Run from unreal/ with Python 3.11, NumPy, SciPy and Pillow.
U repeats after 5.20 m. Clamp V from cap (0) to the bottom cut (1).
Base stores sRGB pigment + linear roughness. Normal uses +Y before UE import.
"""
import argparse
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter, map_coordinates
from scipy.spatial import cKDTree


W,H = 2048,1024
DX,DY = 5200./W,2040./H
# Mean linear RGB of the existing MI_79 pigment. Rib profile is geometry.
REFERENCE = (.47994,.48492,.49679)


def ramp(a,b,x):
    s = np.clip((x-a)/(b-a),0.,1.)
    return s*s*(3.-2.*s)


def smooth(a,r):
    return gaussian_filter(a,(r/DY,r/DX),mode=('reflect','wrap'))


def scratches(rng):
    # Hairlines retain only their area coverage in a 2.54 x 1.99 mm footprint.
    scale = 4
    canvas = Image.new('L',(W*scale,H*scale))
    draw = ImageDraw.Draw(canvas)
    for j in range(120):
        x = rng.uniform(0.,5200.)
        y = rng.uniform(30.,1980.)
        angle = rng.uniform(-.68,.68)+(np.pi*.5 if rng.random()<.28 else 0.)
        length = rng.uniform(15.,95.) if j>8 else rng.uniform(130.,350.)
        a = np.array([np.cos(angle),np.sin(angle)])
        b = np.array([-a[1],a[0]])
        count = 1 if j>22 else rng.integers(2,5)
        for i in range(count):
            along = np.linspace(-.5,.5,15)
            p = (np.array([x,y])+a*(along[:,None]+rng.normal(0.,.08))*length*rng.uniform(.70,1.15)
                 +b*(rng.normal(0.,.45,(15,1))+i*3.9+along[:,None]**2*length*.10))
            for offset in (-5200.,0.,5200.):
                if (p[:,0]+offset).min()>5203. or (p[:,0]+offset).max()<-3.:
                    continue
                q = np.rint((p+[offset,0.])*scale/[DX,DY]).astype(int)
                density = rng.uniform(.35,1.)
                for n in range(len(q)-1):
                    strength = density*(.4+.6*np.sin(np.pi*(n+.5)/14.))*rng.uniform(.68,1.)
                    draw.line([tuple(q[n]),tuple(q[n+1])],fill=round(255*strength),width=2 if j%4 else 3)
    return np.asarray(canvas.resize((W,H),Image.Resampling.BOX),dtype=np.float32)/255.


def synthesize():
    rng = np.random.default_rng(3579)
    x = np.arange(W,dtype=np.float32)[None,:]+.5
    y = np.arange(H,dtype=np.float32)[:,None]+.5
    depth = 2040.-y*DY
    v = y/H
    def noise(dx,dy=None,warp=0.):
        cols,rows = max(3,round(5200./dx)),max(2,round(2040./(dy or dx)))
        seed = rng.standard_normal((rows+6,cols)).astype(np.float32)
        p = np.broadcast_arrays(y*(rows/H)+3.,(x+warp/DX)*(cols/W))
        u = map_coordinates(seed,np.asarray(p),order=3,mode='grid-wrap')
        return (u-u.mean())/u.std()
    # Cold-rolled steel undulates slightly between structural creases.
    cloud = .67*noise(600.,490.)+.39*noise(210.)+.27*noise(81.)
    wax = .58*noise(96.,247.)+.39*noise(37.,66.)+.19*noise(18.)+.20*noise(9.)
    grain = rng.standard_normal((H,W)).astype(np.float32)
    # Non-repeating zinc crystal boundaries under a weathered coating.
    sites = rng.uniform([0.,0.],[5200.,2040.],(128000,2))
    regions = cKDTree(sites,boxsize=[5200.,65536.])
    sx,sy = np.broadcast_arrays((x*DX+noise(21.)*.91)%5200.,(y*DY+noise(18.)*.88)%65536.)
    _,index = regions.query(np.column_stack((sx.ravel().astype(float)%5200.,sy.ravel().astype(float)%65536.)))
    flake = smooth(rng.standard_normal(len(sites)).astype(np.float32)[index.reshape(H,W)],1.02)
    # Gravity runs and water deposits. Meandering in mm, no corrugation pattern.
    meander = noise(73.,245.)*1.7+noise(28.,52.)*.44
    runs = (.72*noise(26.,520.,meander)+.48*noise(7.,345.,meander)+.30*noise(11.,121.,meander))
    wash = ramp(.24,2.3,runs+noise(62.,181.)*.27)
    pale = ramp(.46,2.1,-runs+.33*cloud)
    drips = ramp(.80,2.15,noise(4.6,170.,meander)+noise(16.,282.)*.40)
    cap = np.exp(-y*DY/112.)*(.33+.67*wash)
    # Splashback, fine aggregate and irregular iron exposure at the cut.
    fleck = noise(5.)*.60+grain*.52
    tide = noise(68.,190.)*.39+noise(29.,33.)*.23+fleck*.23
    dirt = np.exp(-depth/143.)*np.clip(.83+tide,0.,1.62)
    spit = ramp(1.1,1.94,fleck+tide*.52)*np.exp(-depth/192.)
    hot = noise(28.,175.)
    line = np.exp(-depth/9.)
    edge = (noise(37.,53.)*.66+noise(14.)*.62+fleck*.41+hot*.29+
            line*1.03+np.exp(-depth/85.)*.54)
    rust = ramp(1.12,2.34,edge)*ramp(195.,40.,depth)
    stain = smooth(rust,5.4)
    oxide = ramp(.09,.71,rust+.12*stain)
    # Small chips, scuffs and exposed galvanic undercoat. The central belt
    # remains neutral for the rails. Screws and washers use their own branch.
    score = scratches(rng)
    nick = ramp(2.21,3.08,fleck+.37*grain)*(.11+.89*ramp(.64,.95,v))
    bare = np.clip(score*1.32+nick,0.,1.)
    pigment = (1.+cloud*.035+wax*.038+.020*flake+.018*grain-.105*wash+.055*pale
                -.069*drips-.13*cap-.25*dirt-.27*spit-.28*stain)
    tint = noise(331.,266.)*.007+noise(69.,89.)*.003
    colors = []
    for i,ref in enumerate(REFERENCE):
        tone = ref*pigment+(1-i)*(tint+.031*dirt+.035*stain)
        tone += bare*((.58,.61,.63)[i]+.063*flake-tone)
        tone += oxide*((.212,.072,.023)[i]*(.96+.14*fleck)-tone)
        tone += ref-tone.mean(dtype=float)
        colors.append(np.clip(tone,.015,.88))
    albedo = np.stack(colors,axis=2)
    rough = (.449+.016*cloud+.019*wax+.026*flake+.016*grain+.062*wash+.035*drips
             +.071*cap+.13*dirt+.17*spit+.15*stain-.116*bare)
    rough += oxide*(.849+.05*fleck-rough)
    rough = np.clip(rough,.26,.96)
    # Elevations and gradients in millimetres. V points downwards in the PNG.
    # This is residual microgeometry, without a second geometric rib profile.
    height = (noise(133.,294.)*.51+noise(42.,122.)*.128+flake*.052+noise(4.2)*.047+
              smooth(grain,.85)*.036+.02*wash+.072*spit+.22*rust-.28*bare)
    dx = (np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))/(2.*DX)
    dy = np.gradient(height,DY,axis=0)
    normal = np.stack((-dx,dy,np.ones_like(dx)),axis=2)
    normal /= np.linalg.norm(normal,axis=2,keepdims=True)
    srgb = 1.055*np.power(albedo,1./2.4)-.055
    base = np.dstack((srgb,rough))
    print('pigment linear',np.round(albedo.mean((0,1),dtype=float),6),
          'rust >0.5 percent',round(float(100.*(oxide>.5).mean()),4),
          'scratches >0.1 percent',round(float(100.*(score>.1).mean()),4))
    def packed(z):
        return np.rint(np.clip(z,0.,1.)*255.).astype(np.uint8)
    return packed(base),packed(.5+.5*normal)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out',type=Path,default=Path('Saved/FenceMetal'))
    args = parser.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    base,normal = synthesize()
    for name,data in [('FenceBase',base),('FenceNormal',normal)]:
        path = args.out/(name+'.png')
        Image.fromarray(data).save(path,compress_level=9)
        print(path,path.stat().st_size)


if __name__=='__main__':
    main()
