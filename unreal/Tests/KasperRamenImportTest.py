"""Run from unreal/ with python3 Tests/KasperRamenImportTest.py.

Run the real make_materials importer on generated RGB8 atlases using the
shared UE graph recorder. This checks the import requests, not GPU output.
"""
import hashlib
from pathlib import Path
import shutil
import unittest

from PIL import Image

from MaterialInventory import mock


RAMEN = '/Game/Posadka/Kasper/Ramen/'
KEYS = ('body', 'body_n')


class RamenImport(unittest.TestCase):
    def setUp(self):
        f = self.fixture = mock['MaterialImportTest']()
        f.setUp()
        self.addCleanup(f.doCleanups)
        f.write_hero()
        root = f.source
        shutil.copytree(root/'hero', root/'kasper')
        (root/'runtime').mkdir(exist_ok=True)
        for name in ('kasper', 'kasper_melange', 'kasper_ramen'):
            (root/'runtime'/(name+'.rig')).touch()
        (root/'kasper/melange').mkdir()
        for key in KEYS:
            f.write_atlas(key+'.png', 2240, 1136, folder='kasper/melange', color_type=2)
        self.maps = root/'kasper/ramen'
        self.maps.mkdir()
        self.write_atlas(1136)
        f.build()
        self.original = f.assets.copy()
        self.body = self.original[RAMEN+'M_Body']
        self.imports = f.ue.AssetToolsHelpers.get_asset_tools.return_value.import_asset_tasks
        self.graph = f.ue.MaterialEditingLibrary
        self.saved = f.ue.EditorAssetLibrary.save_loaded_asset
        self.check_graph()
        self.reset_calls()

    def write_atlas(self, height):
        # The original rows stay in place. A new island occupies the bottom
        # 512 rows. The map names and the destination package paths stay fixed.
        for key, top, bottom in [('body', (225, 192, 41), (202, 147, 109)),
                                 ('body_n', (128, 128, 255), (134, 122, 254))]:
            atlas = Image.new('RGB', (2240, height), top)
            if height > 1136:
                atlas.paste(bottom, (0, 1136, 2240, height))
            atlas.save(self.maps/(key+'.png'))

    def check_graph(self):
        f = self.fixture
        ue, stamp = f.ue, f.script['STAMP']
        prop, sampler = ue.MaterialProperty, ue.MaterialSamplerType
        expected = 'hero-v3-Body'
        for key, pin, mode in [('body', prop.MP_BASE_COLOR, sampler.SAMPLERTYPE_COLOR),
                               ('body_n', prop.MP_NORMAL, sampler.SAMPLERTYPE_NORMAL)]:
            normal = key == 'body_n'
            tex = f.assets[RAMEN+'Textures/'+key]
            node = self.body.inputs[pin][0]
            self.assertIs(node.texture, tex)
            self.assertIs(node.sampler_type, mode)
            self.assertEqual(node.const_coordinate, 0)
            self.assertEqual((tex.srgb, tex.flip_green_channel), (not normal, normal))
            fmt = ue.TextureCompressionSettings
            self.assertIs(tex.compression_settings, fmt.TC_NORMALMAP if normal else fmt.TC_BC7)
            self.assertIs(tex.power_of_two_mode, ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)
            self.assertIs(tex.mip_gen_settings, ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
            self.assertIs(tex.address_x, ue.TextureAddress.TA_CLAMP)
            self.assertIs(tex.address_y, ue.TextureAddress.TA_CLAMP)
            digest = hashlib.sha256((self.maps/(key+'.png')).read_bytes()).hexdigest()
            self.assertEqual(tex.metadata[stamp], 'hero-v1-'+digest)
            expected += tex.metadata[stamp]
        self.assertEqual(self.body.metadata[stamp], expected)
        self.assertTrue(self.body.two_sided)
        vertex, channel = self.body.inputs[prop.MP_ROUGHNESS]
        self.assertIs(vertex.cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(channel, 'R')

    def reset_calls(self):
        self.imports.reset_mock()
        self.graph.reset_mock()
        self.saved.reset_mock()

    def check_idle(self):
        self.imports.assert_not_called()
        self.graph.delete_all_material_expressions.assert_not_called()
        self.graph.recompile_material.assert_not_called()
        self.saved.assert_not_called()

    def test_expand_and_repeat(self):
        f = self.fixture
        self.write_atlas(1648)
        f.build()
        self.imports.assert_called_once()
        tasks = self.imports.call_args.args[0]
        self.assertCountEqual([Path(t.filename) for t in tasks], [self.maps/(key+'.png') for key in KEYS])
        for task in tasks:
            self.assertEqual(task.destination_path, RAMEN+'Textures')
            self.assertTrue(task.replace_existing and task.replace_existing_settings)
        self.graph.delete_all_material_expressions.assert_called_once_with(self.body)
        self.graph.recompile_material.assert_called_once_with(self.body)
        self.assertCountEqual([c.args[0].path for c in self.saved.call_args_list],
                              [RAMEN+'Textures/'+key for key in KEYS]+[RAMEN+'M_Body'])
        self.assertEqual(f.assets.keys(), self.original.keys())
        for path, asset in self.original.items():
            if not path.startswith(RAMEN+'Textures/'):
                self.assertIs(f.assets[path], asset)
        self.check_graph()
        self.reset_calls()
        f.build()
        self.check_idle()
        self.check_graph()

    def test_bad_normal_preserves_installed_pair(self):
        self.write_atlas(1648)
        (self.maps/'body_n.png').write_bytes(b'incomplete')
        with self.assertRaisesRegex(ValueError, 'body_n.png'):
            self.fixture.build()
        self.check_idle()
        self.assertEqual(self.fixture.assets, self.original)


if __name__ == '__main__':
    unittest.main(verbosity=2)
