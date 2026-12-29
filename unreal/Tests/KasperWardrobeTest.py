"""Exercise optional outfit selection in the same material builder as Prepare.ps1."""
import shutil
import unittest

import KasperBake
from KasperImportTest import mock


class Wardrobe(unittest.TestCase):
    def setUp(self):
        f = self.fixture = mock['MaterialImportTest']()
        f.setUp()
        self.addCleanup(f.doCleanups)
        f.write_hero()
        root = f.source
        shutil.copytree(root/'hero', root/'kasper')
        (root/'runtime').mkdir(exist_ok=True)
        (root/'runtime/kasper.rig').touch()
        self.rig = root/'runtime/kasper_melange.rig'
        self.maps = root/'kasper/melange'
        self.maps.mkdir()
        shutil.copyfile(root/'hero/body.png', self.maps/'body.png')

    def test_optional_maps(self):
        f = self.fixture
        f.build()
        base = f.assets.copy()
        path = '/Game/Posadka/Kasper/Melange/'
        self.assertFalse(any(name.startswith(path) for name in base))
        shutil.copyfile(f.source/'hero/body_n.png', self.maps/'body_n.png')
        self.rig.touch()
        f.build()
        self.assertEqual(f.assets.keys()-base.keys(), {path+'M_Body', path+'Textures/body',
                                                       path+'Textures/body_n'})
        for name, obj in base.items():
            self.assertIs(f.assets[name], obj)
        for name, normal in [('body', False), ('body_n', True)]:
            tex = f.assets[path+'Textures/'+name]
            self.assertEqual(tex.srgb, not normal)
            self.assertEqual(tex.flip_green_channel, normal)
        save = f.ue.EditorAssetLibrary.save_loaded_asset
        count = save.call_count
        f.build()
        self.assertEqual(save.call_count, count)
        f.ue.log.assert_any_call('POSADKA_KASPER_MELANGE_OK materials=1 textures=2')

    def test_incomplete_outfit(self):
        self.rig.touch()
        with self.assertRaisesRegex(FileNotFoundError, 'body_n.png'):
            self.fixture.build()

    def test_missing_folder(self):
        self.maps.rename(self.maps.with_name('old'))
        self.rig.touch()
        with self.assertRaisesRegex(FileNotFoundError, 'body.png'):
            self.fixture.build()

    def test_missing_base(self):
        self.rig.with_name('kasper.rig').rename(self.rig.with_name('old.rig'))
        self.rig.touch()
        with self.assertRaisesRegex(FileNotFoundError, 'KasperBake'):
            self.fixture.build()

    def test_only_fitted_model(self):
        with self.assertRaises(ValueError):
            KasperBake.bake(self.fixture.source/'hero', self.maps, reference=True, melange=True)


if __name__ == '__main__':
    unittest.main()
