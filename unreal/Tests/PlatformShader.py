"""Compile the platform Custom body and compare it with a NumPy reference.
Run from unreal/ with Python 3, numpy, Pillow, DXC, and optionally vulkan:
python3 -B Tests/PlatformShader.py dxc Saved/Platform --dispatch
The compute harness performs bilinear sampling of uncompressed mip zero.
Input fwidth values are controlled in metres/pixel. No UE graph or BC simulation.
"""
import argparse
from contextlib import ExitStack
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
from unittest.mock import Mock,patch

import numpy as np
from PIL import Image

from NorthPlants import check,write

ROOT=Path('Content/Python')
N=4096
FOOTPRINTS=(.002,.016,.060,.120,.240,.480)
WET=(0.,.5,1.)


def build(dxc,out):
    with patch.dict(sys.modules,unreal=Mock()):
        mod=runpy.run_path(str(ROOT/'make_materials.py'))
    body=mod['PLATFORM']
    names=list(mod['PLATFORM_MAPS'].values())
    check(set(names)=={'PlatformBase','PlatformNormal','PlatformRuns'},'platform maps')
    decl=''.join(f'Texture2D {name}; SamplerState {name}Sampler;\n' for name in names)
    surface="""
float3 Surface(float2 UV0,float3 Tint,float Wetness,float SourceRough,
               out float3 PlatformNormalTS,out float PlatformRough,float Footprint) {
"""+body+"\n}\n"
    ps=decl+"""
#define Texture2DSample(t,s,uv) t.Sample(s,uv)
"""+surface+"""
float4 main(float2 uv:TEXCOORD0,float3 clr:COLOR0,float2 rain:TEXCOORD1,
            out float4 normals:SV_Target1):SV_Target0{
    float3 n;
    float r;
    float3 c=Surface(uv,clr,rain.x,rain.y,n,r,0.);
    normals=float4(n,1.);
    return float4(c,r);
}
"""
    # TyreDispatch exposes one coherent buffer. Its first user rows hold
    # probes, followed by the three images in row-major order. The unused
    # normal Z channel stores roughness. Texture rows keep W=1 as a guard.
    cs="""
RWStructuredBuffer<float4> Data : register(u0);
static const uint PlatformBase=0, PlatformNormal=1, PlatformRuns=2;
float4 LoadPixel(uint k,int2 pixel) {
    uint i=8+(uint)Data[0].x;
    if(k==2){
        uint j=(pixel.x&2047)+2048*clamp(pixel.y,0,255);
        return Data[i+2097152+j];
    }
    uint j=(pixel.x&1023)+1024*(pixel.y&1023);
    float3 detail=Data[i+1048576+j].xyz;
    if(k==1)return float4(detail.xy,1.,1.);
    return float4(Data[i+j].xyz,detail.z);
}
float4 SampleMap(uint k,float2 uv) {
    float2 f=uv*(k==2?float2(2048.,256.):float2(1024.,1024.))-.5;
    int2 j=int2(floor(f));
    f=frac(f);
    return lerp(lerp(LoadPixel(k,j),LoadPixel(k,j+int2(1,0)),f.x),
                lerp(LoadPixel(k,j+int2(0,1)),LoadPixel(k,j+int2(1,1)),f.x),f.y);
}
#define Texture2DSample(t,s,uv) SampleMap(t,uv)
#define fwidth(operand) Footprint
"""+surface+"""
[numthreads(64,1,1)]
void main(uint3 id:SV_DispatchThreadID) {
    if(id.x>=(uint)Data[0].x)return;
    float4 p=Data[8+id.x];
    uint flags=(uint)p.w;
    float3 tint=float3(.90,flags&1,(flags>>1)&1);
    float wet=((flags>>2)&3)*.5;
    float3 n;
    float r;
    float3 c=Surface(p.xy,tint,wet,1.,n,r,p.z);
    float mode=Data[0].y;
    Data[8+id.x]=float4(mode==0.?c:mode==1.?n:float3(r,0.,0.),1.);
}
"""
    with tempfile.TemporaryDirectory(dir=out) as temp:
        path=Path(temp)/'platform.hlsl'
        dest=path.with_suffix('.bin')
        asm=path.with_suffix('.txt')
        for profile in ('ps_6_0','ps_6_6','cs_6_0'):
            compute=profile=='cs_6_0'
            path.write_text(cs if compute else ps,encoding='utf8')
            opts=['-spirv','-fspv-target-env=vulkan1.0','-Gis'] if compute else ['-Fc',asm]
            subprocess.run([dxc,'-E','main','-T',profile,'-HV','2021','-O3','-WX',*opts,'-Fo',dest,path],check=True)
            if not compute:
                count=asm.read_text().count('call %dx.types.ResRet.f32 @dx.op.sample.f32')
                check(count==4,'expected four texture taps')
            print(profile,dest.stat().st_size,'bytes','SPIR-V' if compute else f'{count} samples')
        return dest.read_bytes()


