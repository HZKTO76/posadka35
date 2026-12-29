"""Compile the full pitch expression. Dispatch the same body on uncompressed texels.
Usage: python3 -B Tests/PitchShader.py dxc Saved/PitchFinal [--dispatch]
Optional dispatch uses the Vulkan test harness of Tests/TyreDispatch.py.
"""
import argparse
from contextlib import ExitStack
from pathlib import Path
from unittest.mock import Mock,patch
import sys
import tempfile
import subprocess
import runpy

import numpy as np
from PIL import Image
from NorthPlants import check,write


def build(exe,path):
    with patch.dict(sys.modules,unreal=Mock()):
        mod=runpy.run_path('Content/Python/make_materials.py')
    body=mod['PITCH']
    params=mod['PITCH_MAPS'].values()
    defs=''.join(f'Texture2D {k}; SamplerState {k}Sampler;\n' for k in params)
    ps=defs+"""
#define Texture2DSample(t,s,uv) t.Sample(s,uv)
float3 Surface(float2 UV0,float Wetness,float SourceRough,out float3 PitchNormal,out float PitchRough){
"""+body+"""
}
float4 main(float2 uv:TEXCOORD0,float wet:TEXCOORD1,float rough:TEXCOORD2,
            out float4 normals:SV_Target1):SV_Target0{
    float3 n;
    float r;
    float3 c=Surface(uv,wet,rough,n,r);
    normals=float4(n,1.);
    return float4(c,r);
}
"""
    cs="""
RWStructuredBuffer<float4> Data : register(u0);
#define Texture2DSample(t,s,uv) t
float3 Surface(float2 UV0,float Wetness,float SourceRough,float4 PitchLayout,
               out float3 PitchNormal,out float PitchRough) {
    float4 PitchGrassBase=Data[0],PitchTrackBase=Data[1];
    float4 PitchGrassNormal=Data[2],PitchTrackNormal=Data[3];
"""+body+"""
}
[numthreads(64,1,1)]
void main(uint3 id:SV_DispatchThreadID) {
    if(id.x>=(uint)Data[7].w)return;
    float4 p=Data[4];
    float3 n;
    float r;
    float3 c=Surface(0.,p.x,1.,Data[8+id.x],n,r);
    Data[8+id.x]=float4(p.y==0.?c:p.y==1.?n:float3(r,0.,0.),1.);
}
"""
    with tempfile.TemporaryDirectory(dir=path) as tmp:
        src=Path(tmp)/'pitch.hlsl'
        dest=src.with_suffix('.bin')
        for profile in ('ps_6_0','ps_6_6','cs_6_0'):
            compute=profile=='cs_6_0'
            src.write_text(cs if compute else ps)
            extra=['-spirv','-fspv-target-env=vulkan1.0'] if compute else []
            subprocess.run([exe,'-E','main','-HV','2021','-T',profile,'-O3','-WX',*extra,'-Fo',dest,src],check=True)
            print(profile,dest.stat().st_size,'bytes')
        return dest.read_bytes()


def samples():
    path=Path('Content/Python/Pitch')
    rng=np.random.default_rng(14)
    def array(k):
        with Image.open(path/('Pitch'+k+'.png')) as im:
            return np.asarray(im)
    masks=array('Layout')
    # Bias some locations toward chalk and heavily worn goalmouths as well as track.
    j=np.concatenate([rng.choice(np.flatnonzero(masks[:,:,k]>=120),512) for k in range(4)])
    marks=masks.reshape(-1,4)[j]/255.
    src=np.zeros((16,27))
    for i,k in enumerate(('GrassBase','TrackBase','GrassNormal','TrackNormal')):
        val=array(k).reshape((1024**2,-1))[rng.integers(0,1024**2,16)]/255.
        if i<2:
            rgb=val[:,:3]
            val[:,:3]=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
        src[:,4*i:4*i+val.shape[1]]=val
    return src,marks


def verify(out,run,src,marks):
    vertices=np.zeros((len(marks),7))
    vertices[:,[0,1,2,6]]=marks
    paint,lane,dirt,tone=marks.T
    bare=dirt*(1.-.62*lane)
    pool=np.clip(.16+.51*lane+.68*bare+.17*(1.-tone),0.,1.)
    summary=[]
    for i,p in enumerate(src):
        pair=(1.-lane[:,None])*p[:4]+lane[:,None]*p[4:8]
        blend=(1.-bare[:,None])*pair[:,:3]+bare[:,None]*[.15,.099,.055]
        rgb=(1.-paint[:,None])*blend*(.66+.68*tone[:,None])+paint[:,None]*[.67,.64,.525]
        dry=(1.-paint)*pair[:,3]+paint*.73
        slope=((1.-lane[:,None])*p[8:10]+lane[:,None]*p[12:14])*2.-1.
        for wet in (0.,.5,1.):
            p[16]=wet
            color=rgb*(1.-wet*(.15+.22*pool[:,None]))
            r=dry+wet*(.28+.72*pool)*(.12-.82*dry)
            check(np.all((r>.12)&(r<.98)&(r<=dry)),'roughness')
            n=slope*((1.-.48*bare)*(1.-.27*wet*pool))[:,None]
            n=np.column_stack([n,np.sqrt(np.maximum(.025,1.-(n*n).sum(1)))])
            n/=np.linalg.norm(n,axis=1)[:,None]
            err=None
            if run:
                errors=[]
                for mode,expect in enumerate((color,n,r[:,None])):
                    p[17]=mode
                    v=run(vertices,p,(0.,0.,0.))
                    errors.append(abs(v[:,:expect.shape[1]]-expect).max())
                err=max(errors)
                check(err<2.e-6,'HLSL arithmetic')
            summary.append([i,wet,len(marks),*color.mean(0),r.min(),r.mean(),r.max(),n[:,2].min(),err])
    write(out/'PitchShader.csv','sample wet probes red green blue rough_min rough_mean rough_max min_nz error',summary)
    print('Probes',sum(row[2] for row in summary),'max error',max(row[-1] for row in summary) if run else 'no dispatch')
    for wet in (0.,.5,1.):
        print('wet',wet,'mean roughness',np.mean([row[7] for row in summary if row[1]==wet]))


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('dxc')
    cli.add_argument('out',type=Path)
    cli.add_argument('--dispatch',action='store_true')
    args=cli.parse_args()
    args.out.mkdir(parents=True,exist_ok=True)
    blob=build(args.dxc,args.out)
    source,layout=samples()
    with ExitStack() as stack:
        shader=None
        if args.dispatch:
            from TyreDispatch import dispatch
            shader=dispatch(stack,blob,len(layout))
        verify(args.out,shader,source,layout)
