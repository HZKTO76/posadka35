"""Validate the Kubena graph and texture policies with recording doubles."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import FenceMaterial
from SpruceMaterial import Item,DATA


class Kubena(unittest.TestCase):
    script='Content/Python/make_materials.py'
    setUp=FenceMaterial.Fence.setUp

    def test_material(self):
        ue,g=self.ue,self.graph
        wet=Item('MPC_Weather')
        expected=self.rows[167].copy()
        self.m['build_kubena'](DATA,self.rows,self.tools,wet,False)
        self.assertEqual(self.rows[167],expected)
        instance,parent=g.set_material_instance_parent.call_args.args
        self.assertEqual((instance.name,parent.name),('MI_Kubena','M_Kubena'))
        self.assertEqual(parent.blend_mode,ue.BlendMode.BLEND_TRANSLUCENT)
        self.assertEqual(parent.translucency_lighting_mode,ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
        self.assertTrue(parent.tangent_space_normal and not parent.two_sided)
        prop=ue.MaterialProperty
        outputs={p:(node,out) for (node,out,p),_ in g.connect_material_property.call_args_list}
        finish=outputs[prop.MP_BASE_COLOR][0]
        self.assertEqual(finish.code,self.m['KUBENA'])
        self.assertEqual(outputs[prop.MP_OPACITY],(finish,'RiverOpacity'))
        self.assertEqual(outputs[prop.MP_NORMAL],(finish,'RiverNormal'))
        self.assertEqual(outputs[prop.MP_ROUGHNESS],(finish,'RiverRough'))
        self.assertAlmostEqual(outputs[prop.MP_SPECULAR][0].r*.08,((1.333-1.)/(1.333+1.))**2,delta=.00004)
        pins={pin:src for (src,_,dst,pin),_ in g.connect_material_expressions.call_args_list if dst==finish}
        self.assertEqual(pins['GameSeconds'].name,ue.MaterialExpressionTime)
        self.assertIs(pins['Rain'].collection,wet)
        self.assertEqual(pins['Rain'].parameter_name,'RainAmount')
        self.assertEqual(pins['UV0'].coordinate_index,0)
        for key in ['KubenaFlow','KubenaDepth']:
            expr=pins[key]
            self.assertEqual(expr.sampler_type,ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            t=expr.texture
            self.assertEqual(t.compression_settings,ue.TextureCompressionSettings.TC_BC7)
            self.assertFalse(t.virtual_texture_streaming or t.flip_green_channel or t.srgb)
            mode=ue.TextureAddress.TA_WRAP if key=='KubenaFlow' else ue.TextureAddress.TA_CLAMP
            self.assertEqual((t.address_x,t.address_y),(mode,mode))
            g.set_material_instance_texture_parameter_value.assert_any_call(instance,key,t)
        g.set_material_instance_scalar_parameter_value.assert_called_once_with(instance,'Roughness',.05)

    def test_source(self):
        with tempfile.TemporaryDirectory() as tmp:
            self.m['build_kubena'](Path(tmp),self.rows,self.tools,None,False)
            self.tools.create_asset.assert_not_called()
            with self.assertRaises(FileNotFoundError):
                self.m['import_textures'](Path(tmp),self.tools,kubena=True)
        with patch.dict(self.m,mesh_indices=lambda *_:{77}):
            with self.assertRaisesRegex(ValueError,'detail_73'):
                self.m['build_kubena'](DATA,self.rows,self.tools,None,False)
        self.tools.import_asset_tasks.assert_not_called()


if __name__=='__main__':
    unittest.main(verbosity=2)
