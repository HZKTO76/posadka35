"""From unreal/: python3 -B Tests/ForestShader.py /path/to/dxc
UE custom expression in isolation and API recording doubles. No engine or GPU.
"""
from argparse import ArgumentParser
from pathlib import Path
import runpy
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch
from ForestCells import ASSET, WORLD
from SpruceMaterial import Import, Item

PREAMBLE = """
#define Texture2DSampleLevel(tex,s,uv,lod) tex.SampleLevel(s,uv,lod)
#define Texture2DSample(tex,s,uv) tex.Sample(s,uv)
Texture2D BaseMap, YardMap, MudMap, NormalMap, YardNormal, MudNormal, TreeData;
SamplerState BaseMapSampler, NormalMapSampler, TreeDataSampler;
float3 ground(float2 UV0,float3 Region,float3 WorldCM,float Wetness,float SourceRough,
              out float GroundRoughness, out float3 GroundNormal)
{
"""
ENTRY = """
}
float4 main(float3 p:TEXCOORD0, float3 r:TEXCOORD1,float2 uv:TEXCOORD2,float w:TEXCOORD3,
            out float3 n:SV_Target1):SV_Target0
{
    float rough;
    float3 c=ground(uv,r,p,w,1.,rough,n);
    return float4(c,rough);
}
"""


def compile_shader(dxc):
    with patch.dict(sys.modules,unreal=Mock()):
        code = runpy.run_path('Content/Python/make_materials.py')['GROUND']
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)/'floor.hlsl'
        path.write_text(PREAMBLE+code+ENTRY,encoding='utf-8')
        out = path.with_suffix('.dxil')
        for profile in ('ps_6_0','ps_6_6'):
            for ray in (0,1):
                subprocess.run([dxc,'-WX','-O3','-HV','2021','-T',profile,'-E','main','-DPIXELSHADER=1',
                                f'-DRAYTRACINGSHADER={ray}','-Fo',out,path],check=True)
                print(profile,'ray macro',ray,'bytes',out.stat().st_size)


class Forest(Import):
    def test_cells_import(self):
        m,ue = self.m,self.ue
        with tempfile.TemporaryDirectory() as d,patch.dict(m,RIM_UI={}):
            root = Path(d)
            source = root/'PosadkaData/textures'
            source.mkdir(parents=True)
            world = source.parent/'runtime/world.json'
            world.parent.mkdir()
            shutil.copyfile(WORLD,world)
            lookup = root/'Python/Forest'/ASSET.name
            lookup.parent.mkdir(parents=True)
            shutil.copyfile(ASSET,lookup)
            base = self.rows[78]['base']+'.png'
            shutil.copyfile(WORLD.parent.parent/'textures'/base,source/base)
            table = m['import_textures'](source,self.tools,forest=True)
            tex = table[ASSET.stem]
            self.assertTrue(tex.stamp.startswith('tree-cells-v1-'))
            self.assertFalse(tex.srgb or tex.compression_no_alpha or tex.virtual_texture_streaming)
            self.assertTrue(tex.never_stream)
            self.assertEqual(tex.compression_settings,ue.TextureCompressionSettings.TC_EDITOR_ICON)
            self.assertEqual(tex.filter,ue.TextureFilter.TF_NEAREST)
            self.assertEqual(tex.mip_gen_settings,ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            self.assertEqual(tex.address_x,ue.TextureAddress.TA_CLAMP)
            self.assertEqual(tex.address_y,tex.address_x)
            world.write_text('{}',encoding='ascii')
            with self.assertRaisesRegex(ValueError,'ForestCells'):
                m['import_textures'](source,self.tools,forest=True)
            self.tools.import_asset_tasks.assert_called_once()

    def test_floor(self):
        m,ue,graph = self.m,self.ue,self.graph
        images = {k:Item(self.rows[78][k]) for k in m['GROUND_MAPS']}
        images['trees'] = Item(ASSET.stem)
        weather = Item('MPC_Weather')
        parent = m['build_landscape']('Ground',self.tools,weather,False,images)
        self.assertEqual(parent.name,'M_Ground')
        self.assertTrue(parent.tangent_space_normal and not parent.two_sided)
        outputs = {p:(item,out) for (item,out,p),_ in graph.connect_material_property.call_args_list}
        prop = ue.MaterialProperty
        ground = outputs[prop.MP_BASE_COLOR][0]
        self.assertEqual(ground.code,m['GROUND'])
        self.assertEqual(outputs[prop.MP_NORMAL],(ground,'GroundNormal'))
        self.assertEqual(outputs[prop.MP_ROUGHNESS],(ground,'GroundRoughness'))
        links = {pin:src for (src,_,dst,pin),_ in graph.connect_material_expressions.call_args_list if dst==ground}
        self.assertIs(links['Wetness'].collection,weather)
        self.assertEqual(links['WorldCM'].name,ue.MaterialExpressionWorldPosition)
        self.assertIs(links['TreeData'].texture,images['trees'])
        self.assertEqual(links['TreeData'].sampler_type,ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        for field,pin in m['GROUND_MAPS'].items():
            self.assertIs(links[pin].texture,images[field])


if __name__=='__main__':
    cli = ArgumentParser(description=__doc__)
    cli.add_argument('dxc',nargs='?',default='dxc')
    compile_shader(cli.parse_args().dxc)
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Forest)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise SystemExit(1)
