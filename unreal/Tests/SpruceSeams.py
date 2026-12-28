"""Check spruce P35M positions, seam phases and model-space bark scale.
From unreal/: python3 -B Tests/SpruceSeams.py --after Saved/SpruceBark --out Saved/BarkChecks
Optional --before supplies the original Near/Mid/Far exports for byte comparison.
NumPy and Pillow. No UE, BC compression, lighting or mip selection.
Stem scale in BarkScale.csv is nominal, before the material's small world-space warp.
Positions sample three actual game instances per model (minimum/median/maximum scale).
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import json
from pathlib import Path
import struct

import numpy as np
from PIL import Image

LEVELS = {'Near':(15,28,407),'Mid':(9,16,55),'Far':(6,10,0)}
SPECIES = (8,9,10)
VERTEX = np.dtype([('p','<3f4'),('n','<3f4'),('uv','<2f4'),('c','4u1')])


def check(ok,why):
    if not ok:
        raise ValueError(why)


def load(path):
    data = path.read_bytes()
    check(struct.unpack_from('<4sII',data)==(b'P35M',1,2),'bad P35M header')
    off = 12
    parts = []
    for material in (61,62):
        mi,n,k = struct.unpack_from('<III',data,off)
        off += 12
        check(mi==material and n>=3 and k>=3 and k%3==0,'bad section')
        v = np.frombuffer(data,VERTEX,n,off)
        off += VERTEX.itemsize*n
        f = np.frombuffer(data,'<u4',k,off).reshape(-1,3)
        off += k*4
        check(f.max()<len(v) and all(np.isfinite(v[name]).all() for name in ('p','n','uv')),
              'invalid coordinates or index')
        parts.append((v,f))
    check(off==len(data),'trailing bytes')
    return parts


def textures(root):
    mat = json.loads((root/'materials.json').read_bytes())[61]
    check(mat['type']=='Surface' and mat['base']=='t_f8b2747c01b16176' and
          mat['normal']=='n_f990e59c0fb382dc','review MI61')
    def image(name):
        with Image.open(root/'textures'/(mat[name]+'.png')) as source:
            check(source.size==(256,512),'review bark sampling density')
            return np.array(source.convert('RGB'),float)/255.
    color = image('base')
    # sRGB decode before bilinear interpolation, unpack XY once with UE green flip.
    linear = np.where(color<=.04045,color/12.92,((color+.055)/1.055)**2.4)
    return np.dstack((linear,(image('normal')[:,:,:2]*2.-1.)*[1.,-1.]))


def lookup(tex,uv):
    # Wrapped texel centres, mip 0.
    h,w = tex.shape[:2]
    pos = uv*[w,h]-.5
    ij = np.floor(pos).astype(int)
    a,b = (pos-ij).T
    i,j = ij.T
    x,y = i%w,j%h
    u,v = (i+1)%w,(j+1)%h
    p = tex[y,x]*(1.-a[:,None])+tex[y,u]*a[:,None]
    q = tex[v,x]*(1.-a[:,None])+tex[v,u]*a[:,None]
    return p*(1.-b[:,None])+q*b[:,None]


def placements(data):
    world = json.loads((data/'runtime/world.json').read_bytes())
    roots = {}
    for model in SPECIES:
        a = [r for tile in world['tiles'] for group in tile['foliage']
             if group['mesh']==f'nature_{model}' for r in group['instances']]
        a.sort(key=lambda r:r[4])
        roots[model] = (a[0],a[len(a)//2],a[-1])
    return roots


def warp(points,root):
    x,y,z,yaw,scale = root
    c,s = np.cos(np.radians(yaw)),np.sin(np.radians(yaw))
    pos = points@np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])*scale+[x,y,z]
    phase = np.mod(pos@np.array([[.0067,-.013],[.0091,.0042],[.0031,.016]]),1.)
    ridge = 4.*phase*(1.-phase)
    return (ridge*ridge*(3.-2.*ridge)-.5)*[.055,.028]


def mapped(tex,uv,span,stem,shift):
    # Common world/pigment/weather factors on a closed ring are excluded.
    t,v = uv.T
    if stem:
        first = np.column_stack((1.5*t,v))+shift
        a = lookup(tex,first)
        b = lookup(tex,uv*[3.5,2.67]+[.37,.61]-shift)
        return np.column_stack((a[:,:3]*(.79+b[:,:3]),a[:,3:]+.48*b[:,3:]))
    a = lookup(tex,np.column_stack((.16+t*span,v)))
    b = lookup(tex,np.column_stack((.16+(t-1.)*span,v)))
    k = np.clip((t-.18)/.64,0.,1.)
    weight = (k*k*(3.-2.*k))[:,None]
    return (1.-weight)*a+weight*b


def delta(a,b):
    def normal(v):
        xy = v[:,3:]
        z = np.sqrt(np.maximum(.08,1.-np.sum(xy**2,axis=1)))
        n = np.column_stack((xy,z))
        return n/np.linalg.norm(n,axis=1)[:,None]
    # Unit-vector chord length is stable even for identical samples.
    angle = np.degrees(2.*np.arcsin(np.minimum(1.,.5*np.linalg.norm(normal(a)-normal(b),axis=1))))
    return abs(a[:,:3]-b[:,:3]).mean(1),angle


def geometry(new,old,level):
    (v,t),(leaves,index) = new
    rows,sides,count = LEVELS[level]
    trunk = rows*(sides+1)+1
    if old is not None:
        (base,f),(needle,idx) = old
        check(leaves.tobytes()==needle.tobytes() and index.tobytes()==idx.tobytes(),'needle section changed')
        check(base[:trunk].tobytes()==v[:trunk].tobytes() and t.tobytes()==f.tobytes(),'stem or indices changed')
        for before,after in [(base['p'],v['p']),(base['n'],v['n']),
                             (base['uv'][:,1],v['uv'][:,1]),(base['c'][:,:3],v['c'][:,:3])]:
            check(before.tobytes()==after.tobytes(),'geometry, normals, V or RGB changed')
        check(np.all(base['c'][:,3]==255),'unexpected original alpha')
    else:
        base = None
    p = v['p'].astype(float)
    uv = v['uv'].astype(float)
    alpha = v['c'][:,3]
    check(np.isfinite(uv).all() and np.isfinite(p).all() and
          abs(np.linalg.norm(v['n'],axis=1)-1.).max()<1.e-4,'invalid bark vertices')
    check(np.all(alpha[:trunk]==255),'bad stem selector')
    mask = uv[t]
    determinant = np.linalg.det(mask[:,1:]-mask[:,:1])
    check(abs(determinant).min()>1.e-10,'degenerate UV0')
    # Ring groups are contiguous in the refined export. V decreases along
    # a limb and returns to one only at the next root.
    changes = np.flatnonzero(np.diff(uv[trunk:,1])!=0.)+trunk+1
    cuts = np.r_[trunk,changes,len(v)]
    limbs = []
    for a,b in zip(cuts,cuts[1:]):
        if b<=a:
            continue
        if uv[a,1]==1.:
            limbs.append([])
        check(limbs and 4<=b-a<=9,'unrecognised ring')
        limbs[-1].append(np.arange(a,b))
    check(len(limbs)==count,'unexpected limb count')
    stem = np.arange(trunk-1).reshape(rows,sides+1)
    check(np.max(abs(uv[stem,0]-np.linspace(0.,2.,sides+1)))<1.e-6,'stem wrap')
    check(np.max(abs(uv[stem,1]-(1.-p[stem,2]/90.)))<2.e-6,'stem height')
    results = []
    # Seven low snags alternate with their prongs. The new five-ring
    # profile keeps a circular base and the same encoded wrap contract.
    for index,rings in enumerate(limbs):
        collar = level=='Near' and index in range(0,14,2)
        check((len(rings)==5 if collar else 2<=len(rings)<=4) and len(set(map(len,rings)))==1,
              'limb topology')
        rows = np.array(rings)
        first = p[rows[0,:-1]]
        radius = np.linalg.norm(first-first.mean(0),axis=1)
        check(np.ptp(radius)<.0002,'non-circular limb root')
        # Root radius comes from positions, independent of UV or alpha.
        span = min(.75,2.*np.pi*radius.mean()/62.)
        # P35M positions are float32. A reconstructed radius can cross a
        # half-code boundary by < 0.0001 even when the double was rounded correctly.
        expected = int(alpha[rows[0,0]])
        check(0<expected<=192 and abs(span*255.-expected)<=.5001 and
              np.all(alpha[rows]==expected),'wrong packed width')
        fraction = np.linspace(0.,1.,rows.shape[1])
        check(abs(uv[rows,0]-fraction).max()<1.e-6,'limb angle')
        axial = p[rows[:,:-1]].mean(1)
        travel = np.linalg.norm(np.diff(axial,axis=0),axis=1).cumsum()
        check(abs(uv[rows[1:],1]-(1.-travel[:,None]/73.)).max()<5.e-6,'limb V scale')
        if base is not None:
            original = base['uv'][rows,0].astype(float)
            check(abs(original-(.16+span*fraction)).max()<4.e-6,'old width reconstruction')
            # In the paired run measure quantisation against the original UV.
            span = float(original[0,-1]-original[0,0])
        results.append((rows,span,expected/255.))
    for grid in [stem]+[r[0] for r in results]:
        a,b = grid[:,0],grid[:,-1]
        check(np.array_equal(v['p'][a],v['p'][b]) and np.array_equal(v['n'][a],v['n'][b])
              and np.array_equal(v['c'][a],v['c'][b]),'open ring or pigment seam')
    return stem,results


def measure(tex,new,old,level,model,roots):
    stem,limbs = geometry(new,old,level)
    v,t = new[0]
    uv = v['uv'].astype(float)
    pos = v['p'].astype(float)
    width,details,seams = [],[],[]
    for row in stem:
        circumference = np.linalg.norm(np.diff(pos[row],axis=0),axis=1).sum()
        width.append([level,model,pos[row[0],2],circumference,circumference/2.,90.,
                      circumference/3.,90.,circumference/7.,90./2.67,10.*circumference/3./256.,900./512.])
    for k,(rings,original,packed) in enumerate(limbs):
        err = packed-original
        check(abs(err)<.5/255.+4.e-6,'quantisation')
        details.append([level,model,k,len(rings),len(rings[0])-1,original,packed,
                        err,err*256.,err*620.,packed/original-1.])
    for tag,groups in [('stem',[(stem,2.,1.)]),('limb',limbs)]:
        if not groups:
            continue
        ends = np.vstack([r[:,[0,-1]] for r,_,_ in groups])
        original = np.repeat([s for _,s,_ in groups],[len(r) for r,_,_ in groups])
        packed = np.repeat([a for _,_,a in groups],[len(r) for r,_,_ in groups])
        before = uv[ends].copy()
        if old is not None:
            before = old[0][0]['uv'][ends].astype(float)
        elif tag=='limb':
            before[:,:,0] = .16+original[:,None]*before[:,:,0]
        rgb0,ang0 = delta(lookup(tex,before[:,0]),lookup(tex,before[:,1]))
        rgb1,ang1 = np.zeros_like(rgb0),np.zeros_like(ang0)
        # World warp changes the stem maps only.
        for root in (roots if tag=='stem' else roots[:1]):
            diff = delta(*(mapped(tex,uv[idx],packed,tag=='stem',warp(pos[idx],root)) for idx in ends.T))
            rgb1 = np.maximum(rgb1,diff[0])
            ang1 = np.maximum(ang1,diff[1])
        check(max(rgb1)<1.e-9 and max(ang1)<1.e-7,'mapped seam')
        seams.append([level,model,tag,len(ends),*np.quantile(rgb0,[.5,.95,1.]),
                      *np.quantile(ang0,[.5,.95,1.]),max(rgb1),max(ang1)])
        if tag=='limb':
            check(np.median(ang0)>1.,'insensitive normal control')
    print(level,model,'bark triangles',len(t),'rings',sum(row[3] for row in seams),
          'closed',len(limbs),'limbs')
    return width,details,seams


def negative(layers,old):
    # Mutations only affect private arrays, no input files are written.
    (v,t),leaf = layers
    first = (LEVELS['Near'][1]+1)*LEVELS['Near'][0]+1
    cases = [('c',(0,3),200),('c',(first,3),255),('uv',(first,0),.2),
             ('uv',(0,0),.1),('uv',(first,1),.7),('p',(first,0),100.),
             ('n',(first,0),-4.),('c',(first,1),0)]
    for name,index,value in cases:
        bad = v.copy()
        bad[name][index] = value
        try:
            geometry([(bad,t),leaf],old,'Near')
        except ValueError:
            continue
        raise ValueError('mutation accepted '+name+str(index))
    print(len(cases),'invalid variants rejected')


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--before',type=Path)
    cli.add_argument('--after',type=Path,required=True)
    cli.add_argument('--out',type=Path,default=Path('Saved/BarkChecks'))
    cli.add_argument('--data',type=Path,default=Path('Content/PosadkaData'))
    opt = cli.parse_args()
    opt.out.mkdir(exist_ok=True,parents=True)
    tex = textures(opt.data)
    roots = placements(opt.data)
    width,details,seams = [],[],[]
    for level in LEVELS:
        for model in SPECIES:
            name = Path(level)/f'nature_{model}.p35'
            new = load(opt.after/name)
            old = load(opt.before/name) if opt.before else None
            if level=='Near' and model==8:
                negative(new,old)
            a,b,c = measure(tex,new,old,level,model,roots[model])
            width.extend(a)
            details.extend(b)
            seams.extend(c)
    outputs = [('BarkScale','level model z_cm perimeter_cm old_u_cm old_v_cm new_u_cm new_v_cm '
                           'detail_u_cm detail_v_cm new_mm_per_texel_u new_mm_per_texel_v',width),
               ('BarkWidth','level model branch rings sides old_span packed_span error_uv error_texels '
                            'error_equivalent_mm error_relative',details),
               ('BarkSeams','level model type samples rgb_median rgb_p95 rgb_max angle_median_deg '
                            'angle_p95_deg angle_max_deg new_rgb_max new_angle_max_deg',seams)]
    for file,header,rows in outputs:
        with (opt.out/(file+'.csv')).open('w',encoding='utf-8',newline='') as stream:
            out = csv.writer(stream,lineterminator='\n')
            out.writerow(header.split())
            out.writerows(rows)
    print('old UV', 'measured' if opt.before else 'estimated from ring radii')
    print('limbs',len(details),'max width quantisation error in texels',max(abs(r[8]) for r in details))
    print('stem and limb rings',sum(r[3] for r in seams),'worst colour / tangent-space angle difference',
          max(r[-2] for r in seams),max(r[-1] for r in seams))


if __name__=='__main__':
    main()
