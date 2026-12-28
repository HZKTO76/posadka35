"""DXC syntax check and independent NumPy reference for spruce materials on exported P35M vertices.
From unreal/ after check_spruce.py: python -B Tests/SpruceShader.py /path/to/dxc Saved/Spruce
No Editor, GPU, compressed mip sampling, temporal antialiasing or engine material compilation.
Map data © OpenStreetMap contributors, ODbL 1.0.
"""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

import numpy as np
from PIL import Image

from NorthPlants import DATA, catalog, check, read, write


def compile_shaders(dxc,out,wind,tint):
    vertex = """
    float3 Wind(float2 UV0, float3 WorldCM, float Seconds)
    {
    """ + wind + """
    }
    float4 main(float3 p : POSITION, float2 uv : TEXCOORD0, float t : TEXCOORD1) : SV_Position
    {
        return float4(p + Wind(uv,p,t),1.);
    }
    """
    pixel = """
    float4 Tint(float2 UV0, float3 Pigment, float Wetness, float SourceRough, float3 WorldCM)
    {
    """ + tint + """
    }
    float4 main(float3 p : TEXCOORD0, float2 uv : TEXCOORD1,
                float3 color : COLOR0, float2 wetRough : TEXCOORD2) : SV_Target
    {
        return Tint(uv,color,wetRough.x,wetRough.y,p);
    }
    """
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        src = Path(tmp)/'Spruce.hlsl'
        result = Path(tmp)/'Spruce.dxil'
        for kind,source in (('vs',vertex),('ps',pixel)):
            src.write_text(source,encoding='utf-8')
            for suffix in ('_6_0','_6_6'):
                subprocess.run([dxc,'-T',kind+suffix,'-E','main','-WX','-HV','2021','-O3',
                                '-Fo',result,src],check=True)
                print('DXC',kind+suffix,result.stat().st_size,'bytes')


def inputs(near,small=False):
    # Poses of the three distinct models around the restored road, after relocation.
    target = {('nature_8',59),('nature_9',96),('nature_10',65)}
    world = json.loads((DATA/'runtime/world.json').read_bytes())
    with Path('Docs/Handoff/Kharovsk/Canopy/Trees.csv').open(encoding='utf-8') as f:
        moved = {(r['tree'],int(r['instance'])):np.array([float(r['root_'+k]) for k in 'xyz'])*100.
                 for r in csv.DictReader(f) if r['after']=='1'}
    if small:
        trees = list(catalog(world))
        target = set()
        for name in ('nature_8','nature_9','nature_10'):
            item = min((v for v in trees if v[1]==name),key=lambda v:v[-1])
            target.add((item[0],item[1],item[2],item[4],item[5]))
            print('Small tree',item[:3],item[-1])
    samples,triangles = [],[]
    offset = 0
    for tile,name,i,_,x,y,z,yaw,scale in catalog(world):
        key = (tile,name,i,x,y) if small else (name,i)
        if key not in target or (not small and tile!='detail_96'):
            continue
        root = np.array([x,y,z])
        if tile=='detail_96':
            root = moved.get((name,i),root)
        c,s = math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
        rotation = scale*np.array([[c,s,0.],[-s,c,0.],[0.,0.,1.]])
        (_,vb,ib), = [part for part in read(near/(name+'.p35')) if part[0]==62]
        v = np.frombuffer(vb,'<f4').reshape(-1,9)
        rgb = np.frombuffer(vb,'u1').reshape(-1,36)[:,32:35]/255.
        samples.append(np.column_stack((v[:,:3]@rotation+root,v[:,6:8],rgb)))
        triangles.append(np.frombuffer(ib,'<u4').reshape(-1,3)+offset)
        offset += len(v)
    check(len(samples)==3,'missing spruce placement')
    x = np.vstack(samples)
    return x[:,:3],x[:,3:5],x[:,5:],np.vstack(triangles)


def wind(world,uv,t):
    p = world[:,:2]*.01
    gust = np.sin(p@[.68,-.32]-t*1.55)
    ripple = np.sin(p@[1.84,2.06]-t*3.75)
    tip = np.clip(1.-uv[:,1],0.,1.)
    flex = tip*tip*tip
    bend = flex*(1.75*gust+.42*ripple+.55)
    return np.column_stack((.86*bend,.47*bend,flex*ripple*.32-.012*bend*bend))


def tint(world,uv,pigment,wet,rough):
    field = np.column_stack((world[:,:2]@[.00046,-.00025],world[:,1:]@[.00037,.00062]))%1.
    warm = (field*(1.-field)*4.)@[.55,.45]
    tip = np.clip(1.-uv[:,1],0.,1.)
    color = [.87,.96,1.05]+warm[:,None]*np.array([.21,.10,-.13])
    rain = np.clip(wet,0.,1.)*(.62+.38*tip)
    albedo = pigment*color*((.92+.15*tip)*(1.-.18*rain))[:,None]
    return np.column_stack((albedo,np.clip(rough*.83-.31*rain-.06*tip,.38,.94)))


