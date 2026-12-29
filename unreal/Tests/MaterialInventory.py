"""Exercise the complete restored UE content set twice through the shared material test doubles."""
from pathlib import Path
import runpy
import shutil
import unittest

ROOT=Path(__file__).resolve().parents[1]
mock=runpy.run_path(str(ROOT.parent/'tools/test/test_make_materials.py'))


class Inventory(unittest.TestCase):
    def setUp(self):
        fixture=mock['MaterialImportTest']()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        self.fixture=fixture

    def check_outfits(self,source):
        assets,ue=self.fixture.assets,self.fixture.ue
        base='/Game/Posadka/Kasper/'
        count=10 if (source/'runtime/kasper.rig').is_file() and (source/'kasper').is_dir() else 0
        for name in ('melange','ramen'):
            folder=base+name.title()+'/'
            found={k[len(folder):] for k in assets if k.startswith(folder)}
            if not (source/'runtime'/f'kasper_{name}.rig').is_file():
                self.assertFalse(found)
                continue
            self.assertEqual(found,{'M_Body','Textures/body','Textures/body_n'})
            body=assets[folder+'M_Body']
            prop=ue.MaterialProperty
            for key,pin in [('body',prop.MP_BASE_COLOR),('body_n',prop.MP_NORMAL)]:
                texture=assets[folder+'Textures/'+key]
                self.assertIsNot(texture,assets[base+'Textures/'+key])
                self.assertIs(body.inputs[pin][0].texture,texture)
                self.assertEqual(texture.srgb,key=='body')
                self.assertEqual(texture.flip_green_channel,key=='body_n')
            ue.log.assert_any_call(f'POSADKA_KASPER_{name.upper()}_OK materials=1 textures=2')
            count+=3
        self.assertEqual(sum(k.startswith(base) for k in assets),count)
        return count

    def check_repeat(self):
        fixture=self.fixture
        first=fixture.assets.copy()
        ue=fixture.ue
        imports=ue.AssetToolsHelpers.get_asset_tools.return_value.import_asset_tasks
        writes=(imports,ue.MaterialEditingLibrary.recompile_material,ue.EditorAssetLibrary.save_loaded_asset)
        before=[f.call_count for f in writes]
        fixture.script['main']()
        self.assertEqual(fixture.assets,first)
        self.assertEqual([f.call_count for f in writes],before)

    def test_ramen_without_melange(self):
        f=self.fixture
        f.write_hero()
        source=f.source
        shutil.copytree(source/'hero',source/'kasper')
        (source/'runtime').mkdir(exist_ok=True)
        (source/'runtime/kasper_ramen.rig').touch()
        with self.assertRaisesRegex(FileNotFoundError,'--ramen'):
            f.build()
        (source/'runtime/kasper.rig').touch()
        maps=source/'kasper/ramen'
        maps.mkdir()
        for name in ('body.png','body_n.png'):
            with self.assertRaisesRegex(FileNotFoundError,name):
                f.build()
            self.assertFalse(f.assets)
            shutil.copyfile(source/'hero'/name,maps/name)
        f.build()
        self.assertEqual(self.check_outfits(source),13)
        self.check_repeat()
        # A new shirt colour must not invalidate face or other outfits.
        graph=f.ue.MaterialEditingLibrary
        graph.recompile_material.reset_mock()
        f.write_atlas('body.png',2240,1648,folder='kasper/ramen',color_type=2)
        f.build()
        graph.recompile_material.assert_called_once_with(f.assets['/Game/Posadka/Kasper/Ramen/M_Body'])
        self.check_outfits(source)
        self.check_repeat()

    def test_two_imports_and_weather(self):
        fixture=self.fixture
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
        character=self.check_outfits(content/'PosadkaData')
        self.assertEqual(len(assets),494+2*len(special)+len(extra)+character)
        self.check_repeat()
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count,len(assets))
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
