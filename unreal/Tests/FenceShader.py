"""MI_Fence custom expression and source PNGs. Run from unreal/ with DXC.
--dispatch additionally uses TyreDispatch's Vulkan harness (vulkan==1.3.275.1).
The CPU decodes mip 0 without BC. Neither this nor the isolated DXC shader runs UE.
"""
import argparse
from contextlib import ExitStack
import csv
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

import numpy as np
from PIL import Image


HLSL = """
float3 Finish(float3 Tint,float Role,float3 Pigment,float SheetRough,float3 TangentNormal,
              float SourceRough,float Wetness,out float FenceRough,out float FenceMetal,out float3 FenceNormal) {
"""

PS = """
}
Texture2D BaseMap, NormalMap;
SamplerState BaseMapSampler, NormalMapSampler;
float4 main(float2 uv:TEXCOORD0,float4 vertex:COLOR0,float2 weather:TEXCOORD1,
            out float4 gloss:SV_Target1):SV_Target0 {
    float4 base = BaseMap.Sample(BaseMapSampler,uv);
    float2 xy = NormalMap.Sample(NormalMapSampler,uv).rg*2.-1.;
    float3 n = float3(xy,sqrt(saturate(1.-dot(xy,xy))));
    float r,m;
    float3 N;
    float3 c = Finish(vertex.rgb,vertex.a,base.rgb,base.a,n,weather.x,weather.y,r,m,N);
    gloss = float4(N,m);
    return float4(c,r);
}
"""

CS = """
}
RWStructuredBuffer<float4> Data : register(u0);
[numthreads(64,1,1)]
void main(uint3 id : SV_DispatchThreadID) {
    if(id.x >= (uint)Data[7].w) return;
    float4 row = Data[8+id.x];
    float4 vertex = Data[0];
    float4 params = Data[1];
    float3 base = float3(floor(row.x/256.),fmod(row.x,256.),floor(row.y/256.))/255.;
    base = pow((base+.055)/1.055,2.4);
    float rough = fmod(row.y,256.)/255.;
    float2 xy = row.zw;
    float3 n = float3(xy,sqrt(saturate(1.-dot(xy,xy))));
    float r,m;
    float3 N;
    float3 c = Finish(vertex.rgb,vertex.a,base,rough,n,params.x,params.y,r,m,N);
    float3 result = params.z==0. ? c : params.z==1. ? float3(r,m,0.) : N;
    Data[8+id.x] = float4(result,1.);
}
"""


def check(ok,why):
    if not ok:
        raise ValueError(why)


def build(opt):
    with patch.dict(sys.modules,unreal=Mock()):
        code = runpy.run_path(opt.script)['FENCE']
    with tempfile.TemporaryDirectory(dir=opt.out) as folder:
        src = Path(folder)/'fence.hlsl'
        target = src.with_suffix('.dxil')
        for profile in ('ps_6_0','ps_6_6','cs_6_0'):
            compute = profile=='cs_6_0'
            src.write_text(HLSL+code+(CS if compute else PS),encoding='utf-8')
            extra = ['-spirv','-fspv-target-env=vulkan1.0'] if compute else []
            subprocess.run([opt.dxc,*extra,'-T',profile,'-E','main','-O3','-WX','-HV','2021',
                            '-Fo',target,src],check=True)
            print('DXC',profile,target.stat().st_size,'bytes')
        return target.read_bytes()


