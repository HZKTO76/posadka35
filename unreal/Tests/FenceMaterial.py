"""MI_Fence import and node wiring, with recording doubles instead of UE.
From unreal/: python3 -B Tests/FenceMaterial.py [--script ... --maps ...]
"""
from argparse import ArgumentParser
from pathlib import Path
import runpy
import shutil
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

from SpruceMaterial import DATA, Item, Task


class Fence(unittest.TestCase):
    script = 'Content/Python/make_materials.py'
    maps = Path('Content/Python/Fence')

    def setUp(self):
        self.ue = Mock(Texture2D=Item, Material=Item, MaterialInstanceConstant=Item,
                       AssetImportTask=Task, CustomInput=Item, CustomOutput=Item)
        with patch.dict(sys.modules,unreal=self.ue):
            self.m = runpy.run_path(self.script)['main'].__globals__
        self.rows = self.m['read_manifest'](DATA)
        self.graph = self.m['GRAPH']
        self.graph.create_material_expression.side_effect = lambda mat, kind, *_: Item(kind)
        self.assets = self.m['ASSETS']
        self.assets.does_asset_exist.return_value = False
        self.assets.set_metadata_tag.side_effect = lambda item, _, stamp: setattr(item, 'stamp', stamp)
        self.assets.get_metadata_tag.side_effect = lambda item, _: item.stamp
        self.tools = Mock()
        self.tools.create_asset.side_effect = lambda name, *_: Item(name)

    def test_texture(self):
        ue = self.ue
        def load():
            return self.m['import_textures'](self.maps, self.tools, fence=True)
        maps = load()
        self.assertEqual(set(maps),{'FenceBase','FenceNormal'})
        for name,tex in maps.items():
            normal = name=='FenceNormal'
            fmt = ue.TextureCompressionSettings
            self.assertEqual(tex.srgb,not normal)
            self.assertEqual(tex.flip_green_channel,normal)
            self.assertFalse(tex.compression_no_alpha or tex.virtual_texture_streaming)
            self.assertFalse(tex.do_scale_mips_for_alpha_coverage)
            self.assertEqual(tex.compression_settings,fmt.TC_NORMALMAP if normal else fmt.TC_BC7)
            self.assertEqual(tex.mip_gen_settings,ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            self.assertEqual(tex.address_x,ue.TextureAddress.TA_WRAP)
            self.assertEqual(tex.address_y,ue.TextureAddress.TA_CLAMP)
            self.assertTrue(tex.stamp.startswith('fence-bc-v1-'))
        self.assets.does_asset_exist.return_value = True
        self.assets.load_asset.side_effect = lambda key: maps[Path(key).name]
        self.assertEqual(maps,load())
        self.tools.import_asset_tasks.assert_called_once()
        maps['FenceNormal'].stamp = 'old'
        self.assertIsNot(load()['FenceNormal'],maps['FenceNormal'])
        self.assertEqual(len(self.tools.import_asset_tasks.call_args.args[0]),1)

    def test_invalid(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            def load():
                self.m['import_textures'](folder,self.tools,fence=True)
            with self.assertRaises(FileNotFoundError):
                load()
            for bad in ('FenceBase','FenceNormal'):
                for name in ('FenceBase','FenceNormal'):
                    shutil.copyfile(self.maps/(name+'.png'),folder/(name+'.png'))
                path = folder/(bad+'.png')
                data = bytearray(path.read_bytes())
                data[25] = 2 if bad=='FenceBase' else 6
                path.write_bytes(data)
                with self.assertRaisesRegex(ValueError,bad):
                    load()
            self.tools.import_asset_tasks.assert_not_called()

    def test_graph(self):
        m,ue,graph = self.m,self.ue,self.graph
        weather = Item('MPC_Weather')
        expected = self.rows[79].copy()
        maps = m['import_textures'](self.maps,self.tools,fence=True)
        with patch.dict(m,import_textures=Mock(return_value=maps)):
            m['build_fence'](DATA,self.rows,self.tools,weather,False)
            m['import_textures'].assert_called_once_with(DATA.parent/'Python/Fence',self.tools,fence=True)
        self.assertEqual(self.rows[79],expected)
        instance,parent = graph.set_material_instance_parent.call_args.args
        self.assertEqual((instance.name,parent.name),('MI_Fence','M_Fence'))
        self.assertEqual(parent.blend_mode,ue.BlendMode.BLEND_OPAQUE)
        self.assertTrue(parent.tangent_space_normal)
        self.assertFalse(parent.two_sided)
        outputs = {p:(item,output) for (item,output,p),_ in graph.connect_material_property.call_args_list}
        prop = ue.MaterialProperty
        finish = outputs[prop.MP_BASE_COLOR][0]
        self.assertEqual(finish.code,m['FENCE'])
        self.assertEqual(outputs,{prop.MP_BASE_COLOR:(finish,''),prop.MP_NORMAL:(finish,'FenceNormal'),
                                  prop.MP_ROUGHNESS:(finish,'FenceRough'),prop.MP_METALLIC:(finish,'FenceMetal')})
        pins = {pin:(src,out) for (src,out,dst,pin),_ in graph.connect_material_expressions.call_args_list
                if dst==finish}
        self.assertIs(pins['Wetness'][0].collection,weather)
        self.assertEqual(pins['Wetness'][0].parameter_name,'RoadWetness')
        self.assertEqual(pins['Role'],(pins['Tint'][0],'A'))
        self.assertEqual(pins['Role'][0].name,ue.MaterialExpressionVertexColor)
        self.assertEqual(pins['SheetRough'],(pins['Pigment'][0],'A'))
        for pin,name,param in [('Pigment','FenceBase','BaseMap'),('TangentNormal','FenceNormal','NormalMap')]:
            expr = pins[pin][0]
            fmt = ue.MaterialSamplerType
            kind = fmt.SAMPLERTYPE_COLOR if pin=='Pigment' else fmt.SAMPLERTYPE_NORMAL
            self.assertEqual(expr.name,ue.MaterialExpressionTextureSampleParameter2D)
            self.assertEqual(expr.sampler_type,kind)
            self.assertEqual(expr.const_coordinate,0)
            self.assertIs(expr.texture,maps[name])
            graph.set_material_instance_texture_parameter_value.assert_any_call(instance,param,maps[name])
        graph.set_material_instance_scalar_parameter_value.assert_called_once_with(instance,'Roughness',.45)
        ue.log.assert_any_call('POSADKA_FENCE_OK instances=1')

    def test_ownership(self):
        m = self.m
        street = set()
        m['outdoor_indices'](DATA,self.rows,street)
        self.assertIn(79,street)
        with tempfile.TemporaryDirectory() as folder:
            m['build_fence'](Path(folder),self.rows,self.tools,None,False)
        self.tools.create_asset.assert_not_called()
        with patch.dict(m,mesh_indices=lambda path,_:{79} if path.stem=='detail_15' else {80}):
            with self.assertRaisesRegex(ValueError,'detail_34'):
                m['build_fence'](DATA,self.rows,self.tools,None,False)
        swapped = self.rows.copy()
        swapped[79] = dict(swapped[79],type='Glass')
        with self.assertRaisesRegex(ValueError,'MI_79'):
            m['build_fence'](DATA,swapped,self.tools,None,False)
        self.tools.import_asset_tasks.assert_not_called()


if __name__=='__main__':
    cli = ArgumentParser(description=__doc__)
    cli.add_argument('--script',default=Fence.script)
    cli.add_argument('--maps',type=Path,default=Fence.maps)
    options = cli.parse_args()
    Fence.script,Fence.maps = options.script,options.maps
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(Fence)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise SystemExit(1)
