"""Independent NumPy response and DXC/Vulkan probes for MI75.
From unreal/, python3 -B Tests/BallastShader.py dxc Saved/StoneQA --dispatch
© OpenStreetMap contributors, ODbL 1.0. Bilinear uncompressed mip zero.
"""
import argparse
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile
from unittest.mock import Mock,patch

import numpy as np
from PIL import Image

from NorthPlants import check,DATA,read,write
from PlatformShader import sample
from contextlib import ExitStack


ROOT=Path('Content/Python')
N=4096
WET=(0.,.5,1.)
SHIFTS=(('centre',0.,0.),('u1',1.,0.),('v1',0.,1.),('u2',1./.843,0.),('v2',0.,1./.843))


def build(args):
    if args.body:
        body=args.body.read_text(encoding='utf8')
    else:
        with patch.dict(sys.modules,unreal=Mock()):
            mod=runpy.run_path(str(ROOT/'make_materials.py'))
        body=mod['BALLAST']
        check(set(mod['BALLAST_MAPS'].values())=={'BallastBase','BallastNormal'},'map names')
    fn="""
float3 Surface(float2 UV0,float3 Tint,float Wetness,float SourceRough,
               out float3 BallastNormalTS,out float BallastRough){
"""+body+"\n}\n"
    ps="""
Texture2D BallastBase, BallastNormal;
SamplerState BallastBaseSampler, BallastNormalSampler;
#define Texture2DSample(t,s,uv) t.Sample(s,uv)
"""+fn+"""
float4 main(float2 uv:TEXCOORD0,float3 tint:COLOR0,float2 rain:TEXCOORD1,
            out float4 normals:SV_Target1):SV_Target0{
    float3 n;
    float r;
    float3 c=Surface(uv,tint,rain.x,rain.y,n,r);
    normals=float4(n,1.);
    return float4(c,r);
}
"""
    # The dispatch helper appends two linear float3 textures to the
    # test rows. A spare channel in the second map stores the first alpha.
    cs="""
RWStructuredBuffer<float4> Data : register(u0);
static const uint BallastBase=0, BallastNormal=1;
float4 ReadPixel(uint k,int2 p) {
    uint i=8+(uint)Data[0].x+(p.x&1023)+1024*(p.y&1023);
    float3 detail=Data[i+1048576].xyz;
    return k==1 ? float4(detail.xy,1.,1.) : float4(Data[i].xyz,detail.z);
}
float4 Tex(uint k,float2 uv) {
    float2 p=uv*1024.-.5;
    int2 j=int2(floor(p));
    float2 f=frac(p);
    return lerp(lerp(ReadPixel(k,j),ReadPixel(k,j+int2(1,0)),f.x),
                lerp(ReadPixel(k,j+int2(0,1)),ReadPixel(k,j+int2(1,1)),f.x),f.y);
}
#define Texture2DSample(t,s,uv) Tex(t,uv)
"""+fn+"""
[numthreads(64,1,1)]
void main(uint3 id:SV_DispatchThreadID) {
    if(id.x>=(uint)Data[0].x)return;
    float4 p=Data[8+id.x];
    float3 n;
    float r;
    float3 c=Surface(p.xy,float3(171.,173.,178.)/255.,p.z,p.w,n,r);
    float mode=Data[0].y;
    // Report two independent sine evaluations in the unused channels of
    // the roughness probe, keeping the Custom function untouched.
    float2 d=p.xy/.31;
    float x=sin(dot(d,float2(.73,1.31)));
    float y=sin(dot(d,float2(-1.63,.89))+.72*x);
    Data[8+id.x]=float4(mode==0.?c:mode==1.?n:float3(r,x,y),1.);
}
"""
    with tempfile.TemporaryDirectory(dir=args.out) as temp:
        path=Path(temp)/'ballast.hlsl'
        dest=path.with_suffix('.bin')
        asm=path.with_suffix('.txt')
        for profile in ('ps_6_0','ps_6_6','cs_6_0'):
            compute=profile=='cs_6_0'
            path.write_text(cs if compute else ps,encoding='utf8')
            opts=['-spirv','-fspv-target-env=vulkan1.0','-Gis'] if compute else ['-Fc',asm]
            subprocess.run([args.dxc,'-E','main','-T',profile,'-HV','2021','-O3','-WX',*opts,'-Fo',dest,path],check=True)
            if not compute:
                count=asm.read_text().count('call %dx.types.ResRet.f32 @dx.op.sample.f32')
                check(count==4,'expected four texture taps')
            print(profile,dest.stat().st_size,'bytes','SPIR-V' if compute else f'{count} samples')
        return dest.read_bytes()


