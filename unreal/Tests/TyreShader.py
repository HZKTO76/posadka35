"""Check TYRE_CONTACT and RIM_CONTACT with standalone DXC. This does not build the UE material graph."""
import ast
from pathlib import Path
import subprocess
import sys
import tempfile

materials = Path(__file__).resolve().parents[1] / "Content/Python/make_materials.py"
codes = {node.targets[0].id: ast.literal_eval(node.value)
         for node in ast.parse(materials.read_text(encoding="utf8")).body
         if isinstance(node, ast.Assign) and isinstance(node.targets[0], ast.Name)
         and node.targets[0].id in ("TYRE_CONTACT", "RIM_CONTACT")}
source = """
cbuffer Params : register(b0) { float4 cpd; float rim; float3 up; float3 bead; float3 dent; };
float3 WPO(float3 LocalCM, float3 UpAxis, float Stamped, float InkCM,
           float DropCM, float TearAmount, float TearAngle, float TearSide, float FlangeCM,
           float BeadShift, float BeadAngle, float BeadArc, float RimDentCM, float RimAngle, float RimArc)
{
""" + codes["TYRE_CONTACT"] + """
}
float4 main(float3 p : POSITION) : SV_Position
{
    return float4(p + WPO(p,up,STAMP,INK,cpd.x,cpd.y,cpd.z,cpd.w,rim,bead.x,bead.y,bead.z,dent.x,dent.y,dent.z),1.);
}
"""
rim = """
cbuffer Params : register(b0) { float side; float flange; float3 dent; };
float3 WPO(float3 LocalCM, float TearSide, float FlangeCM, float RimDentCM, float RimAngle, float RimArc)
{
""" + codes["RIM_CONTACT"] + """
}
float4 main(float3 p : POSITION) : SV_Position
{
    return float4(p + WPO(p,side,flange,dent.x,dent.y,dent.z),1.);
}
"""
with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    shader = root / "tyre.hlsl"
    for material, stamp, ink in (("StockTyre", 1, 0), ("Tyre", 0, 0), ("TyrePrint", 0, .085), ("Rim", 0, 0)):
        shader.write_text(rim if material == "Rim" else source, encoding="utf8")
        for profile in ("vs_6_0", "vs_6_6"):
            subprocess.run([sys.argv[1] if len(sys.argv)>1 else "dxc", "-T", profile, "-E", "main",
                            "-WX", "-O3", "-HV", "2021", f"-DSTAMP={stamp}", f"-DINK={ink}",
                            "-Fo", str(root / "tyre.dxil"), str(shader)], check=True)
            print(material, profile, (root / "tyre.dxil").stat().st_size, "bytes")
