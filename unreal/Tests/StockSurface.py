"""Compile the actual UE Custom node bodies in isolation with DirectX Shader Compiler.

python3 unreal/Tests/StockSurface.py --dxc path/to/dxc
The generated harness is a pixel shader, not an Unreal graph or runtime test.
"""
import argparse
import ast
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Content/Python/make_materials.py"


def cases():
    tree = ast.parse(SOURCE.read_text(encoding="utf-8"))
    code = {node.targets[0].id: node.value.value for node in tree.body
            if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name)
            and isinstance(node.value, ast.Constant)}
    # Use varying inputs to keep derivatives and the grain calculation live.
    for tyre in (0, 1):
        for rays in (0, 1):
            yield f"grain-{tyre}-ray-{rays}", f"""
#define PIXELSHADER 1
#define P35_TYRE {tyre}
#define RAYTRACINGSHADER {rays}
float finish(float3 Pigment, float SourceMetal, float SourceRough, float2 UV0,
             float3 LocalCM, float3 Axis, out float3 MouldSlope)
{{
{code['MOULD_FINISH']}
}}
float4 main(float3 tint:TEXCOORD0, float4 param:TEXCOORD1, float3 pos:TEXCOORD2,
            float3 axis:TEXCOORD3) : SV_Target
{{
    float3 slope;
    float r = finish(tint,param.x,param.y,param.zw,pos,axis,slope);
    return float4(slope,r);
}}
"""
    yield "glass", """
float finish(float BaseOpacity, float Windscreen, float VehicleLens, float SourceRough,
             float3 UnitView, float3 UnitNormal, float3 LocalCM, float3 LocalNormal,
             float2 UV0, float3 GlassColor,
             out float PaneSpecular, out float PaneRoughness, out float3 PrintedColor)
{
""" + code["WINDSCREEN"] + """
}
float4 main(float4 mat:TEXCOORD0,float3 eye:TEXCOORD1,float3 normal:TEXCOORD2,
            float3 pos:TEXCOORD3,float3 axis:TEXCOORD4,float2 uv:TEXCOORD5,
            float3 tint:TEXCOORD6) : SV_Target
{
    float s,r;
    float3 c;
    float a = finish(mat.x,mat.y,mat.z,mat.w,eye,normal,pos,axis,uv,tint,s,r,c);
    return float4(c+s,r+a);
}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dxc", default="dxc")
    args = parser.parse_args()
    with TemporaryDirectory() as temp:
        for name, text in cases():
            src = Path(temp) / f"{name}.hlsl"
            src.write_text(text, encoding="utf-8")
            subprocess.run([args.dxc, "-T", "ps_6_6", "-E", "main", "-WX", "-HV", "2021",
                            "-Fo", str(src.with_suffix(".dxil")), str(src)], check=True)
            print(f"{name} OK")


if __name__ == "__main__":
    main()
