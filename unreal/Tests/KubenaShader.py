"""Independent DXC syntax and sample-count check for UE Kubena Custom Material node."""
import ast
from pathlib import Path
import subprocess,sys,tempfile

code=next(ast.literal_eval(n.value) for n in ast.parse(Path(sys.argv[1]).read_bytes()).body
          if isinstance(n,ast.Assign) and isinstance(n.targets[0],ast.Name) and n.targets[0].id=='KUBENA')
hlsl="""
Texture2D KubenaFlow : register(t0);
Texture2D KubenaDepth : register(t1);
SamplerState KubenaFlowSampler : register(s0);
SamplerState KubenaDepthSampler : register(s1);
#define Texture2DSample(T,S,P) T.Sample(S,P)
float3 material(float2 UV0, float SourceRough, float GameSeconds, float Rain, out float3 RiverNormal, out float RiverRough, out float RiverOpacity)
{
"""+code+"""
}
struct Output { float4 color:SV_Target0; float4 nr:SV_Target1; };
Output main(float2 uv:TEXCOORD0, float3 p:TEXCOORD1)
{
    float3 normal; float roughness; float opacity;
    Output o;
    float3 rgb=material(uv,p.x,p.y,p.z,normal,roughness,opacity);
    o.color=float4(rgb,opacity);
    o.nr=float4(normal,roughness);
    return o;
}
"""
with tempfile.TemporaryDirectory() as tmp:
    folder=Path(tmp)
    f=folder/'Kubena.hlsl'
    f.write_text(hlsl)
    for model in ('ps_6_0','ps_6_6'):
        subprocess.run([sys.argv[2],'-T',model,'-WX','-E','main','-Fo',folder/'out.dxil','-Fc',folder/'out.txt',f],check=True)
        asm=(folder/'out.txt').read_text()
        count=asm.count('call %dx.types.ResRet.f32 @dx.op.sample.f32')
        if count!=4:raise ValueError('unexpected samples')
        print(model,count,'texture fetches',(folder/'out.dxil').stat().st_size,'DXIL bytes')

# The pixel tests retain Sample and explicit coordinates. The compute wrapper
# feeds deterministic mip 0 texels to the same material response on Vulkan.
if '--dispatch' in sys.argv:
    from contextlib import ExitStack
    from PIL import Image
    import numpy as np
    from TyreDispatch import dispatch
    from NorthPlants import write,check

    gpu="""
RWStructuredBuffer<float4> Data : register(u0);
float4 unpack(float packed) {
    uint n=(uint)packed;
    return float4(n>>16,(n>>8)&255u,n&255u,255.)/255.;
}
#define Texture2DSample(T,S,P) unpack(texels[tap++])
float3 material(float4 texels,float Rain,out float3 RiverNormal,out float RiverRough,out float RiverOpacity) {
    int tap=0;
    float GameSeconds=0.,SourceRough=.05;
    float2 UV0=0.;
"""+code+"""
}
[numthreads(64,1,1)]
void main(uint3 id:SV_DispatchThreadID){
    if(id.x>=(uint)Data[7].w)return;
    float3 n;
    float r,o;
    float3 c=material(Data[8+id.x],Data[0].x,n,r,o);
    Data[8+id.x]=float4(Data[0].y==0.?c:Data[0].y==1.?n:float3(r,o,0.),1.);
}
"""
    with tempfile.TemporaryDirectory() as tmp:
        f=Path(tmp)/'Response.hlsl'
        dest=f.with_suffix('.spv')
        f.write_text(gpu)
        subprocess.run([sys.argv[2],'-T','cs_6_0','-WX','-HV','2021','-spirv','-fspv-target-env=vulkan1.0',
                        '-E','main','-Fo',dest,f],check=True)
        cs=dest.read_bytes()
    maps=Path(sys.argv[1]).parent/'Kubena'
    flow=np.asarray(Image.open(maps/'KubenaFlow.png'))[:,:,:3].astype(float)/255.
    depth=np.asarray(Image.open(maps/'KubenaDepth.png')).astype(float)/255.
    rng=np.random.default_rng(730)
    j=np.concatenate([rng.choice(np.flatnonzero(v),2048) for v in
                      (depth[:,:,0]>.9,(depth[:,:,0]>.02)&(depth[:,:,0]<.65))])
    uv=(np.column_stack([j%2048,j//2048])+.5)/[2048.,1024.]
    deep=depth.reshape(-1,3)[j]
    p=uv*[1700.,1100.]
    # Bilinear texture interpolation, wrapped on both axes.
    def sample(q):
        q=q*1024.-.5
        j=np.floor(q).astype(int)
        f=q-j
        return sum(flow[(j[:,1]+y)%1024,(j[:,0]+x)%1024]*np.prod(1.-abs(f-[x,y]),axis=1)[:,None]
                   for x in (0,1) for y in (0,1))
    def at(t):
        phase=t/256.%1.
        return np.array([sample(p/12.+phase*np.array([-10.,-4.])),
                         sample(p[:,::-1]*[-1.,1.]/3.7+phase*np.array([11.,-27.])),
                         sample(p/.94+phase*np.array([87.,-95.]))])
    check(np.array_equal(at(0.),at(256.)),'time loop')
    rows=[]
    with ExitStack() as stack:
        run=dispatch(stack,cs,len(j))
        for t in (0.,.25,127.5,255.99,256.):
            taps=np.rint(np.concatenate([deep[None],at(t)])*255.)
            packed=np.zeros((len(j),7))
            packed[:,[0,1,2,6]]=(taps@[65536.,256.,1.]).T
            depth,a,b,c=taps/255.
            u,v=depth[:,:2].T
            for rain in (0.,.5,1.):
                par=np.zeros(27)
                par[0]=rain
                color=((1.-u[:,None])*[.084,.069,.038]+u[:,None]*[.016,.038,.039])*(.87+.26*a[:,2:])
                xy=(a[:,:2]-.5)+.41*(b[:,1::-1]-.5)*[1.,-1.]+.95*rain*(c[:,:2]-.5)
                xy*=.5*(.48+.52*v[:,None])
                normal=np.column_stack([xy,np.sqrt(1.-(xy*xy).sum(1))])
                r=.083+.032*b[:,2]+.032*(1.-v)+rain*(.082+.045*c[:,2])
                op=.49+.455*u
                errors=[]
                for mode,expect in enumerate((color,normal,np.column_stack([r,op,np.zeros(len(r))]))):
                    par[1]=mode
                    errors.append(abs(run(packed,par,(0.,0.,0.))-expect).max())
                check(max(errors)<1.e-6 and r.max()<.28 and r.min()>.08,'water response')
                rows.append([t,rain,len(j),r.min(),r.mean(),r.max(),op.min(),op.max(),normal[:,2].min(),max(errors)])
    folder=Path(sys.argv[sys.argv.index('--dispatch')+1])
    folder.mkdir(parents=True,exist_ok=True)
    write(folder/'RiverShader.csv','time_s rain probes r_min r_mean r_max opacity_min opacity_max nz_min error',rows)
    print('Vulkan texel tests',sum(r[2] for r in rows),'max error',max(r[-1] for r in rows))
