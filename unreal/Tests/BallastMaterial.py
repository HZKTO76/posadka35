"""Recording tests of the Unreal import graph and ballast-only MI. No engine required."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import FenceMaterial as fence
from SpruceMaterial import DATA, Item


class Ballast(unittest.TestCase):
    script='Content/Python/make_materials.py'
    maps=Path('Content/Python/Ballast')
    setUp=fence.Fence.setUp

    def test_sources(self):
        ue=self.ue
        load=lambda: self.m['import_textures'](self.maps,self.tools,ballast=True)
        maps=load()
        self.assertEqual(set(maps),{'BallastBase','BallastNormal'})
        for name,texture in maps.items():
            fmt=ue.TextureCompressionSettings
            self.assertEqual(texture.srgb,name.endswith('Base'))
            self.assertFalse(texture.flip_green_channel or texture.do_scale_mips_for_alpha_coverage)
            self.assertFalse(texture.compression_no_alpha or texture.virtual_texture_streaming)
            self.assertEqual(texture.compression_settings,fmt.TC_NORMALMAP if name.endswith('Normal') else fmt.TC_BC7)
            self.assertEqual(texture.mip_gen_settings,ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            mode=ue.TextureAddress.TA_WRAP
            self.assertEqual((texture.address_x,texture.address_y),(ue.TextureAddress.TA_WRAP,mode))
        self.assets.does_asset_exist.return_value=True
        self.assets.load_asset.side_effect=lambda key:maps[Path(key).name]
        self.assertEqual(load(),maps)
        self.tools.import_asset_tasks.assert_called_once()

    def test_graph(self):
        rows,ue,graph=self.rows,self.ue,self.graph
        expected=rows[75].copy()
        wet=Item('MPC_Weather')
        self.m['build_ballast'](DATA,rows,self.tools,wet,False)
        self.assertEqual(rows[75],expected)
        mi,parent=graph.set_material_instance_parent.call_args.args
        self.assertEqual((mi.name,parent.name),('MI_Ballast','M_Ballast'))
        self.assertEqual(parent.blend_mode,ue.BlendMode.BLEND_OPAQUE)
        self.assertTrue(parent.tangent_space_normal and not parent.two_sided)
        output={p:(item,out) for (item,out,p),_ in graph.connect_material_property.call_args_list}
        prop=ue.MaterialProperty
        finish=output[prop.MP_BASE_COLOR][0]
        self.assertEqual(finish.code,self.m['BALLAST'])
        self.assertEqual(output,{prop.MP_BASE_COLOR:(finish,''),prop.MP_NORMAL:(finish,'BallastNormalTS'),
                                 prop.MP_ROUGHNESS:(finish,'BallastRough')})
        pins={k:src for (src,_,dst,k),_ in graph.connect_material_expressions.call_args_list if dst==finish}
        self.assertEqual(pins['UV0'].coordinate_index,0)
        self.assertEqual(pins['Wetness'].parameter_name,'RoadWetness')
        self.assertIs(pins['Wetness'].collection,wet)
        self.assertEqual(len(pins),6)
        self.assertEqual(pins['Tint'].name,ue.MaterialExpressionVertexColor)
        for name in self.m['BALLAST_MAPS'].values():
            obj=pins[name]
            sam=ue.MaterialSamplerType
            kind=sam.SAMPLERTYPE_NORMAL if name.endswith('Normal') else sam.SAMPLERTYPE_COLOR
            self.assertEqual(obj.sampler_type,kind)
            self.assertEqual(obj.name,ue.MaterialExpressionTextureObjectParameter)
            self.assertEqual(obj.parameter_name,name)
            graph.set_material_instance_texture_parameter_value.assert_any_call(mi,name,obj.texture)
        graph.set_material_instance_scalar_parameter_value.assert_called_once_with(mi,'Roughness',1.)
        ue.log.assert_any_call('POSADKA_BALLAST_OK instances=1')

    def test_legacy_export(self):
        rows=[{k:v for k,v in row.items() if k!='roadSurface'} for row in self.rows]
        with patch.dict(rows[75],normal='n_unrelated'):
            with self.assertRaisesRegex(ValueError,'city_39'):
                self.m['build_ballast'](DATA,rows,self.tools,None,False)
        self.m['build_ballast'](DATA,rows,self.tools,Item('MPC_Weather'),False)
        self.ue.log.assert_any_call('POSADKA_BALLAST_OK instances=1')

    def test_wrong_inputs(self):
        with tempfile.TemporaryDirectory() as folder:
            self.m['build_ballast'](Path(folder),self.rows,self.tools,None,False)
            self.tools.create_asset.assert_not_called()
            with self.assertRaises(FileNotFoundError):
                self.m['import_textures'](Path(folder),self.tools,ballast=True)
            for name in self.m['BALLAST_MAPS'].values():
                (Path(folder)/(name+'.png')).write_bytes((self.maps/(name+'.png')).read_bytes()[:64])
            (Path(folder)/'BallastBase.png').write_bytes(b'bad')
            with self.assertRaisesRegex(ValueError,'BallastBase'):
                self.m['import_textures'](Path(folder),self.tools,ballast=True)
        with patch.dict(self.m,mesh_indices=lambda *_:{79}):
            with self.assertRaisesRegex(ValueError,'city_39'):
                self.m['build_ballast'](DATA,self.rows,self.tools,None,False)
        with patch.dict(self.rows[75],roadSurface='road'):
            with self.assertRaisesRegex(ValueError,'city_39'):
                self.m['build_ballast'](DATA,self.rows,self.tools,None,False)
        self.tools.import_asset_tasks.assert_not_called()


if __name__=='__main__':
    unittest.main(verbosity=2)