def finish(world,uv,color,faces,out):
    # Original PNG mip zero at triangle centres, nearest texel. Linear-space vertex tint.
    mat = json.loads((DATA/'materials.json').read_bytes())[62]
    image = np.asarray(Image.open(DATA/'textures'/(mat['base']+'.png')).convert('RGBA'))/255.
    q = uv[faces].mean(1)
    x,y = np.floor((q%1.)*image.shape[1::-1]).astype(int).T
    tex = image[y,x]
    keep = tex[:,3]*mat['opacity']>=.33
    rgb = tex[keep,:3]
    linear = np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    pigment = linear*color[faces].mean(1)[keep]
    p = world[faces].mean(1)[keep]
    data = [tint(p,q[keep],pigment,w,mat['roughness']) for w in (-.1,0.,.5,1.,1.1)]
    check(keep.any() and np.array_equal(data[0],data[1]) and np.array_equal(data[-1],data[-2]),'wet clamp')
    check(np.isfinite(data).all() and np.min(data)>=0. and np.max(data)<=1.,'out of range tint')
    rows = []
    for wet,state in zip((0.,.5,1.),data[1:4]):
        lum = state[:,:3]@[.2126,.7152,.0722]
        rows.append([wet,len(p),lum.mean(),state[:,3].min(),state[:,3].mean(),state[:,3].max()])
    check(np.all(np.diff(np.array(rows)[:,[2,4]],axis=0)<0.),'wet response')
    check(np.max(np.diff(np.stack(data[1:4]),axis=0))<=0.,'wet sample brightened')
    write(out/'SpruceTint.csv','wet opaque_samples mean_linear_luma min_rough mean_rough max_rough',rows)
    for r in rows:
        print('Tint',*np.round(r,6))


def motion(world,uv,faces,out,small):
    roots,tips = uv[:,1]==1.,uv[:,1]==0.
    print('MI62 vertices',len(world),'V=1',roots.sum(),'V=0',tips.sum(),'triangles',len(faces))
    check(roots.any() and tips.any(),'missing root/tip')
    a,b,c = faces.T
    def cross(p):
        return np.cross(p[b]-p[a],p[c]-p[a])
    normals = cross(world)
    area2 = np.einsum('ij,ij->i',normals,normals)
    check(area2.min()>0.,'degenerate input')
    common = []
    output,trace = [],[]
    probe = int(np.flatnonzero(tips)[0])
    for hz in (30,60,120):
        peak = pinned = step = difference = 0.
        minimum = 1.
        last = None
        for k in range(8*hz+1):
            delta = wind(world,uv,k/hz)
            check(np.isfinite(delta).all(),'nonfinite movement')
            pinned = max(pinned,np.max(np.abs(delta[roots])))
            peak = max(peak,np.linalg.norm(delta,axis=1).max())
            if last is not None:
                step = max(step,np.linalg.norm(delta-last,axis=1).max())
            last = delta
            alignment = np.einsum('ij,ij->i',cross(world+delta),normals)/area2
            minimum = min(minimum,alignment.min())
            if hz==30:
                common.append(delta)
                if not small:
                    trace.append([k/hz,*world[probe],*delta[probe],np.linalg.norm(delta,axis=1).max(),
                                  alignment.min()])
            elif k%(hz//30)==0:
                difference = max(difference,np.max(abs(delta-common[k//(hz//30)])))
        print('Motion',hz,'Hz',*np.round([peak,pinned,step,minimum,difference],7))
        output.append([hz,8*hz+1,peak,pinned,step,minimum,difference])
    write(out/('SpruceSmall.csv' if small else 'SpruceMotion.csv'),'hz frames peak_cm root_cm step_cm min_projected_area_ratio aligned_delta_cm',output)
    if trace:
        write(out/'SpruceTrace.csv','seconds x_cm y_cm z_cm dx_cm dy_cm dz_cm peak_cm min_area_ratio',trace)
    # sin bounded by 1, derivative bounded by its angular frequency.
    bend = 1.75+.42+.55
    rate = 1.75*1.55+.42*3.75
    limit = math.hypot(.86*bend,.47*bend,.32+.012*bend*bend)
    speed = math.hypot(.86*rate,.47*rate,.32*3.75+.024*bend*rate)
    print('Analytic bounds cm, cm/s',round(limit,6),round(speed,6))
    for hz,frames,peak,pinned,step,minimum,difference in output:
        check(0.<peak<=limit<=4. and pinned==0. and minimum>0. and difference<1.e-8,'displacement')
        check(0.<step*hz<=speed,'instantaneous speed')


def main():
    arg = argparse.ArgumentParser(description=__doc__)
    arg.add_argument('dxc',nargs='?',default='dxc')
    arg.add_argument('folder',nargs='?',type=Path,default=Path('Saved/Spruce'))
    arg.add_argument('--out',type=Path)
    opt = arg.parse_args()
    out = opt.out or opt.folder
    out.mkdir(parents=True,exist_ok=True)
    with patch.dict(sys.modules,{'unreal':Mock()}):
        src = runpy.run_path('Content/Python/make_materials.py')
    w,t = src['SPRUCE_WIND'],src['SPRUCE_TINT']
    compile_shaders(opt.dxc,out,w,t)
    # The CPU equations above mirror these exact expressions. Re-check
    # the reference before accepting a changed wind field or tint curve.
    signature = hashlib.sha256(''.join((w+t).split()).encode()).hexdigest()
    check(signature=='35da54c74db5ded7d31613b1c041f363c865018442dcd0223b75348e46174bfc'
          and src['SPRUCE_CUT']==.33 and src['SPRUCE_MAX_WPO']==4.,
          'review numerical reference for updated HLSL')
    for small in (False,True):
        world,uv,color,faces = inputs(opt.folder/'Near',small)
        if not small:
            finish(world,uv,color,faces,out)
        motion(world,uv,faces,out,small)


if __name__=='__main__':
    main()
