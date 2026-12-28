"""Exercise the actual UE Python import paths with recording doubles, without an editor.
Run from unreal/ with restored content. No writes to the asset tree.
"""
from pathlib import Path
import runpy
import shutil
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

DATA = Path('Content/PosadkaData')
SCRIPT = 'Content/Python/make_materials.py'


class Item:
    def __init__(self, name=''):
        self.name = name

    def set_editor_property(self, name, value):
        setattr(self, name, value)

    def get_name(self):
        return self.name

    def get_path_name(self):
        return self.path


class Task(Item):
    def get_objects(self):
        obj = Item(self.destination_name)
        obj.path = f'{self.destination_path}/{obj.name}.{obj.name}'
        return [obj]


class Import(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.ue = Mock(Texture2D=Item, Material=Item, MaterialInstanceConstant=Item,
                      AssetImportTask=Task, CustomInput=Item)
        with patch.dict(sys.modules, unreal=cls.ue):
            cls.m = runpy.run_path(SCRIPT)['main'].__globals__
        cls.rows = cls.m['read_manifest'](DATA)

    def setUp(self):
        self.ue.reset_mock()
        self.graph = self.m['GRAPH']
        self.graph.create_material_expression.side_effect = lambda mat, kind, *_: Item(kind)
        self.assets = self.m['ASSETS']
        self.assets.does_asset_exist.return_value = False
        self.assets.set_metadata_tag.side_effect = lambda item, _, stamp: setattr(item, 'stamp', stamp)
        self.assets.get_metadata_tag.side_effect = lambda item, _: item.stamp
        self.tools = Mock()
        self.tools.create_asset.side_effect = lambda name, *_: Item(name)

    def test_ownership(self):
        m = self.m
        street = set()
        roads, landscape = m['outdoor_indices'](DATA, self.rows, street)
        self.assertEqual((len(roads), len(street)), (3, 22))
        self.assertEqual(landscape, {57:'Canopy', 62:'Spruce', 78:'Ground', 194:'Meadow'})
        self.assertNotIn(62, m['crash_indices'](DATA, self.rows))
        models = {p.stem for p in (DATA/'meshes').glob('*.p35') if 62 in m['mesh_indices'](p, self.rows)}
        self.assertEqual(models, set(m['SPRUCE_MODELS']))
        for index, edits in ((62, dict(canopy=True)), (62, dict(normal='n_other')),
                             (57, dict(base=self.rows[62]['base']))):
            with self.subTest(index=index, edits=edits), self.assertRaises(ValueError):
                rows = self.rows.copy()
                rows[index] = dict(rows[index], **edits)
                m['outdoor_indices'](DATA, rows)
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            (root/'meshes').mkdir()
            self.assertIsNone(m['spruce_index'](root, self.rows))
            for name in ('nature_8', 'garage'):
                shutil.copyfile(DATA/'meshes/nature_8.p35', root/'meshes'/(name+'.p35'))
            with self.assertRaisesRegex(ValueError, 'garage.p35'):
                m['outdoor_indices'](root, self.rows)

    def test_texture(self):
        ue = self.ue
        name = self.rows[62]['base']
        birch = self.rows[57]['base']
        with tempfile.TemporaryDirectory() as folder, patch.dict(self.m, RIM_UI={}):
            root = Path(folder)
            for key in (name, birch):
                shutil.copyfile(DATA/'textures'/(key+'.png'), root/(key+'.png'))

            def ingest():
                return self.m['import_textures'](root, self.tools, spruce={name}, canopy={birch})

            textures = ingest()
            tree = textures[name]
            self.assertTrue(tree.srgb and tree.do_scale_mips_for_alpha_coverage)
            self.assertFalse(tree.compression_no_alpha)
            self.assertEqual(tree.power_of_two_mode, ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
            self.assertEqual(tree.compression_settings, ue.TextureCompressionSettings.TC_BC7)
            self.assertEqual(tree.mip_gen_settings, ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            self.assertEqual(tree.address_x, ue.TextureAddress.TA_CLAMP)
            self.assertEqual(tree.address_y, ue.TextureAddress.TA_CLAMP)
            self.assertTrue(tree.stamp.startswith('spruce-bc7-v1-0.33-'))
            self.assertFalse(hasattr(textures[birch], 'power_of_two_mode'))
            for threshold in (.33, .30):
                ue.Vector4.assert_any_call(0., 0., 0., threshold)
            self.assets.does_asset_exist.return_value = True
            self.assets.load_asset.side_effect = lambda key: textures[Path(key).name]
            self.assertEqual(textures, ingest())
            self.tools.import_asset_tasks.assert_called_once()
            tree.stamp = 'png-v1-old'
            self.assertIsNot(ingest()[name], tree)
            self.assertEqual(len(self.tools.import_asset_tasks.call_args.args[0]), 1)
            (root/(name+'.png')).write_bytes(b'bad size')
            with self.assertRaisesRegex(ValueError, '640'):
                ingest()

    def test_bark(self):
        m, ue, graph = self.m, self.ue, self.graph
        row = self.rows[61]
        owners = {p.stem for p in (DATA/'meshes').glob('*.p35') if 61 in m['mesh_indices'](p, self.rows)}
        self.assertEqual(owners - {p for p in owners if p.startswith('detail_')}, set(m['SPRUCE_MODELS']))
        self.assertEqual(len(owners), 13)
        self.assertNotIn(61, m['outdoor_indices'](DATA, self.rows)[1])
        maps = {row[field]:Item(row[field]) for field in ('base', 'normal')}
        weather = Item('MPC_Weather')
        m['build_spruce_bark'](DATA, self.rows, maps, self.tools, weather, False)
        instance, parent = graph.set_material_instance_parent.call_args.args
        self.assertEqual((instance.name, parent.name), ('MI_SpruceBark', 'M_SpruceBark'))
        self.assertEqual(parent.blend_mode, ue.BlendMode.BLEND_OPAQUE)
        self.assertTrue(parent.tangent_space_normal and parent.used_with_instanced_static_meshes)
        self.assertFalse(parent.two_sided)
        outputs = {p:(item, output) for (item, output, p), _ in graph.connect_material_property.call_args_list}
        links = {(dst, pin):(src, out) for (src, out, dst, pin), _ in graph.connect_material_expressions.call_args_list}
        prop = ue.MaterialProperty
        self.assertEqual(set(outputs), {prop.MP_BASE_COLOR, prop.MP_ROUGHNESS, prop.MP_NORMAL})
        finish, name = outputs[prop.MP_NORMAL]
        self.assertEqual(name, 'BarkNormal')
        self.assertEqual(finish.code, m['SPRUCE_BARK'])
        self.assertIs(links[outputs[prop.MP_ROUGHNESS][0], ''][0], finish)
        self.assertTrue(outputs[prop.MP_ROUGHNESS][0].a)
        self.assertIs(links[outputs[prop.MP_BASE_COLOR][0], ''][0], finish)
        self.assertIs(links[finish, 'Wetness'][0].collection, weather)
        vertex = links[finish, 'Pigment'][0]
        self.assertEqual(vertex.name, ue.MaterialExpressionAppendVector)
        masks, alpha = links[vertex, 'B']
        self.assertEqual(alpha, 'A')
        self.assertEqual(masks.name, ue.MaterialExpressionVertexColor)
        self.assertIs(links[links[vertex, 'A'][0], ''][0], masks)
        self.assertEqual(links[finish, 'NormalMap'][0].sampler_type, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        for field, pin in (('base', 'BaseMap'), ('normal', 'NormalMap')):
            self.assertIs(links[finish, pin][0].texture, maps[row[field]])
            graph.set_material_instance_texture_parameter_value.assert_any_call(instance, pin, maps[row[field]])
        graph.set_material_instance_scalar_parameter_value.assert_called_once_with(instance, 'Roughness', .9)
        ue.log.assert_any_call('POSADKA_SPRUCE_BARK_OK instances=1')
        rows = self.rows.copy()
        rows[61] = dict(row, normal='')
        with self.assertRaisesRegex(ValueError, 'MI_61'):
            m['build_spruce_bark'](DATA, rows, maps, self.tools, weather, False)
        with patch.dict(m, mesh_indices=lambda *_:{61, 57}), self.assertRaisesRegex(ValueError, 'nature_8'):
            m['build_spruce_bark'](DATA, self.rows, maps, self.tools, weather, False)

    def test_graph(self):
        m, ue, graph = self.m, self.ue, self.graph
        row = self.rows[62]
        image = Item(row['base'])
        weather = Item('MPC_Weather')
        parent = m['build_landscape']('Spruce', self.tools, weather, False, {'base':image})
        self.assertEqual(parent.name, 'M_Spruce')
        self.assertEqual(parent.shading_model, ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        self.assertTrue(parent.two_sided and parent.used_with_instanced_static_meshes)
        self.assertEqual(parent.max_world_position_offset_displacement, 4.)
        self.assertEqual(parent.opacity_mask_clip_value, .33)
        outputs = {p:item for (item, _, p), _ in graph.connect_material_property.call_args_list}
        links = {(dst, pin):(src, out) for (src, out, dst, pin), _ in graph.connect_material_expressions.call_args_list}
        prop = ue.MaterialProperty
        wind = outputs[prop.MP_WORLD_POSITION_OFFSET]
        self.assertEqual(wind.code, m['SPRUCE_WIND'])
        self.assertEqual(links[wind, 'Seconds'][0].name, ue.MaterialExpressionTime)
        color = outputs[prop.MP_BASE_COLOR]
        tint = links[color, ''][0]
        self.assertEqual(tint.code, m['SPRUCE_TINT'])
        self.assertIs(links[outputs[prop.MP_ROUGHNESS], ''][0], tint)
        self.assertTrue(outputs[prop.MP_ROUGHNESS].a)
        self.assertIs(links[tint, 'Wetness'][0].collection, weather)
        self.assertEqual(links[tint, 'Wetness'][0].parameter_name, 'RoadWetness')
        self.assertIs(links[outputs[prop.MP_SUBSURFACE_COLOR], 'A'][0], color)
        ue.LinearColor.assert_called_once_with(.31, .45, .25, 1.)
        cut = outputs[prop.MP_OPACITY_MASK]
        sample, channel = links[cut, 'A']
        self.assertIs(sample.texture, image)
        self.assertEqual(channel, 'A')
        self.assertIs(links[links[tint, 'Pigment'][0], 'B'][0], sample)
        self.assertEqual(links[cut, 'B'][0].parameter_name, 'Opacity')
        graph.recompile_material.assert_called_once_with(parent)
        m['build_instance'](62, row, parent, {image.name:image}, self.tools, landscape='Spruce')
        instance = graph.set_material_instance_parent.call_args.args[0]
        self.assertEqual(instance.name, 'MI_62')
        graph.set_material_instance_parent.assert_called_once_with(instance, parent)
        graph.set_material_instance_texture_parameter_value.assert_called_once_with(instance, 'BaseMap', image)
        for key in ('Roughness', 'Opacity'):
            graph.set_material_instance_scalar_parameter_value.assert_any_call(instance, key, row[key.lower()])
        self.assertEqual(graph.set_material_instance_scalar_parameter_value.call_count, 2)


if __name__ == '__main__':
    unittest.main(verbosity=2)
