"""Exercise the complete restored UE content set twice through the shared material test doubles."""
from pathlib import Path
import runpy
import unittest

ROOT=Path(__file__).resolve().parents[1]
mock=runpy.run_path(str(ROOT.parent/'tools/test/test_make_materials.py'))


class Inventory(unittest.TestCase):
    def test_two_imports_and_weather(self):
        fixture=mock['MaterialImportTest']()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        content=ROOT/'Content'
        self.assertTrue((content/'PosadkaData/materials.json').is_file(),'restore input data first')
        fixture.ue.Paths.project_content_dir.return_value=str(content)
        assets,ue=fixture.assets,fixture.ue
        mat,tex=mock['ROOT'],mock['TEX']
        original=['MI_1','M_Ground','M_Street','MI_66','MI_79']
        special=['SpruceBark','Fence','Pitch','Kubena','Platform','Ballast']
        extra=['t_tree_cells','FenceBase','FenceNormal','PitchGrassBase','PitchTrackBase',
               'PitchGrassNormal','PitchTrackNormal','PitchLayout','KubenaFlow','KubenaDepth',
               'PlatformBase','PlatformNormal','PlatformRuns','BallastBase','BallastNormal']
        main=fixture.script['main']
        main()
        have_kasper=(content/'PosadkaData/kasper').is_dir() and (content/'PosadkaData/runtime/kasper.rig').is_file()
        have_melange=(have_kasper and (content/'PosadkaData/kasper/melange').is_dir() and
                      (content/'PosadkaData/runtime/kasper_melange.rig').is_file())
        character=10*int(have_kasper)+3*int(have_melange)
        self.assertEqual(len(assets),494+2*len(special)+len(extra)+character)
        self.assertEqual(sum(k.startswith('/Game/Posadka/Kasper/') for k in assets),character)
        first=assets.copy()
        main()
        self.assertEqual(assets,first)
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count,len(first))
        for name in original:
            self.assertIn(mat+name,assets)
        for name in special:
            self.assertIs(assets[mat+'MI_'+name].parent,assets[mat+'M_'+name])
        for name in extra:
            self.assertIn(tex+name,assets)
        pitch=assets[mat+'MI_Pitch']
        self.assertIsNot(pitch.parent,assets[mat+'MI_1'].parent)
        for name in extra[3:8]:
            self.assertIs(pitch.parameters[name],assets[tex+name])
        self.assertIs(assets[mat+'MI_Fence'].parameters['BaseMap'],assets[tex+'FenceBase'])
        self.assertIsNot(assets[mat+'MI_Fence'].parent,assets[mat+'MI_79'].parent)
        self.assertIs(assets[mat+'MI_66'].parent,assets[mat+'M_Street'])
        river=assets[mat+'MI_Kubena']
        for name in extra[8:10]:
            self.assertIs(river.parameters[name],assets[tex+name])
        self.assertIsNot(river.parent,assets[mat+'MI_167'].parent)
        self.assertEqual(set(river.parameters),{'KubenaFlow','KubenaDepth','Roughness'})
        deck=assets[mat+'MI_Platform']
        self.assertIsNot(deck.parent,assets[mat+'MI_70'].parent)
        self.assertEqual(set(deck.parameters),set(extra[10:13])|{'Roughness'})
        for name in extra[10:13]:
            self.assertIs(deck.parameters[name],assets[tex+name])
        stone=assets[mat+'MI_Ballast']
        self.assertIsNot(stone.parent,assets[mat+'MI_75'].parent)
        self.assertEqual(set(stone.parameters),set(extra[13:])|{'Roughness'})
        for name in extra[13:]:
            self.assertIs(stone.parameters[name],assets[tex+name])
        wet=assets[mock['WEATHER']]
        graph=ue.MaterialEditingLibrary
        graph.recompile_material.reset_mock()
        wet.scalar_parameters.clear()
        main()
        updated={call.args[0].get_name() for call in graph.recompile_material.call_args_list}
        self.assertTrue({'M_Pitch','M_Fence','M_Ground','M_Street','M_Kubena','M_Platform','M_Ballast'}<=updated,updated)
        for name in ('M_Pitch','M_Fence','M_Ground','M_Platform','M_Ballast'):
            custom=assets[mat+name].inputs[ue.MaterialProperty.MP_BASE_COLOR][0]
            self.assertIs(custom.inputs['Wetness'][0].collection,wet)


if __name__=='__main__':
    unittest.main(verbosity=2)
