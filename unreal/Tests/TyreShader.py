"""Check TYRE_CONTACT and RIM_CONTACT with standalone DXC. This does not build the UE material graph."""
import runpy
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

materials = Path(__file__).resolve().parents[1] / "Content/Python/make_materials.py"
with patch.dict(sys.modules, {"unreal": Mock()}):
    codes = runpy.run_path(str(materials))
for key in ("TYRE_CONTACT", "RIM_CONTACT", "WHEEL_CONTACT"):
    assert codes[key].count("atan2(")==1,key
source = """
cbuffer Params : register(b0) { float4 cpd; float rim; float3 up; float3 bead; float3 dent, dent2, dent3, dent4; float4 second;  };
#if STAMP
cbuffer Footprint : register(b1) { float4 plane; float weight, trail, heel, reboundCPD; };
#endif
float3 WPO(float3 LocalCM, float3 UpAxis, float Stamped, float InkCM,
           float DropCM, float TearAmount, float TearAngle, float TearSide, float FlangeCM,
           float BeadShift, float BeadAngle, float BeadArc, float RimDentCM, float RimAngle, float RimArc,
           float RimDentCM2, float RimAngle2, float RimArc2,
           float RimDentCM3, float RimAngle3, float RimArc3,
           float RimDentCM4, float RimAngle4, float RimArc4,
           float PatchX,float PatchY,float PatchZ,float PatchHeight,float PatchWeight,float PatchTrail,float PatchHeel,float PatchRebound,
           float SecondTearAmount,float SecondTearAngle,float ArchX,float ArchZ,float2 TreadUV)
{
""" + codes["TYRE_CONTACT"] + """
}
float4 main(float3 p : POSITION, float2 uv : TEXCOORD0) : SV_Position
{
#if STAMP
    float4 n = plane;
    float w = weight, mt = trail, patchHeel = heel, freeWeight = reboundCPD;
#else
    float4 n = 0.;
    float w = 0., mt = 0., patchHeel = 0., freeWeight = 0.;
#endif
    float3 delta = WPO(p,up,STAMP,INK,cpd.x,cpd.y,cpd.z,cpd.w,rim,bead.x,bead.y,bead.z,dent.x,dent.y,dent.z,
                          dent2.x,dent2.y,dent2.z,dent3.x,dent3.y,dent3.z,dent4.x,dent4.y,dent4.z,n.x,n.y,n.z,n.w,w,mt,patchHeel,freeWeight,second.x,second.y,second.z,second.w,uv);
    return float4(p+delta,1.);
}
"""
rim = """
cbuffer Params : register(b0) { float side; float flange; float3 dent, dent2, dent3, dent4; };
float3 WPO(float3 LocalCM, float TearSide, float FlangeCM, float RimDentCM, float RimAngle, float RimArc,
           float RimDentCM2, float RimAngle2, float RimArc2,
           float RimDentCM3, float RimAngle3, float RimArc3,
           float RimDentCM4, float RimAngle4, float RimArc4)
{
""" + codes["RIM_CONTACT"] + """
}
float4 main(float3 p : POSITION) : SV_Position
{
    return float4(p + WPO(p,side,flange,dent.x,dent.y,dent.z,
                          dent2.x,dent2.y,dent2.z,dent3.x,dent3.y,dent3.z,dent4.x,dent4.y,dent4.z),1.);
}
"""
wheel = (rim.replace(codes["RIM_CONTACT"], codes["WHEEL_CONTACT"])
         .replace("WPO(float3", "WPO(float AnchorAlpha, float3")
         .replace("POSITION)", "POSITION, float4 tint : COLOR0)")
         .replace("WPO(p,", "WPO(tint.a,p,"))
finish = """
#define PIXELSHADER 1
#define RAYTRACINGSHADER 0
#define P35_TYRE 1
float finish(float3 LocalCM, float3 Axis, float2 UV0, float4 Pigment,
             float SourceRough, float SourceMetal, float AnchorAlpha, out float3 MouldSlope)
{
""" + codes["FITTING_FINISH"] + codes["MOULD_FINISH"] + """
}
float4 main(float3 p : TEXCOORD0, float3 n : TEXCOORD1, float2 uv : TEXCOORD2,
            float4 tint : COLOR0, float2 rm : TEXCOORD3) : SV_Target
{
    float3 slope;
    float rough = finish(p,n,uv,tint,rm.x,rm.y,tint.a,slope);
    return float4(slope,rough);
}
"""
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    shader = root / "tyre.hlsl"
    for material, stamp, ink in (("StockTyre", 1, 0), ("Tyre", 0, 0), ("TyrePrint", 0, .085), ("Rim", 0, 0),
                                  ("StockWheel", 0, 0), ("Finish", 0, 0)):
        shader.write_text({"Rim":rim, "StockWheel":wheel, "Finish":finish}.get(material, source), encoding="utf8")
        for profile in (("ps_6_0", "ps_6_6") if material == "Finish" else ("vs_6_0", "vs_6_6")):
            subprocess.run([sys.argv[1] if len(sys.argv)>1 else "dxc", "-T", profile, "-E", "main",
                            "-WX", "-O3", "-HV", "2021", f"-DSTAMP={stamp}", f"-DINK={ink}",
                            "-Fo", str(root / "tyre.dxil"), str(shader)], check=True)
            print(material, profile, (root / "tyre.dxil").stat().st_size, "bytes")