def textures():
    def load(name):
        with Image.open(ROOT/'Platform'/('Platform'+name+'.png')) as im:
            return np.asarray(im,dtype=np.float32)/255.
    base,normal,runs=map(load,['Base','Normal','Runs'])
    rgb=base[:,:,:3]
    rgb[:]=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    normal[:,:,2]=base[:,:,3]
    return base,normal,runs


def sample(image,x,y,wall=False):
    h,w=image.shape[:2]
    uv=np.column_stack((x,y))*np.array([w,h],np.float32)-.5
    ij=np.floor(uv).astype(int)
    frac=uv-ij
    tile=np.zeros((len(ij),image.shape[2]))
    for i in (0,1):
        for j in (0,1):
            col=(ij[:,0]+i)%w
            row=ij[:,1]+j
            row=np.clip(row,0,h-1) if wall else row%h
            tile+=image[row,col]*np.prod(1.-abs(frac-[i,j]),axis=1)[:,None]
    return tile


def probes():
    rng=np.random.default_rng(390)
    x=rng.uniform(0.,150.,N)
    rows=[]
    labels=[]
    for k in range(len(WET)):
        def append(name,y,flags,foot=.002):
            labels.append((name,WET[k],foot))
            rows.append(np.column_stack([x,np.broadcast_to(y,x.shape),np.full_like(x,foot),
                                         np.full_like(x,flags+4*k)]))
        if not k:
            deck=rng.uniform(.51,1.49,N)
            apron=rng.uniform(1.51,4.8,N)
            wall=rng.uniform(-.16,-.02,N)
            foot=rng.uniform(-.50,-.23,N)
        append('deck',deck,1)
        append('asphalt',apron,3)
        append('face',wall,0)
        append('support',foot,0)
        for width in FOOTPRINTS:
            append('line',.30,1,width)
            append('boundary',.36,1,width)
    return labels,np.concatenate(rows).astype('f4')


def reference(points,tex):
    def sat(x):
        return np.clip(x,0.,1.)
    def ramp(a,b,t):
        f=sat((t-a)/(b-a))
        return f*f*(3.-2.*f)
    x,y,width,flags=points.T
    flags=flags.astype(int)
    top=(flags&1).astype('f4')
    asphalt=((flags>>1)&1).astype('f4')
    rain=(flags>>2)*.5
    u=x/1.5
    v=y/1.5
    base=sample(tex[0],u,v)
    slope=sample(tex[1],u,v)[:,:2]*2.-1.
    t=np.where(top>0.,y*np.where(asphalt>0.,.20,.56).astype("f4"),-y/.55)
    a=sample(tex[2],x/12.,t,True)
    b=sample(tex[2],.39-x/19.7,t*.89+.07,True)
    trails=sat(.79*a[:,0]+.38*b[:,0]-.07)
    damp=sat(.66*a[:,2]+.34*b[:,2])
    loss=sat(.80*a[:,1]+.20*b[:,1])
    aa=np.maximum(.002,width*.5)
    half=.06-(loss-.30)*.029
    delta=y-.30
    mask=sat((np.minimum(delta+aa,half)-np.maximum(delta-aa,-half))/(aa*2.))
    wear=ramp(.25,.81,loss+(.31-base[:,1])*1.1)
    line=top*(1.-asphalt)*mask*(1.-.93*wear)
    grime=trails[:,None]*np.where(top[:,None]>0.,.16,.68)
    cement=base[:,:3]*([.94,.98,1.]+grime*[-.05,-.18,-.31])*(1.-grime)
    dry=np.where(asphalt[:,None]>0.,base[:,:3]*[.235,.251,.273],cement)
    dry=.9*(dry*(1.-line[:,None])+(.49+.37*base[:,:3])*line[:,None])
    wet=rain*(.47+.53*damp)*np.where(top>0.,1.,.61)
    rough=sat(base[:,3]+.045*asphalt-.13*line)
    rough=np.clip(rough*(1.-wet)+(.13+.15*rough)*wet,.14,.98)
    slope*=((1.+.34*asphalt-.34*line)*(1.-.44*wet))[:,None]
    n=np.column_stack([slope,np.sqrt(np.maximum(.015,1.-np.sum(slope*slope,axis=1)))])
    n/=np.linalg.norm(n,axis=1)[:,None]
    return (sat(dry*(1.-.36*wet[:,None])),n,rough[:,None]),trails,line