def textures(folder):
    def load(name):
        with Image.open(folder/('Ballast'+name+'.png')) as src:
            check(src.size==(1024,1024),'texture dimensions')
            return np.asarray(src,dtype=np.float32)/255.
    base,normal=load('Base'),load('Normal')
    rgb=base[:,:,:3]
    rgb[:]=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    normal[:,:,2]=base[:,:,3]
    return base,normal


def probes():
    rng=np.random.default_rng(4075)
    faces={}
    for tile in sorted((DATA/'meshes').glob('city_*.p35')):
        for mi,v,f in read(tile):
            if mi!=75:continue
            uv=np.frombuffer(v,'<f4').reshape(-1,9)[:,6:8]
            idx=np.frombuffer(f,'<u4').reshape(-1,3)
            tint=np.frombuffer(v,'u1').reshape(-1,36)[:,32:35]
            check(np.all(tint==[171,173,178]),'tint mismatch')
            faces[tile.stem]=uv[idx]
    rough=json.loads((DATA/'materials.json').read_bytes())[75]['roughness']
    check(rough==1,'MI75 roughness')
    def draw(t):
        tri=t[rng.integers(len(t),size=N)]
        weights=rng.dirichlet(np.ones(3),size=N)
        return np.sum(tri*weights[:,:,None],axis=1)
    all_faces=np.concatenate(list(faces.values()))
    print('MI75 tiles',len(faces),'UV0',all_faces.min((0,1)),all_faces.max((0,1)))
    groups={name:draw(faces[name]) for name in ('city_39','city_40','city_56')}
    groups['network']=draw(all_faces)
    groups['crossing']=np.array([-105.,-175.])+rng.uniform(-1.55,1.55,(N,2))
    groups['stress']=rng.uniform(-1024.,1024.,(N,2))
    rows=[]
    labels=[]
    for wet in WET:
        for name,uv in groups.items():
            for label,dx,dy in SHIFTS:
                labels.append((name,wet,label))
                rows.append(np.column_stack((uv+.31*np.array([dx,dy]),np.full(N,wet),np.full(N,rough))))
    return labels,np.concatenate(rows).astype('f4')


def execute(blob,points,images):
    from TyreDispatch import dispatch
    n=len(points)
    rows=np.zeros((n+2*1024**2,7),'f4')
    rows[:,6]=1.
    rows[:n,[0,1,2,6]]=points
    for image in images:
        data=image[:,:,:3].reshape(-1,3)
        rows[n:n+len(data),:3]=data
        n+=len(data)
    params=np.zeros(27)
    params[0]=len(points)
    with ExitStack() as stack:
        run=dispatch(stack,blob,len(rows))
        results=[]
        for mode in range(3):
            params[1]=mode
            results.append(run(rows,params,(0.,0.,0.))[:len(points)].copy())
    color,normal,aux=results
    return (color,normal,aux[:,:1]),aux[:,1:]


def reference(points,tex,phases=None):
    u,v,rain,source=points.T
    x,y=u/.31,v/.31
    s,t=-y*.843+.38,x*.843+.17
    a,b=sample(tex[0],x,y),sample(tex[0],s,t)
    n=2.*sample(tex[1],x,y)[:,:2]-1.
    m=2.*sample(tex[1],s,t)[:,:2]-1.
    if phases is None:
        A=np.sin(.73*x+1.31*y)
        B=np.sin(-1.63*x+.89*y+.72*A)
    else:
        A,B=phases.T
    h=np.clip((A+.82*B+.47)/.94,0.,1.)
    k=(h*h*(3.-2.*h))[:,None]
    stone=a+(b-a)*k
    wet=np.clip(rain*(.84+.055*B+.24*(stone[:,3]-.8)),0.,1.)
    dry=np.clip(stone[:,3]*source,0.,1.)
    rough=np.clip(dry+wet*(.12-.68*dry),.17,.98)
    slope=(n+k*(m[:,::-1]*[1.,-1.]-n))*(1.-.27*wet[:,None])
    z=np.sqrt(np.maximum(.012,1.-np.sum(slope*slope,axis=1)))
    normal=np.column_stack((slope,z))
    normal/=np.linalg.norm(normal,axis=1)[:,None]
    color=np.clip(stone[:,:3]*(1.+.066*B[:,None])*(1.-.41*wet[:,None]),0.,1.)
    return (color,normal,rough[:,None]),a[:,:3],b[:,:3],np.column_stack((A,B))


