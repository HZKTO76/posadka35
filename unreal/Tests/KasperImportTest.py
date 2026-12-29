"""Exercise the same Python material entry point as Prepare.ps1 with the project UE test double."""
from pathlib import Path
import runpy
import shutil
import unittest

import KasperBake

ROOT = Path(__file__).resolve().parents[1]
mock = runpy.run_path(str(ROOT.parent/'tools/test/test_make_materials.py'))


class KasperImport(unittest.TestCase):
    def test_separate_material_sets(self):
        fixture = mock['MaterialImportTest']()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        fixture.write_hero()
        fixture.build()
        original = fixture.assets.copy()
        source = fixture.source
        # A clean checkout has no optional character bake.
        self.assertFalse(any('/Kasper/' in key for key in original))
        KasperBake.bake(ROOT.parent/'ppl', source)
        fixture.build()
        props = fixture.ue.MaterialProperty
        actor = '/Game/Posadka/Kasper/'
        for name, asset in original.items():
            self.assertIs(fixture.assets[name], asset)
        extra = fixture.assets.keys()-original.keys()
        self.assertEqual(len(extra), 10)
        self.assertTrue(all(name.startswith(actor) for name in extra))
        for kind in ('Body', 'Face', 'Hair', 'Detail', 'Eye'):
            self.assertIn(actor+'M_'+kind, extra)
        for name in ('body', 'body_n', 'face', 'face_n', 'face_r'):
            sheet = fixture.assets[actor+'Textures/'+name]
            self.assertIsNot(sheet, fixture.assets[mock['HERO']+'Textures/'+name])
            self.assertEqual(sheet.srgb, name in ('body', 'face'))
            self.assertEqual(sheet.flip_green_channel, name.endswith('_n'))
        self.assertIn(props.MP_METALLIC, fixture.assets[actor+'M_Detail'].inputs)
        self.assertNotIn(props.MP_METALLIC, fixture.assets[mock['HERO']+'M_Detail'].inputs)
        save = fixture.ue.EditorAssetLibrary.save_loaded_asset
        count = save.call_count
        fixture.build()
        self.assertEqual(save.call_count, count)
        fixture.ue.log.assert_any_call('POSADKA_KASPER_OK materials=5 textures=5')

    def test_optional_bake(self):
        fixture = mock['MaterialImportTest']()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        fixture.write_hero()
        shutil.copytree(fixture.source/'hero', fixture.source/'kasper')
        fixture.build()
        self.assertFalse(any('/Kasper/' in key for key in fixture.assets))
        self.assertIn(mock['HERO']+'M_Body', fixture.assets)


if __name__ == '__main__':
    unittest.main()