def execute(blob,points,images):
    from TyreDispatch import dispatch
    n=len(points)
    vertices=np.zeros((n+sum(a.shape[0]*a.shape[1] for a in images),7),'f4')
    vertices[:,6]=1.
    vertices[:n,[0,1,2,6]]=points
    j=n
    for image in images:
        data=image[:,:,:3].reshape(-1,3)
        vertices[j:j+len(data),:3]=data
        j+=len(data)
    params=np.zeros(27)
    params[0]=n
    with ExitStack() as stack:
        run=dispatch(stack,blob,len(vertices))
        results=[]
        for mode in range(3):
            params[1]=mode
            results.append(run(vertices,params,(0.,0.,0.))[:n,:(1 if mode==2 else 3)].copy())
    return results


def verify(out,blob,gpu):
    images=textures()
    labels,points=probes()
    expected,stains,line=reference(points,images)
    color,normal,rough=actual=execute(blob,points,images) if gpu else expected
    error=np.max(abs(np.column_stack(expected)-np.column_stack(actual)),axis=1)
    luma=color@[.2126,.7152,.0722]
    norm=np.abs(np.linalg.norm(normal,axis=1)-1.)
    check(norm.max()<1.e-6 and np.min(normal[:,2])>.35,'normal length')
    check(rough.min()>=.1399 and rough.max()<=.9801,'roughness range')
    check(np.all(np.diff(rough.reshape(3,-1),axis=0)<0.),'roughness rain')
    check(np.all(np.diff(luma.reshape(3,-1),axis=0)<0.),'luma rain')
    summary=[]
    for j,(region,wet,width) in enumerate(labels):
        group=slice(j*N,(j+1)*N)
        r=rough[group]
        light=luma[group]
        dark=bright=''
        if region=='face':
            dark=light[stains[group]>.72].mean()
            bright=light[stains[group]<.14].mean()
            check(dark<bright*.65,'washed wall')
        summary.append([region,wet,width,N,light.mean(),r.min(),r.mean(),r.max(),normal[group,2].min(),
                        norm[group].max(),line[group].mean(),dark,bright,error[group].max() if gpu else ''])
    for wet in WET:
        rows=[row for row in summary if row[1]==wet]
        stripe=[row for row in rows if row[0]=='line']
        check(stripe[0][4]>1.4*rows[0][4] and stripe[-1][4]<stripe[0][4],'stripe contrast')
        print('wet',wet,'rough deck/line/asphalt',np.round([rows[0][6],stripe[0][6],rows[1][6]],4),
              'linear luma wall dark/light',np.round(rows[2][11:13],4),
              'stripe luma near/far',np.round([stripe[0][4],stripe[-1][4]],4))
    print('samples',len(points),'max normal length error',norm.max(),'max error',error.max() if gpu else 'no dispatch')
    check(error.max()<.00002,'platform response mismatch')
    write(out/'PlatformShader.csv',
          'region wet fwidth_m count luma rough_min rough_mean rough_max min_nz unit_error paint_mean wall_dark wall_clean gpu_error',
          summary)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('dxc')
    cli.add_argument('out',type=Path)
    cli.add_argument('--dispatch',action='store_true')
    args=cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    verify(args.out,build(args.dxc,args.out),args.dispatch)
