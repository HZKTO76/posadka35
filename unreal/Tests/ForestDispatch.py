"""Execute the ground expression as SPIR-V with software texture reads.
python3 -B Tests/ForestDispatch.py dxc Saved/Forest
Run ForestCells.py first. NumPy, Pillow, SciPy, Vulkan 1.0, vulkan==1.3.275.1.
Tests actual arithmetic without UE texture compression, filtering, pixel derivatives or a material graph.
Map positions © OpenStreetMap contributors, ODbL 1.0.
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
from unittest.mock import Mock,patch

import numpy as np
from PIL import Image
from scipy.spatial import cKDTree

from ForestCells import ASSET,WORLD,check
from TyreDispatch import dispatch


# Reuse the single-buffer compute harness. The first four float4s per point
# hold position and output. Texture data is immutable and follows the samples.
SHADER = """
RWStructuredBuffer<float4> Data : register(u0);
float3 texel(uint slot, int2 p)
{
    uint index = slot*262144u + (uint(p.y)&511u)*512u + (uint(p.x)&511u);
    return Data[8u+4u*uint(Data[0].x)+index].rgb;
}
float4 fetch(uint slot, float2 loc)
{
    if(slot==6)
    {
        uint2 p = uint2(loc*float2(1024,512));
        uint addr = 8u+4u*uint(Data[0].x)+6u*262144u+p.x+1024u*p.y;
        uint3 c = uint3(Data[addr].xyz);
        return float4(c.xy,c.z&255u,c.z>>8u)/255.0;
    }
    float2 uv = loc*512.0-0.5;
    int2 a = int2(floor(uv));
    float2 f = frac(uv);
    return float4(lerp(lerp(texel(slot,a),texel(slot,a+int2(1,0)),f.x),
                       lerp(texel(slot,a+int2(0,1)),texel(slot,a+1),f.x),f.y),1.0);
}
#define PIXELSHADER 0
#define Texture2DSampleLevel(t,s,u,lod) fetch(t,u)
static const uint BaseMap=0, NormalMap=1, YardMap=2, YardNormal=3, MudMap=4, MudNormal=5, TreeData=6;
float3 Ground(float3 WorldCM, float2 UV0, float3 Region, float Wetness, float SourceRough,
              out float3 GroundNormal,out float GroundRoughness,out float3 debug)
{
"""
ENTRY = """
}
[numthreads(64,1,1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if(id.x>=uint(Data[0].x)) return;
    uint i=8u+id.x*4u;
    float3 pos=Data[i].xyz;
    float3 N,debug;
    float rough;
    float3 C=Ground(pos,float2(-pos.y,-pos.x)*0.0042+float2(0.,1.),Data[i+1].xyz,Data[i+2].x,1.,N,rough,debug);
    Data[i]=float4(debug,1.);
    Data[i+1]=float4(C,1.);
    Data[i+2]=float4(N,1.);
    Data[i+3]=float4(rough,0.,0.,1.);
}
"""


def compile_ground(dxc,body):
    line = 'return albedo;'
    check(body.count(line)==1,'ground output')
    code = SHADER+body.replace(line,'debug = float3(forest,collar,litter); '+line)+ENTRY
    with tempfile.TemporaryDirectory() as d:
        path = Path(d)/'forest.hlsl'
        path.write_text(code,encoding='utf-8')
        out = path.with_suffix('.spv')
        subprocess.run([dxc,'-spirv','-fspv-target-env=vulkan1.0','-T','cs_6_0','-HV','2021','-WX',
                        '-O3','-E','main',path,'-Fo',out],check=True)
        return out.read_bytes()


def resources(asset=ASSET):
    root = WORLD.parent.parent
    row = json.loads((root/'materials.json').read_bytes())[78]
    out = []
    for key in ('base','normal','yardBase','yardNormal','mudBase','mudNormal'):
        with Image.open(root/'textures'/(row[key]+'.png')) as im:
            rgb = np.asarray(im.convert('RGB'),np.float32).reshape(-1,3)/255.
        if key.lower().endswith('normal'):
            rgb[:,1] = 1.-rgb[:,1]  # TC_NORMALMAP import
        else:
            rgb = np.where(rgb<.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
        check(len(rgb)==512*512,key)
        out.append(rgb)
    with Image.open(asset) as image:
        rgba = np.asarray(image,np.float32).reshape(-1,4)
    rgba[:,2] += 256.*rgba[:,3]
    out.append(rgba[:,:3])
    return np.concatenate(out)


def samples(folder):
    sites = np.loadtxt(folder/'Sites.csv',delimiter=',',skiprows=1,usecols=(3,4,5,7))
    sites[:,:3] *= .01
    check(len(sites)==50878,'forest count')
    rng = np.random.default_rng(205)
    angle = rng.uniform(-np.pi,np.pi,len(sites))
    # Normalised radii in the partial-contact and falloff ranges.
    direction = np.column_stack([np.cos(angle),np.sin(angle)])
    base = sites[:,:3].copy()
    base[:,2] += .05
    edge = base.copy()
    edge[:,:2] += direction*sites[:,3,None]*.39
    outside = rng.uniform([-2000.,-2000.,-4.],[1750.,2400.,4.],(30000,3))
    remote = outside[cKDTree(base[:,:2]).query(outside[:,:2])[0]>2.75]
    # Two sides of every cell plane that cuts the contact zone.
    limits = []
    for axis in (0,1):
        borders = np.round(base[:,axis]/9.)*9.
        near = abs(borders-base[:,axis])<sites[:,3]*.4
        band = base[near].copy()
        band[:,axis] = borders[near]
        offset = np.eye(3)[axis]*.001
        limits.extend((band-offset,band+offset))
    return dict(roots=base,partial=edge,clear=remote,above=base+[0.,0.,12.],
                sand=base[::8],rain=base[::8],**{f'border{i}':p for i,p in enumerate(limits)})


def verify(parts,result):
    out = {}
    rows = []
    k = 0
    for key,pos in parts.items():
        v = result[k:k+len(pos)]
        k += len(pos)
        debug,rgb,n,rough = v[:,0],v[:,1],v[:,2],v[:,3,0]
        out[key] = v
        luma = rgb@[.2126,.7152,.0722]
        err = abs(np.linalg.norm(n,axis=1)-1.)
        check(np.isfinite(v).all() and err.max()<1.e-5 and n[:,2].min()>0.,key+' normal')
        check(rgb.min()>=0. and rgb.max()<=1. and rough.min()>=.149 and rough.max()<=1.,key+' response')
        rows.append([key,len(pos),*debug.mean(0),luma.mean(),rough.mean(),err.max()])
    check(len(result)==k,'point ranges')
    check((out['roots'][:,0]==1.).all(),'missed site')
    check((out['above'][:,0]==0.).all() and (out['clear'][:,0]==0.).all(),'unrelated surface')
    check((out['sand'][:,0,2]==0.).all(),'sand')
    check((out['rain'][:,1]<=out['roots'][::8,1]).all(),'wet colour')
    check((out['rain'][:,3,0]<out['roots'][::8,3,0]).all(),'rain response')
    # Independent contact zone reference at radius 0.39. Exclude neighbours
    # that could override the tested site's maximum.
    gap = cKDTree(parts['roots'][:,:2]).query(parts['partial'][:,:2],k=2)[0][:,1]
    diff = abs(out['partial'][gap>1.,0,1]-.5)
    check(diff.max()<.005 and len(diff)>50000,'packed root/radius')
    print('Isolated probes',len(diff),'max contact error at radius .39',diff.max())
    for j in (0,2):
        a,b = out[f'border{j}'],out[f'border{j+1}']
        delta = abs(a[:,0]-b[:,0]).max()
        print('Border pairs',len(a),'max mask change across 2mm',delta)
        check(delta<.04,'lookup seam')
    return rows


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('dxc')
    cli.add_argument('folder',type=Path)
    cli.add_argument('--historical-lookup',action='store_true',help='use the separately verified old lookup in folder')
    opt = cli.parse_args()
    with patch.dict(sys.modules,unreal=Mock()):
        body = runpy.run_path('Content/Python/make_materials.py')['GROUND']
    code = compile_ground(opt.dxc,body)
    parts = samples(opt.folder)
    total = sum(map(len,parts.values()))
    textures = resources(opt.folder/ASSET.name if opt.historical_lookup else ASSET)
    points = np.zeros((total*4+len(textures),7),dtype=np.float32)
    points[:,6] = 1.
    k = 0
    for key,pos in parts.items():
        stop = k+len(pos)*4
        points[k:stop:4,:3] = pos*100.
        points[k+1:stop:4,:3] = (0.,.3,float(key=='sand'))
        points[k+2:stop:4,0] = float(key=='rain')
        k = stop
    points[k:,:3] = textures
    with ExitStack() as stack:
        run = dispatch(stack,code,len(points))
        result = run(points,[total]+[0.]*26,[0.]*3)[:total*4].reshape(total,4,3)
    rows = verify(parts,result)
    with (opt.folder/'Dispatch.csv').open('w',encoding='utf-8',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow('set samples cover contact litter albedo_luma roughness max_normal_error'.split())
        writer.writerows(rows)
    print('Ground probes',total)


if __name__=='__main__':
    main()
