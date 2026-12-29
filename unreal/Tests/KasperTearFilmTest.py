"""Exercise the real material importer with the shared UE graph recorder."""
from pathlib import Path
import runpy
import shutil
import unittest

mock = runpy.run_path(str(Path(__file__).resolve().parents[2]/'tools/test/test_make_materials.py'))
KASPER = '/Game/Posadka/Kasper/'


class TearFilm(unittest.TestCase):
    def setUp(self):
        f = self.fixture = mock['MaterialImportTest']()
        f.setUp()
        self.addCleanup(f.doCleanups)
        f.write_hero()
        root = f.source
        shutil.copytree(root/'hero', root/'kasper')
        (root/'kasper/melange').mkdir()
        for name in ('body.png', 'body_n.png'):
            shutil.copyfile(root/'hero'/name, root/'kasper/melange'/name)
        (root/'runtime').mkdir(exist_ok=True)
        for rig in ('kasper.rig', 'kasper_melange.rig'):
            (root/'runtime'/rig).touch()
        f.build()

    def test_shared_eye(self):
        f = self.fixture
        ue, prop = f.ue, f.ue.MaterialProperty
        eye = f.assets[KASPER+'M_Eye']
        self.assertIs(eye.blend_mode, ue.BlendMode.BLEND_OPAQUE)
        self.assertIs(eye.shading_model, ue.MaterialShadingModel.MSM_DEFAULT_LIT)
        self.assertFalse(eye.two_sided)
        self.assertEqual(set(eye.inputs), {prop.MP_BASE_COLOR, prop.MP_ROUGHNESS, prop.MP_SPECULAR})
        vertex, pin = eye.inputs[prop.MP_BASE_COLOR]
        self.assertIs(vertex.cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(pin, '')
        self.assertEqual(eye.inputs[prop.MP_ROUGHNESS], (vertex, 'A'))
        spec = eye.inputs[prop.MP_SPECULAR][0]
        self.assertIs(spec.cls, ue.MaterialExpressionConstant)
        self.assertAlmostEqual(.08*spec.r, .02068868455620192, places=9)
        self.assertNotIn(KASPER+'Melange/M_Eye', f.assets)
        self.assertNotIn(prop.MP_SPECULAR, f.assets[mock['HERO']+'M_Eye'].inputs)
        for folder in (mock['HERO'], KASPER):
            hair = f.assets[folder+'M_Hair']
            self.assertAlmostEqual(hair.inputs[prop.MP_SPECULAR][0].r, .17)
            detail = f.assets[folder+'M_Detail']
            self.assertNotIn(prop.MP_SPECULAR, detail.inputs)
            self.assertEqual(prop.MP_METALLIC in detail.inputs, folder == KASPER)

    def test_upgrade_only_kasper_eye_once(self):
        f = self.fixture
        stamp = f.script['STAMP']
        for folder in (mock['HERO'], KASPER, KASPER+'Melange/'):
            for kind, maps in f.script['HERO_MAPS'].items():
                if folder.endswith('Melange/') and kind != 'Body':
                    continue
                prefix = 'hero-v3-'
                if folder == KASPER and kind == 'Detail':
                    prefix = 'kasper-metal-v1-'
                if folder == KASPER and kind == 'Eye':
                    prefix = 'kasper-tear-film-v1-'
                tags = ''.join(f.assets[folder+'Textures/'+key].metadata[stamp] for key in maps)
                self.assertEqual(f.assets[folder+'M_'+kind].metadata[stamp], prefix+kind+tags)
        eye = f.assets[KASPER+'M_Eye']
        eye.metadata[stamp] = 'hero-v3-Eye'
        del eye.inputs[f.ue.MaterialProperty.MP_SPECULAR]
        save = f.ue.EditorAssetLibrary.save_loaded_asset
        graph = f.ue.MaterialEditingLibrary
        save.reset_mock()
        graph.reset_mock()
        f.build()
        f.build()
        graph.delete_all_material_expressions.assert_called_once_with(eye)
        graph.recompile_material.assert_called_once_with(eye)
        save.assert_called_once_with(eye, False)
        self.assertEqual(eye.metadata[stamp], 'kasper-tear-film-v1-Eye')
        self.assertIn(f.ue.MaterialProperty.MP_SPECULAR, eye.inputs)


if __name__ == '__main__':
    unittest.main()