def assets(opt):
    def texture(path):
        with Image.open(path) as file:
            return np.asarray(file,dtype=float)
    def linear(pixels):
        check(pixels.min()>11,'review sRGB toe')
        return ((pixels/255.+.055)/1.055)**2.4
    data = Path('Content/PosadkaData')
    row = json.loads((data/'materials.json').read_bytes())[79]
    before = linear(texture(data/'textures'/(row['base']+'.png'))[:,:,:3])
    old = texture(data/'textures'/(row['normal']+'.png'))[:,:,:2]/127.5-1.
    base = texture(opt.maps/'FenceBase.png')
    normal = texture(opt.maps/'FenceNormal.png')
    check(base.shape==(1024,2048,4) and normal.shape==(1024,2048,3),'wrong map layout')
    rgb = linear(base[:,:,:3])
    check(abs(rgb.mean((0,1))-before.mean((0,1))).max()<.001,'pigment change')
    check(base[:,:,3].min()>40 and base[:,:,3].max()<255,'roughness range')
    slope = normal[:,:,:2]/127.5-1.
    slope[:,:,1] *= -1.
    def band(x,n):
        return np.abs(np.fft.rfft(x.mean(0)[:,0])[n])/x.shape[1]
    check(band(old,10)>.01 and band(slope,22)<.001,'unexpected second corrugation')
    seam = []
    for p in (base,normal[:,:,:2]):
        ratio = abs(p[:,0]-p[:,-1]).mean(0)/abs(np.diff(p,axis=1)).mean((0,1))
        seam.extend(ratio)
        check(ratio.max()<1.5,'U seam')
    print('linear RGB',before.mean((0,1)),rgb.mean((0,1)),'seam ratios',np.round(seam,3))
    print('rib frequency normal X strength',band(old,10),band(slope,22))
    data = np.dstack((rgb,base[:,:,3]/255.,slope))
    records = []
    for i in range(12):
        h,w = data.shape[:2]
        cost = 32*max(1,w//4)*max(1,h//4)
        xy = data[:,:,4:]
        tilt = np.degrees(np.arcsin(np.linalg.norm(xy,axis=2)))
        red = data[:,:,0]-data[:,:,2]
        rust = red>.09
        if not i:
            check(.001<rust.mean()<.018 and not rust[:920].any(),'oxide outside lower edge')
            check(tilt.mean()<2.5 and tilt.max()<17.,'excessive roughening')
        records.append([i,w,h,cost,*data[:,:,:4].mean((0,1)),data[:,:,3].std(),rust.mean(),
                        tilt.mean(),np.quantile(tilt,.99),tilt.max()])
        if h>1:
            data = data.reshape(h//2,2,w//2,2,-1).mean((1,3))
        elif w>1:
            data = data.mean(1,keepdims=True)
    print('two BC maps, full mip chain',sum(r[3] for r in records),'bytes')
    with (opt.out/'FenceMips.csv').open('w',newline='',encoding='utf-8') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow('mip width height bc_bytes red green blue rough_mean rough_std red_minus_blue_gt_009 '
                        'tilt_mean_deg tilt_p99_deg tilt_max_deg'.split())
        writer.writerows(records)
    # Stratified samples, one per 8x16 block. No interpolation or BC.
    rng = np.random.default_rng(79)
    j,k = np.mgrid[0:1024:8,0:2048:16]
    j = (j+rng.integers(0,8,j.shape)).ravel()
    k = (k+rng.integers(0,16,k.shape)).ravel()
    vertices = np.zeros((len(j),7))
    vertices[:,0] = base[j,k,0]*256.+base[j,k,1]
    vertices[:,1] = base[j,k,2]*256.+base[j,k,3]
    vertices[:,[2,6]] = slope[j,k]
    return vertices,rgb[j,k],base[j,k,3]/255.,slope[j,k]


def compare(opt,shader,samples):
    vertices,rgb,rough,xy = samples
    patina = np.clip((rough-.55)/.26,0.,1.)
    patina = patina**2*(3.-2.*patina)
    height = np.sqrt(1.-np.sum(xy**2,axis=1))
    summary = []
    for role,value in ((255,180),(255,130),(128,90),(64,184),(32,8)):
        tint = value/255.
        if role==255:
            color,r,m,gain = rgb,rough,.30*(1.-patina),1.
        elif role==128:
            color,r,m,gain = .49*.42+rgb*.58,.53+.55*(rough-.48),.33,.55
        elif role==64:
            color,r,m,gain = np.array([.83,.85,.86]),.34,.94,.2
        else:
            color,r,m,gain = 1.,.79,0.,.14
        for state in (0.,.5,1.):
            wet = state*(.62+.16*patina)
            pigment = tint*color*(1.-wet[:,None]*(.19-.15*np.asarray(m).reshape(-1,1)))
            curve = r+wet*(.1-.66*r)
            n = np.column_stack((xy*gain*(1.-.18*wet[:,None]),height))
            n /= np.linalg.norm(n,axis=1)[:,None]
            model = np.column_stack((curve,m*np.ones_like(curve),np.zeros_like(curve)))
            error = ''
            if shader is not None:
                for k,ref in enumerate((pigment,model,n)):
                    cpd = [tint]*3+[role/255.,.45,state,float(k)]+[0.]*20
                    result = shader(vertices,cpd,[0.,0.,0.])
                    error = max(error or 0.,np.max(abs(result-ref)))
                check(error<2.e-6,'HLSL deviation '+str(error))
            check(.1<=curve.min()<=curve.max()<=.97 and pigment.min()>=0. and pigment.max()<=1.,'PBR')
            check(not state or curve.mean()<summary[-1][4],'rain should lower roughness')
            summary.append([role,value,state,len(xy),curve.mean(),model[:,1].mean(),pigment.mean(),error])
    with (opt.out/'FenceFinish.csv').open('w',newline='',encoding='utf-8') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow('vertex_alpha gray_byte wetness samples mean_roughness mean_metal mean_rgb_linear '
                        'max_abs_dispatch_error'.split())
        writer.writerows(summary)
    print(len(xy)*len(summary),'samples, max HLSL error',max(x[-1] for x in summary) or 'not dispatched')


if __name__=='__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--dxc',default='dxc')
    cli.add_argument('--script',default='Content/Python/make_materials.py')
    cli.add_argument('--maps',type=Path,default=Path('Content/Python/Fence'))
    cli.add_argument('--out',type=Path,default=Path('Saved/FenceMetal'))
    cli.add_argument('--dispatch',action='store_true')
    opt = cli.parse_args()
    opt.out.mkdir(exist_ok=True,parents=True)
    blob = build(opt)
    sample = assets(opt)
    with ExitStack() as stack:
        run = None
        if opt.dispatch:
            from TyreDispatch import dispatch
            run = dispatch(stack,blob,len(sample[0]))
        compare(opt,run,sample)
