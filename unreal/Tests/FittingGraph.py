"""Run the real material generator with the project's UE mock and a split-wheel P35M."""
from pathlib import Path
import runpy
import shutil
import unittest

ROOT = Path(__file__).resolve().parents[1]
mock = runpy.run_path(str(ROOT.parent / "tools/test/test_make_materials.py"))


class FittingGraph(unittest.TestCase):
    def test_road_plane(self):
        fixture = mock["MaterialImportTest"]()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        fixture.rows[1] = dict(fixture.rows[0], base="", normal="")
        fixture.rows.append(dict(fixture.rows[0], normal="", metallic=0, roughness=1, emission=0))
        fixture.write_mesh("klassik_wheel_fl", 1)
        fixture.write_mesh("mod_tyre_0_l", 3, 2)
        fixture.build()
        output = fixture.ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
        for slot in ("StockTyre", "3", "2"):
            parent = fixture.assets[mock["ROOT"] + "MI_" + slot].parent
            contact = parent.inputs[output][0].inputs[""][0]
            self.assertEqual(contact.code, fixture.script["TYRE_CONTACT"])
            mask = contact.inputs["TreadUV"][0]
            if slot == "StockTyre":
                self.assertIs(mask.cls, fixture.ue.MaterialExpressionTextureCoordinate)
                self.assertEqual(mask.coordinate_index, 0)
            else:
                self.assertIs(mask.cls, fixture.ue.MaterialExpressionConstant)
                self.assertEqual(mask.r, 0.)
            for i, key in enumerate(("SecondTearAmount", "SecondTearAngle", "ArchX", "ArchZ"), 28):
                pin = contact.inputs[key][0]
                self.assertEqual(pin.primitive_data_index, i)
                self.assertTrue(pin.use_custom_primitive_data)
                self.assertEqual(pin.default_value, 0.)
            patch = ("PatchX", "PatchY", "PatchZ", "PatchHeight", "PatchWeight", "PatchTrail", "PatchHeel", "PatchRebound")
            for i, key in enumerate(patch, 20):
                param = contact.inputs[key][0]
                if slot == "StockTyre":
                    self.assertEqual(param.primitive_data_index, i)
                    self.assertTrue(param.use_custom_primitive_data)
                    self.assertEqual(param.default_value, 0.)
                else:
                    self.assertIs(param.cls, fixture.ue.MaterialExpressionConstant)
                    self.assertEqual(param.r, 0.)

    def test_anchors(self):
        fixture = mock["MaterialImportTest"]()
        fixture.setUp()
        self.addCleanup(fixture.doCleanups)
        fixture.rows[1] = dict(fixture.rows[0], base="", normal="")
        fixture.rows.extend(dict(fixture.rows[1], type=t, clearCoat=.32, clearCoatRoughness=.09, rimColor=[.4, .3, .2]) for t in ("RimFace", "RimLip"))
        path = fixture.write_mesh("klassik_wheel_fl", 1)
        shutil.copyfile(ROOT / "Content/PosadkaData/meshes" / path.name, path)
        fixture.write_mesh("mod_rims_5_l", 3, 4, 1)
        fixture.build()
        prop = fixture.ue.MaterialProperty
        materials = fixture.assets
        root = mock["ROOT"]
        wheel = materials[root + "MI_StockWheel"].parent
        contact = wheel.inputs[prop.MP_WORLD_POSITION_OFFSET][0].inputs[""][0]
        self.assertEqual(contact.code, fixture.script["WHEEL_CONTACT"])
        self.assertEqual(wheel.max_world_position_offset_displacement, 2.7)
        coords = [n.primitive_data_index for n, _ in contact.inputs.values()
                  if getattr(n, "use_custom_primitive_data", False)]
        self.assertEqual(sorted(coords), [3, 4] + list(range(8, 20)))
        finish = wheel.inputs[prop.MP_ROUGHNESS][0]
        self.assertIn(fixture.script["FITTING_FINISH"], finish.code)
        vertex, pin = contact.inputs["AnchorAlpha"]
        self.assertIs(vertex.cls, fixture.ue.MaterialExpressionVertexColor)
        self.assertEqual(pin, "A")
        self.assertEqual((vertex, pin), finish.inputs["AnchorAlpha"])
        self.assertNotIn(prop.MP_WORLD_POSITION_OFFSET, materials[root + "MI_1"].parent.inputs)
        for i in ("3", "4"):
            rim = materials[root + "MI_" + i].parent
            wpo = rim.inputs[prop.MP_WORLD_POSITION_OFFSET][0].inputs[""][0]
            self.assertEqual(wpo.code, fixture.script["RIM_CONTACT"])
            self.assertNotIn("AnchorAlpha", wpo.inputs)


if __name__ == "__main__":
    unittest.main()
