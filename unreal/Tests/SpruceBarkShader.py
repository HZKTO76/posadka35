"""DXC and CPU reference for MI_61. From unreal/ after check_spruce.py:
python -B Tests/SpruceBarkShader.py /path/to/dxc Saved/SpruceBark
Uses the two source PNGs, linear bilinear wrap, mip 0, no BC compression.
Checks three placements, no GPU, screen-space visibility or UE material compilation.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

import numpy as np
from PIL import Image

from NorthPlants import DATA, catalog, check, read, write

LUMA = np.array([.2126,.7152,.0722])
REFERENCE = '88857e474ba64a2f816e5c61def57f0cfd9c6e8138ae9e2d5505b8ee0ccf8a37'


def compile_shader(dxc,out,code):
    body = """
    #define Texture2DSample(T,S,U) T.Sample(S,U)
    Texture2D BaseMap, NormalMap;
    SamplerState BaseMapSampler, NormalMapSampler;
    float4 Finish(float2 UV0,float4 Pigment,float3 WorldCM,float Wetness,
                  float SourceRough,out float3 BarkNormal) {
    """ + code + """
    }
    float4 main(float2 uv : TEXCOORD0, float4 pigment : COLOR0, float3 world : TEXCOORD1,
                float2 rain : TEXCOORD2, out float3 n : SV_Target1) : SV_Target0 {
        return Finish(uv,pigment,world,rain.x,rain.y,n);
    }
    """
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        src,binfile = Path(tmp)/'Bark.hlsl',Path(tmp)/'Bark.dxil'
        src.write_text(body,encoding='utf-8')
        for profile in ('ps_6_0','ps_6_6'):
            subprocess.run([dxc,'-T',profile,'-E','main','-WX','-HV','2021','-O3',
                            '-Fo',binfile,src],check=True)
            print('DXC',profile,binfile.stat().st_size,'bytes')
    check(hashlib.sha256(''.join(code.split()).encode()).hexdigest()==REFERENCE,
          'update numerical reference after HLSL change')


def assets():
    mat = json.loads((DATA/'materials.json').read_bytes())[61]
    check((mat['base'],mat['normal'])==('t_f8b2747c01b16176','n_f990e59c0fb382dc'),'MI_61 maps')
    def png(key):
        with Image.open(DATA/'textures'/(mat[key]+'.png')) as file:
            tex = np.asarray(file)/255.
        check(tex.shape==(512,256,4) and tex[:,:,3].min()==1.,key)
        return tex
    rgb = png('base')[:,:,:3]
    linear = np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    slope = png('normal')[:,:,:2]*2.-1.
    slope[:,:,1] *= -1.  # flip_green_channel at import, RG as in BC5
    return np.dstack([linear,slope]),mat['roughness']


def sample(tex,uv):
    size = np.array(tex.shape[1::-1])
    q = uv*size-.5
    ij = np.floor(q).astype(int)
    x,y = (ij%size).T
    u,v = ((ij+1)%size).T
    a,b = (q-ij).T[:,:,None]
    return (1.-b)*((1.-a)*tex[y,x]+a*tex[y,u])+b*((1.-a)*tex[v,x]+a*tex[v,u])


def smooth(a,b,x):
    t = np.clip((x-a)/(b-a),0.,1.)
    return t*t*(3.-2.*t)


def ridge(p):
    phase = (p[:,:3]@np.array([[.0067,-.013],[.0091,.0042],[.0031,.016]]))%1.
    return smooth(0.,1.,4.*phase*(1.-phase))


def coords(p):
    u,v,w = p[:,3],p[:,4],p[:,8]
    stem = w>=.90
    first = np.column_stack([np.where(stem,1.5*u,.16+u*w),v])
    second = np.column_stack([.16+(u-1.)*w,v])
    warp = (ridge(p[stem])-.5)*[.055,.028]
    first[stem] += warp
    second[stem] = p[stem,3:5]*[3.5,2.67]+[.37,.61]-warp
    return first,second


def finish(maps,p,wet):
    tex,rough = maps
    u,v,w = p[:,3],p[:,4],p[:,8]
    stem = w>=.90
    first,second = coords(p)
    a,b = sample(tex,first),sample(tex,second)
    mixed = a+smooth(.18,.82,u)[:,None]*(b-a)
    mixed[stem,:3] = (a[:,:3]*(.79+b[:,:3]))[stem]
    mixed[stem,3:] = (a[:,3:]+.48*b[:,3:])[stem]
    light = np.clip(mixed[:,:3]@LUMA,0.,1.)
    groove = 1.-smooth(.025,.18,light)
    field = ridge(p)@[.61,.39]
    moss = stem*smooth(.10,.97,v)*smooth(.39,.98,field+.24*groove-.42*light)
    rain = np.clip(wet,0.,1.)*np.clip(.69+.17*field+.14*groove,0.,1.)
    shade = [.90,.88,.89]+field[:,None]*[.18,.15,.05]
    base = mixed[:,:3]*p[:,5:8]*shade*(1.-moss[:,None]*[.39,.12,.56])
    base *= ((1.-.11*groove)*(1.-.29*rain))[:,None]
    r = np.clip(rough-.10+.08*groove+.06*moss-.28*rain,.42,.96)
    xy = mixed[:,3:]*(1.-.10*rain[:,None])
    n = np.column_stack([xy,np.sqrt(np.maximum(.08,1.-(xy*xy).sum(1)))])
    n /= np.linalg.norm(n,axis=1)[:,None]
    return np.column_stack([np.clip(base,0.,1.),r,n,moss])


def trees(folder):
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    with Path('Docs/Handoff/Kharovsk/Canopy/Trees.csv').open(encoding='utf-8') as f:
        moved = {(r['tree'],int(r['instance'])):np.array([float(r['root_'+k]) for k in 'xyz'])*100.
                 for r in csv.DictReader(f) if r['after']=='1'}
    for tile,name,i,_,x,y,z,yaw,scale in catalog(world):
        if tile!='detail_96' or (name,i) not in {('nature_8',59),('nature_9',96),('nature_10',65)}:
            continue
        root = moved.get((name,i),np.array([x,y,z]))
        c,s = np.cos(np.deg2rad(yaw)),np.sin(np.deg2rad(yaw))
        rot = scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        (_,vb,ib), = [part for part in read(folder/'Near'/(name+'.p35')) if part[0]==61]
        vertices = np.frombuffer(vb,'<f4').reshape(-1,9)
        rgba = np.frombuffer(vb,'u1').reshape(-1,36)[:,32:]/255.
        p = np.column_stack([vertices[:,:3]@rot+root,vertices[:,6:8],rgba])
        yield name,p,np.frombuffer(ib,'<u4').reshape(-1,3),vertices[:,2]


def seams(maps,name,p):
    # Paired U=0 and last-U vertices are the very same physical positions.
    for trunk,turn in ((True,2.),(False,1.)):
        section = p[(p[:,8]>=.90)==trunk]
        a,b = section[section[:,3]==0.],section[section[:,3]==turn]
        check(len(a) and np.array_equal(a[:,:3],b[:,:3]),'unmatched seam')
        for wet in (0.,.5,1.):
            delta = abs(finish(maps,a,wet)-finish(maps,b,wet)).max()
            check(delta<1.e-9,('open seam',name,turn,wet,delta))
        print('Closed seams',name,'stem' if trunk else 'limb',len(a))


def profile(p,z,h):
    # Interpolate the actual two triangles of each near-LOD stem quad.
    # 168 samples per turn = 6 samples per facet. Heights in unscaled cm.
    heights = z[:435:29]
    check(len(heights)==15 and np.all(np.diff(heights)>0.),'review stem topology')
    x,y = np.meshgrid((np.arange(168)+.5)/6.,h)
    i,j = x.astype(int),np.searchsorted(heights,y)-1
    t = x-i
    s = (y-heights[j])/(heights[j+1]-heights[j])
    w = np.maximum(0.,t+s-1.)
    k = j*29+i
    value = (1.-s-t+w)[:,:,None]*p[k]+(s-w)[:,:,None]*p[k+29]
    value += (t-w)[:,:,None]*p[k+1]+w[:,:,None]*p[k+30]
    return value.reshape(-1,9)


def repeats(maps,name,p,z):
    # Compare original MI61 UV0 texture and shader under identical angles/heights.
    # Correlation is measured on the signal in tangent space, not rendered frames.
    heights = np.arange(5.5,75.)
    q = profile(p,z,np.r_[heights,heights+90.])
    raw = sample(maps[0],q[:,3:5])
    new = finish(maps,q,0.)
    def rho(x,y):
        return np.corrcoef(x.ravel(),y.ravel())[0,1]
    for key,channels in (('luma',(raw[:,:3]@LUMA,new[:,:3]@LUMA)),
                         ('normal_xy',(raw[:,3:5],new[:,4:6]))):
        values = []
        for signal in channels:
            a,b = np.split(signal.reshape(2*len(heights),168,-1),2)
            values.append([rho(a,b),rho(a,np.roll(a,84,1)),rho(a,np.roll(a,56,1))])
        print('Correlation',name,key,'90cm,180deg,120deg',np.round(values[1],4))
        check(min(values[0][:2])>.999 and max(np.abs(values[1]))<.90,'pattern repetition')
        yield [name,key,*values[0],*values[1]]


def probe(maps,name,p,f,z):
    stem = p[f[:,0],8]>=.90
    check(np.ptp(p[f,8],1).max()==0. and np.all(p[f[stem],8]==1.),'unexpected alpha')
    check(p[f[~stem],8].min()>0. and p[f[~stem],8].max()<=.76,'branch width')
    q = p[f].mean(1)
    h = z[f].mean(1)
    a,b,c = f.T
    area2 = np.linalg.norm(np.cross(p[b,:3]-p[a,:3],p[c,:3]-p[a,:3]),axis=1)
    check(area2.min()>0.,'zero-area triangle')
    # Geometric mean, texels per metre. Vertex UV area estimates only.
    densities = []
    for uv in coords(p):
        x,y = (uv[b]-uv[a]).T
        u,v = (uv[c]-uv[a]).T
        densities.append(100.*np.sqrt(abs(x*v-y*u)*256.*512./area2))
    states = np.array([finish(maps,q,wet) for wet in (0.,.5,1.)])
    check(np.array_equal(finish(maps,q,-.1),states[0]) and
          np.array_equal(finish(maps,q,1.1),states[2]),'wetness saturation')
    n = states[:,:,4:7]
    check(np.isfinite(states).all() and np.max(abs(np.linalg.norm(n,axis=2)-1.))<1.e-10
          and n[:,:,2].min()>0.,'invalid tangent normals')
    check(np.max(np.diff(states[:,:,:4],axis=0))<=0. and np.min(np.diff(n[:,:,2],axis=0))>=-1.e-10,
          'wet response')
    check(states[:,:,:4].min()>=0. and states[:,:,:4].max()<=1.
          and states[:,:,3].min()>=.42 and states[:,:,3].max()<=.96,'out of range')
    zones = {'foot':stem&(h>=0.)&(h<=44.),'transition':stem&(h>44.)&(h<81.),
             'stem':stem&(h>=81.)&(h<z.max()),'limb':~stem}
    for key,mask in zones.items():
        weight = area2[mask]
        def avg(x):
            return np.average(x,weights=weight)
        for wet,data in zip((0.,.5,1.),states[:,mask]):
            rgb,r,nz,m = data[:,:3],data[:,3],data[:,6],data[:,7]
            check((m.max()==0.)==(key in ('stem','limb')),'moss beyond foot')
            angles = np.rad2deg(np.arccos(nz))
            yield [name,key,wet,len(data),weight.sum()/20000.,*[avg(d[mask]) for d in densities],
                   avg(rgb@LUMA),r.min(),avg(r),r.max(),avg(angles),angles.max(),avg(m)]


def mip_seams(folder,output):
    """Check shared stem samples and wrap edges at all LODs, no BC encoding."""
    tex,rough = assets()
    mips = [(tex,rough)]
    while max(tex.shape[:2])>1:
        h,w,c = tex.shape
        tex = tex.reshape(max(1,h//2),min(2,h),max(1,w//2),min(2,w),c).mean((1,3))
        mips.append((tex,rough))
    stats = []
    for name,base,_,_ in trees(folder):
        def unpack(lod):
            (_,vb,ib), = [part for part in read(folder/lod/(name+'.p35')) if part[0]==61]
            v = np.frombuffer(vb,'<f4').reshape(-1,9)
            rgba = np.frombuffer(vb,'u1').reshape(-1,36)[:,32:]/255.
            p = np.column_stack([v[:,:3],v[:,6:8],rgba])
            f = np.frombuffer(ib,'<u4').reshape(-1,3)
            check(np.ptp(p[f,8],1).max()==0.,'alpha')
            return p
        src = unpack('Near')
        pose = np.linalg.lstsq(np.column_stack((src[:,:3],np.ones(len(src)))),base[:,:3],rcond=None)[0]
        reference = {tuple(v[:5]):i for i,v in enumerate(src) if v[-1]==1.}
        for lod in ('Near','Mid','Far'):
            p = unpack(lod)
            shared = [(i,reference[tuple(v[:5])]) for i,v in enumerate(p) if tuple(v[:5]) in reference]
            m,n = np.array(shared).T
            p[:,:3] = np.column_stack((p[:,:3],np.ones(len(p))))@pose
            check(abs(p[m]-base[n]).max()<1.e-7,'shared vertex data')
            a = p[p[:,3]==0.]
            b = p[p[:,3]==np.where(p[:,8]==1.,2.,1.)]
            check(len(a) and np.array_equal(a[:,:3],b[:,:3]),'unmatched seam')
            seam,common = 0.,0.
            for level,maps in enumerate(mips):
                for wet in (0.,.5,1.):
                    out = finish(maps,p,wet)
                    check(abs(np.linalg.norm(out[:,4:7],axis=1)-1.).max()<1.e-10,'length')
                    seam = max(seam,abs(finish(maps,a,wet)-finish(maps,b,wet)).max())
                    common = max(common,abs(out[m]-finish(maps,base[n],wet)).max())
            check(seam<1.e-8 and common<1.e-7,(name,lod,seam,common))
            row = [name,lod,len(a),len(m),len(mips),seam,common]
            stats.append(row)
            print(row)
    write(output/'LODSeams.csv','tree lod pairs shared_stem mips max_delta_seam max_delta_shared',stats)


def main():
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument('dxc',nargs='?',default='dxc')
    arg.add_argument('folder',nargs='?',type=Path,default=Path('Saved/SpruceBark'))
    arg.add_argument('--out',type=Path)
    arg.add_argument('--source',type=Path,default=Path('Content/Python/make_materials.py'))
    opt = arg.parse_args()
    out = opt.out or opt.folder
    out.mkdir(parents=True,exist_ok=True)
    with patch.dict(sys.modules,{'unreal':Mock()}):
        code = runpy.run_path(str(opt.source))['SPRUCE_BARK']
    compile_shader(opt.dxc,out,code)
    mip_seams(opt.folder,out)
    maps = assets()
    rows,patterns = [],[]
    for name,p,f,z in trees(opt.folder):
        seams(maps,name,p)
        rows.extend(probe(maps,name,p,f,z))
        patterns.extend(repeats(maps,name,p,z))
    check(len(rows)==36 and len(patterns)==6,'missing spruce')
    write(out/'BarkFinish.csv','tree zone wet triangles area_m2 first_px_m second_px_m '
          'mean_linear_luma min_rough mean_rough max_rough mean_tilt_deg max_tilt_deg mean_moss',rows)
    write(out/'BarkRepeat.csv','tree signal source_90cm source_180deg source_120deg '
          'shader_90cm shader_180deg shader_120deg',patterns)


if __name__=='__main__':
    main()