def verify(args):
    blob=build(args)
    images=textures(args.maps)
    labels,points=probes()
    expected,first,second,phase=reference(points,images)
    actual,device_phase=execute(blob,points,images) if args.dispatch else (expected,phase)
    color,normal,rough=actual
    phase_err=np.max(abs(device_phase-phase),axis=1)
    isolated=reference(points,images,device_phase)[0] if args.dispatch else expected
    residual=np.max(abs(np.column_stack(isolated)-np.column_stack(actual)),axis=1)
    error=np.max(abs(np.column_stack(expected)-np.column_stack(actual)),axis=1)
    weights=[.2126,.7152,.0722]
    luma=color@weights
    baseline=[first@weights,second@weights]
    norm=np.abs(np.linalg.norm(normal,axis=1)-1.)
    check(norm.max()<1.e-6 and np.min(normal[:,2])>.1,'normal length')
    check(rough.min()>=.17 and rough.max()<=.98,'roughness range')
    check(np.all(np.diff(rough.reshape(3,-1),axis=0)<0.),'roughness rain')
    check(np.all(np.diff(luma.reshape(3,-1),axis=0)<0.),'luma rain')
    values=rough.reshape(3,-1)
    for w,q in zip(WET,values):print(w,'rough',q.min(),q.mean(),q.max())
    summary=[]
    repeat=[]
    for j,(region,wet,kind) in enumerate(labels):
        q=slice(j*N,(j+1)*N)
        r=rough[q]
        metrics=[phase_err[q].max(),error[q].max(),residual[q].max()] if args.dispatch else ['']*3
        summary.append([region,wet,kind,N,luma[q].mean(),r.min(),r.mean(),r.max(),normal[q,2].min(),
                        norm[q].max(),*metrics])
        if kind=='centre':
            start=q
        else:
            def corr(a):
                return np.corrcoef(a[q].ravel(),a[start].ravel())[0,1]
            base=baseline[int(kind.endswith('2'))]
            repeat.append([region,wet,kind,N,corr(base),corr(luma),corr(normal[:,:2]),corr(rough)])
    print('samples',len(points),'normal z',normal[:,2].min(),'max unit error',norm.max())
    print('repeat correlations min/max',np.array(repeat)[:,4:].astype(float).min(0),np.array(repeat)[:,4:].astype(float).max(0))
    if args.dispatch:
        print('GPU max error per channel',np.max(abs(np.column_stack(expected)-np.column_stack(actual)),axis=0))
        print('max sine error',phase_err.max(),'isolated residual',residual.max())
    write(args.out/'BallastShader.csv','region wet shift count luma rough_min rough_mean rough_max min_nz unit_error sine_error gpu_error isolated_error',summary)
    write(args.out/'BallastRepeat.csv','region wet shift count base_corr luma_corr normal_xy_corr rough_corr',repeat)
    check(values[-1].min()>=.35 and values[-1].max()<=.53,'wet range')
    check(all(row[4]>.98 and max(abs(y) for y in row[5:])<.55 for row in repeat),'repeat correlation')
    check(phase_err.max()<.002 and error.max()<.002 and residual.max()<.00002,'shader discrepancy')
    # At full wetness with source roughness 1 the response is increasing
    # in alpha on this interval, decreasing in patchB. Bilinear interpolation
    # and smoothstep blending stay between the alpha extrema.
    alpha=images[0][:,:,3]
    edge=np.array([alpha.min(),alpha.max()],float)
    water=.84+.055*np.array([1.,-1.])+.24*(edge-.8)
    limits=edge+water*(.12-.68*edge)
    print('alpha range',edge,'wet analytic limits',limits)
    check(edge[0]>.5 and edge[1]<=1 and limits[0]>=.35 and limits[1]<=.53,'wet extrema')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('dxc')
    cli.add_argument('out',type=Path)
    cli.add_argument('--dispatch',action='store_true')
    cli.add_argument('--body',type=Path)
    cli.add_argument('--maps',type=Path,default=ROOT/'Ballast')
    args=cli.parse_args()
    args.out.mkdir(exist_ok=True,parents=True)
    verify(args)
