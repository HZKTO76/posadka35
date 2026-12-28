"""MI62 alpha experiment on the CPU, not an Unreal render or BC7 implementation.
From unreal/: python3 -B Tests/SpruceMip.py Saved/SpruceMip/Checks
Needs NumPy, Pillow and DejaVu Sans. Does not change project data.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import numpy as np
from PIL import Image

THRESHOLD = .33
LABELS = ('SourceOnly','Box','Coverage')
SIZES = (256,128,64,32,16,8)
RATES = (30,60,120)
SPEEDS = (5,17,41)
N = 32
Y_PHASES = 8
FOCAL = 1280.  # 2560 x 1440, horizontal FOV 90 degrees.
CARD_HEIGHT = 2.  # Representative vertical card in metres, viewed head-on.


def check(condition,message):
    if not condition:
        raise ValueError(message)


def read_alpha(data):
    rows = json.loads((data/'materials.json').read_bytes())
    row = rows[62]
    check(row['type']=='Cutout' and row['opacity']==1. and row['base']=='t_c632fa37092a67be'
          and not row.get('canopy') and not row.get('normal'),'review MI62 source')
    path = data/'textures'/(row['base']+'.png')
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    check(digest=='c632fa37092a67befab63fd2b7e26af3df4ca4cf6f66b4b561a1e5b862613e39','MI62 checksum')
    with Image.open(path) as image:
        check(image.size==(640,1024) and image.mode=='RGBA','MI62 dimensions')
        return np.array(image.getchannel('A'),float)/255.


def sample(a,x,y):
    # Bilinear sampling in continuous texel coordinates with clamped edges.
    x = np.clip(x,0.,a.shape[1]-1)
    y = np.clip(y,0.,a.shape[0]-1)
    i,j = x.astype(int),y.astype(int)
    u,v = np.minimum(i+1,a.shape[1]-1),np.minimum(j+1,a.shape[0]-1)
    p,q = x-i,y-j
    lo = a[j,i]+(a[j,u]-a[j,i])*p
    hi = a[v,i]+(a[v,u]-a[v,i])*p
    return lo+(hi-lo)*q


def stretch(a):
    # 640 x 1024 -> 1024 x 1024 in normalised UV space. No padding.
    x = (np.arange(1024)+.5)*a.shape[1]/1024.-.5
    return sample(a,x[None,:],np.arange(1024)[:,None])


def box(a):
    h,w = a.shape
    return a.reshape(h//2,2,w//2,2).mean(axis=(1,3))


def corrected(a,target):
    # CPU estimate only. Search a monotone multiplier in [0,4] and select
    # the closer of the two attainable coverages bracketing the target.
    # Always measure the error at 1 as well. Do not propagate corrected data.
    def loss(k):
        return abs(np.mean(a*k>=THRESHOLD)-target),abs(k-1.)
    lo,hi = 0.,4.
    for _ in range(24):
        mid = (lo+hi)/2
        if np.mean(a*mid>=THRESHOLD)<target:
            lo = mid
        else:
            hi = mid
    k = min((1.,lo,hi),key=loss)
    return np.clip(a*k,0.,1.),k


def pyramid(alpha):
    unchanged = np.mean(alpha>=THRESHOLD)
    natural = stretch(alpha)
    check(natural.shape==(1024,1024),'wrong target shape')
    target = np.mean(natural>=THRESHOLD)
    data = []
    raw,scaled = [],[]
    while True:
        new,k = corrected(natural,target)
        raw.append(natural)
        scaled.append(new)
        v0,v1 = [np.mean(a>=THRESHOLD) for a in (natural,new)]
        data.append([len(raw)-1,natural.shape[1],k,v0,v1,target,v0-target,v1-target])
        check(abs(v1-target)<=abs(v0-target)+1.e-12,'coverage adjustment worsened the error')
        if natural.shape[0]==1:
            break
        natural = box(natural)
    check(len(raw)==11 and data[0][2]==1.,'incomplete mip pyramid')
    check(abs(unchanged-target)<.01,'stretch changed coverage unexpectedly')
    print(f'MI62 640x1024 source alpha coverage {unchanged:.6%}, 1024x1024 {target:.6%}')
    return raw,scaled,data


def exact_integral(alpha):
    # A continuous summed area table of the original thresholded texels.
    return np.pad((alpha>=THRESHOLD).astype(float),((1,0),(1,0))).cumsum(0).cumsum(1)


def exact(integral,x,y,step):
    # Evaluate full pixel footprints. This integral, unlike point samples,
    # conserves projected coverage for every offset including border pixels.
    w,h = integral.shape[1]-1,integral.shape[0]-1
    sat = sample(integral,x*w,y*h)
    return np.diff(np.diff(sat,axis=-1),axis=-2)/(step*step)


def lookup(levels,lod,x,y):
    # Isotropic trilinear filtering. No anisotropic sampling or LOD bias.
    def at(i):
        a = levels[i]
        return sample(a,x*a.shape[1]-.5,y*a.shape[0]-.5)
    d = min(len(levels)-1,max(0.,lod))
    k = int(d)
    alpha = at(k)
    if d>k:
        alpha += (at(k+1)-alpha)*(d-k)
    return ((alpha>=THRESHOLD)&(x>=0.)&(y>=0.)&(x<1.)&(y<1.)).astype(np.float32)


def assess(source,raw,scaled):
    # Project a 1.25 x 2 m card. One pixel of translation is factored out
    # as a change of pixel index. Compare signed residuals of +/- 0.5 px
    # at 32 horizontal phases, with eight independent vertical offsets.
    integral = exact_integral(source)
    original_area = integral[-1,-1]
    rows = []
    plans = ((source,),raw,scaled)
    for h in SIZES:
        w = h*5//8
        area = w*h
        dist = FOCAL*CARD_HEIGHT/h
        lod = np.log2(max(1024./w,1024./h))
        starts = np.arange(N)+N//2
        shift = np.arange(-N,N,dtype=float)[:,None,None]/N
        x_edge = (np.arange(-1,w+2)[None,None,:]-shift)/w
        x = x_edge[:,:,:-1]+.5/w
        cases = {}
        for speed in SPEEDS:
            for hz in RATES:
                pixels = (speed/3.6)*FOCAL/(hz*dist)
                residual = pixels-round(pixels)
                offset = round(residual*N)
                cases[speed,hz] = pixels,offset
        stats = {}
        for j in range(Y_PHASES):
            y_edge = (np.arange(-1,h+2)[None,:,None]-(j+.5)/Y_PHASES+.5)/h
            y = y_edge[:,:-1,:]+.5/h
            ideal = exact(integral,x_edge,y_edge,1024./h).astype(np.float32)
            check(np.max(abs(ideal.sum(axis=(1,2))/area-original_area/source.size))<1.e-6,'integral drift')
            for label,levels in zip(LABELS,plans):
                covered = lookup(levels,lod,x,y)
                error = covered-ideal
                fraction = covered.sum(axis=(1,2),dtype=float)/area
                for (speed,hz),(pixels,offset) in cases.items():
                    other = starts+offset
                    # L1 change in sampling error per screen card pixel.
                    # Subtract the geometric change of the ideal footprint.
                    variation = abs(error[other]-error[starts]).sum(axis=(1,2),dtype=float)/area
                    pop = abs(fraction[other]-fraction[starts])
                    stats.setdefault((label,speed,hz),[]).append(
                        np.stack([fraction[starts],pop,variation],axis=1))
        for (label,speed,hz),chunks in stats.items():
            size,pop,variation = np.concatenate(chunks).T
            pixels,offset = cases[speed,hz]
            rows.append([label,dist,w,h,speed,hz,pixels,offset/N,lod if label!='SourceOnly' else 0.,
                         len(pop),size.mean(),size.std(),pop.mean(),np.quantile(pop,.95),
                         variation.mean(),np.quantile(variation,.95)])
    return rows


def summarize(rows):
    # Each view, speed and rate has equal weight. A moving full row at
    # 10 m therefore contributes no more to the mean than one at 320 m.
    result = []
    for height in (*SIZES,0):
        for label in LABELS:
            r = [row for row in rows if row[0]==label and (not height or row[3]==height)]
            means = np.asarray([row[10:] for row in r]).mean(0)
            result.append([label,r[0][1] if height else 'all',height,len(r),*means])
    for row in result[-3:]:
        print(f'{row[0]} cases {row[3]}, mean coverage {row[4]:.4%}, '
              f'mean area jump {row[6]:.4%}, mean sampling error change {row[8]:.4%}')
    for label in LABELS[1:]:
        a = np.asarray([row[10:] for row in rows if row[0]==LABELS[0]])
        b = np.asarray([row[10:] for row in rows if row[0]==label])
        print(label,'smaller area jumps',np.sum(b[:,2]<a[:,2]),'smaller error changes',
              np.sum(b[:,4]<a[:,4]),'of',len(a))
    return result


def save(path,headers,rows):
    with path.open('w',encoding='utf-8',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(headers.split())
        writer.writerows(rows)


def validate(mips,rows):
    # Numerical controls and a regression check on the data already in the project.
    # The final 1x1 texel cannot represent partial binary coverage.
    sample_values = np.array([[0.,1.],[0.,1.]])
    check(np.allclose(sample(sample_values,np.array([-.1,.5,1.1]),.5*np.ones(3)),[0.,.5,1.]),
          'bilinear or clamp')
    check(box(sample_values).item()==.5,'box filter')
    check(np.allclose(exact(exact_integral(sample_values),np.array([[.25,.75]]),
                            np.array([[.25],[.75]]),1.),[[.5]]),'fractional footprint')
    check(max(abs(level[-1]) for level in mips[:8])<.005,'mip 0..7 coverage')
    check(all(r[9]==N*Y_PHASES and np.isfinite(r[1:]).all() for r in rows),'invalid measurements')
    controls = {(r[1],r[4],r[5]):r for r in rows if r[0]=='SourceOnly'}
    tested = [r for r in rows if r[0]=='Coverage']
    check(len(controls)==len(tested)==len(SIZES)*len(SPEEDS)*len(RATES),'incomplete cases')
    worse = []
    for r in tested:
        key = r[1],r[4],r[5]
        base = controls[key]
        check(r[14]<base[14],'sampling error change at '+str(key))
        if r[12]>base[12]:
            worse.append(r[1])
    return worse


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out',type=Path)
    cli.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    cli.add_argument('--no-plot',action='store_true')
    opt = cli.parse_args()
    opt.out.mkdir(exist_ok=True,parents=True)
    source = read_alpha(opt.data)
    raw,scaled,mips = pyramid(source)
    rows = assess(source,raw,scaled)
    summary = summarize(rows)
    worse = validate(mips,rows)
    cols = 'coverage_mean coverage_std jump_mean jump_p95 error_change_mean error_change_p95'
    save(opt.out/'Levels.csv','mip edge scale box coverage target delta_box delta_coverage',mips)
    save(opt.out/'Motion.csv','mode distance_m w h kmh hz pixel_step residual_px lod phase_pairs '+cols,rows)
    save(opt.out/'Aggregate.csv','mode distance_m h cases '+cols,summary)
    check(len(rows)==3*len(SIZES)*len(RATES)*len(SPEEDS),'scenario count')
    if not opt.no_plot:
        from SpruceMipPlot import plot
        plot(opt.out/'Coverage.png',source,raw,scaled,mips,summary,worse)


if __name__=='__main__':
    main()
