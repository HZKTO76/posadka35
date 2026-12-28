"""Контракт импорта UE 5.6 без редактора. Запуск python3 tools/test/test_make_materials.py."""
import json
from pathlib import Path
import runpy
import struct
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch


SCRIPT = Path(__file__).resolve().parents[2] / "unreal" / "Content" / "Python" / "make_materials.py"
ROOT = "/Game/Posadka/Materials/"
TEX = "/Game/Posadka/Textures/"
HERO = "/Game/Posadka/Hero/"
WEATHER = "/Game/Posadka/MPC_Weather"
CARBON = dict(type="Carbon", base="", normal="", opacity=1, roughness=.42, metallic=.35,
              emission=0, clearCoat=1, clearCoatRoughness=.065)


class Asset:
    def __init__(self, path=""):
        self.path = path
        self.metadata, self.inputs, self.parameters = {}, {}, {}

    def get_path_name(self):
        return self.path + "." + self.get_name()

    def get_name(self):
        return self.path.split("/")[-1]

    def get_editor_property(self, key):
        return getattr(self, key)

    def set_editor_property(self, key, value):
        if key == "inputs":
            self.custom_inputs = {item.input_name for item in value}
        else:
            setattr(self, key, value)

    def get_objects(self):
        return self.objects


class MaterialImportTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.source = Path(temp.name) / "PosadkaData"
        textures = self.source / "textures"
        textures.mkdir(parents=True)
        for name in ("wall", "n_wall", "leaves"):
            (textures / (name + ".png")).write_bytes(name.encode())
        self.rows = [dict(type=t, base=b, normal=n, roughness=.6, metallic=.1, emission=.2, opacity=.75)
                     for t, b, n in (("Surface", "wall", "n_wall"), ("Glass", "", ""),
                                     ("Cutout", "leaves", ""))]

        ue = self.ue = Mock()
        ue.Paths.project_content_dir.return_value = temp.name
        ue.Paths.convert_relative_path_to_full.side_effect = str
        ue.AssetImportTask = Asset
        ue.CustomInput = Asset
        ue.CustomOutput = Asset
        ue.CollectionScalarParameter = Asset
        ue.LinearColor.side_effect = lambda *rgba: rgba
        ue.Vector4.side_effect = lambda *xyzw: xyzw
        for name in ("Material", "MaterialInstanceConstant", "Texture2D", "MaterialParameterCollection"):
            setattr(ue, name, type(name, (Asset,), {}))
        db = self.assets = {}
        lib = ue.EditorAssetLibrary
        lib.does_asset_exist.side_effect = db.__contains__
        lib.load_asset.side_effect = db.get
        lib.get_metadata_tag.side_effect = lambda obj, key: obj.metadata.get(key, "")
        lib.set_metadata_tag.side_effect = lambda obj, key, value: obj.metadata.update({key: value})
        lib.save_loaded_asset.return_value = True
        tools = ue.AssetToolsHelpers.get_asset_tools.return_value

        def create(name, folder, cls, factory):
            path = folder + "/" + name
            db[path] = cls(path)
            if cls is ue.MaterialParameterCollection:
                db[path].scalar_parameters = []
            return db[path]

        def load(tasks):
            for task in tasks:
                self.assertEqual(Path(task.filename).stem, task.destination_name)
                task.objects = [create(task.destination_name, task.destination_path, ue.Texture2D, None)]

        tools.create_asset.side_effect = create
        tools.import_asset_tasks.side_effect = load
        graph = ue.MaterialEditingLibrary

        def node(material, cls, x, y):
            result = Asset()
            result.material, result.cls = material, cls
            return result

        def connect(src, output, dst, pin):
            if hasattr(dst, "custom_inputs"):
                self.assertIn(pin, dst.custom_inputs)
            dst.inputs[pin] = (src, output)
            return True

        def set_value(instance, key, value):
            instance.parameters[key] = value
            return True

        graph.create_material_expression.side_effect = node
        graph.connect_material_expressions.side_effect = connect
        graph.connect_material_property.side_effect = lambda src, out, pin: connect(src, out, src.material, pin)
        graph.set_material_instance_parent.side_effect = lambda obj, parent: setattr(obj, "parent", parent)
        graph.set_material_instance_texture_parameter_value.side_effect = set_value
        graph.set_material_instance_scalar_parameter_value.side_effect = set_value
        graph.set_material_instance_vector_parameter_value.side_effect = set_value
        graph.clear_all_material_instance_parameters.side_effect = lambda obj: obj.parameters.clear()
        with patch.dict(sys.modules, {"unreal": ue}):
            self.script = runpy.run_path(str(SCRIPT))
        # Общие для всех машин карточки поставляются отдельно от PosadkaData.
        cards = self.source.parent / "Python" / "Workshop"
        cards.mkdir(parents=True)
        for name, (width, height) in self.script["RIM_UI"].items():
            self.write_atlas(name + ".png", width, height, folder=cards)

    def build(self):
        (self.source / "materials.json").write_text(json.dumps(self.rows), encoding="utf-8")
        self.script["main"]()

    def test_materials_and_repeat(self):
        self.build()
        db, ue = self.assets, self.ue
        self.assertEqual(len(db), 16)  # Включая M_Rain и MPC_Weather.
        self.assertTrue(db[TEX + "n_wall"].flip_green_channel)
        self.assertFalse(db[TEX + "n_wall"].srgb)
        self.assertTrue(db[TEX + "wall"].srgb)
        self.assertFalse(db[TEX + "leaves"].compression_no_alpha)
        prop = ue.MaterialProperty
        for index, row in enumerate(self.rows):
            base = db[ROOT + "M_" + row["type"]]
            self.assertEqual(base.two_sided, index > 0)
            rgb = base.inputs[prop.MP_BASE_COLOR][0]
            if row["type"] == "Glass":
                film, color_pin = rgb.inputs[""]
                self.assertEqual(color_pin, "PrintedColor")
                rgb = film.inputs["GlassColor"][0]
            self.assertIs(rgb.inputs["A"][0].cls, ue.MaterialExpressionVertexColor)
            diffuse = rgb.inputs["B"][0]
            self.assertEqual(diffuse.inputs["B"][0].const_coordinate, 0)
            self.assertEqual(diffuse.inputs["Alpha"][0].default_value, 0)
            normal = base.inputs[prop.MP_NORMAL][0]
            if row["type"] == "Glass":
                self.assertIs(normal.cls, ue.MaterialExpressionAdd)
                normal = normal.inputs["A"][0]
            self.assertEqual(normal.inputs["B"][0].parameter_name, "NormalMap")
            alpha = base.inputs[prop.MP_OPACITY_MASK if index == 2 else prop.MP_OPACITY][0]
            self.assertEqual(alpha.inputs["A"][0].inputs["B"][1], "A")
            instance = db[ROOT + f"MI_{index}"]
            self.assertIs(instance.parent, base)
            self.assertEqual(instance.parameters["UseMap"], float(bool(row["base"])))
            self.assertEqual(instance.parameters["UseNormal"], float(bool(row["normal"])))
            self.assertEqual(instance.parameters["Roughness"], row["roughness"])
        self.assertIs(db[ROOT + "MI_0"].parameters["NormalMap"], db[TEX + "n_wall"])
        self.build()
        ue.log.assert_called_with("POSADKA_MATERIALS_OK materials=6 textures=5 instances=3")
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count, 16)
        self.rows[0].update(type="Glass", base="", normal="")
        self.build()
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count, 17)
        self.assertIs(db[ROOT + "MI_0"].parent, db[ROOT + "M_Glass"])
        self.assertNotIn("NormalMap", db[ROOT + "MI_0"].parameters)
        self.assertNotIn("BaseMap", db[ROOT + "MI_0"].parameters)

    def test_upgrade_instanced_vegetation(self):
        self.rows.append(CARBON.copy())
        self.build()
        stamp = self.script["STAMP"]
        graph = self.ue.MaterialEditingLibrary
        for kind in self.script["TYPES"]:
            parent = self.assets[ROOT + "M_" + kind]
            expected = kind in ("Surface", "Cutout")
            self.assertEqual(getattr(parent, "used_with_instanced_static_meshes", False), expected)
            if expected:
                # Воспроизводим проект с импортом до добавления поддержки ISM.
                parent.metadata[stamp] = parent.metadata[stamp].replace("graph-v2-ism-", "graph-v1-")
                parent.used_with_instanced_static_meshes = False
        graph.recompile_material.reset_mock()
        self.build()
        self.build()
        self.assertEqual(graph.recompile_material.call_count, 2)
        for kind in ("Surface", "Cutout"):
            parent = self.assets[ROOT + "M_" + kind]
            self.assertTrue(parent.used_with_instanced_static_meshes)
            self.assertTrue(parent.metadata[stamp].startswith("graph-v2-ism-"))

    def test_brand_and_rim_atlases_are_rgba_ui(self):
        (self.source / "textures" / "t_brands.png").write_bytes(b"atlas")
        self.build()
        mip = self.ue.TextureMipGenSettings
        for key, expected in (("t_brands", mip.TMGS_NO_MIPMAPS),
                              ("t_rimcards", mip.TMGS_SIMPLE_AVERAGE),
                              ("t_rimmarks", mip.TMGS_SIMPLE_AVERAGE)):
            with self.subTest(atlas=key):
                atlas = self.assets[TEX + key]
                self.assertFalse(atlas.compression_no_alpha)
                self.assertIs(atlas.lod_group, self.ue.TextureGroup.TEXTUREGROUP_UI)
                self.assertIs(atlas.compression_settings, self.ue.TextureCompressionSettings.TC_EDITOR_ICON)
                self.assertIs(atlas.mip_gen_settings, expected)

    def write_atlas(self, name, width=2048, height=2048, folder="textures", color_type=6):
        # В этом тесте PNG декодирует подмена импортёра. Проверке формата
        # нужны только сигнатура и поля IHDR настоящего атласа.
        header = b"\x89PNG\r\n\x1a\n\x00\x00\x00\rIHDR"
        (self.source / folder / name).write_bytes(header + struct.pack(">IIBB", width, height, 8, color_type))

    def write_hero(self):
        (self.source / "hero").mkdir()
        for key, w, h in (("body", 2240, 1648), ("body_n", 1120, 824), ("face", 2048, 4096),
                          ("face_n", 2048, 4096), ("face_r", 1024, 2048)):
            self.write_atlas(key + ".png", w, h, folder="hero", color_type=2 if key == "face_r" else 6)

    def test_hero_graphs(self):
        self.write_hero()
        self.build()
        db, ue = self.assets, self.ue
        prop, sampler = ue.MaterialProperty, ue.MaterialSamplerType
        self.assertEqual(len(db), 26)
        ue.log.assert_any_call("POSADKA_HERO_OK materials=5 textures=5")
        ue.log.assert_called_with("POSADKA_MATERIALS_OK materials=6 textures=5 instances=3")

        def sample(node, key, mode):
            self.assertIs(node.cls, ue.MaterialExpressionTextureSample)
            self.assertIs(node.sampler_type, mode)
            self.assertEqual(node.const_coordinate, 0)
            texture = db[HERO + "Textures/" + key]
            self.assertIs(node.texture, texture)
            self.assertEqual(texture.srgb, key in ("body", "face"))
            self.assertEqual(texture.flip_green_channel, key.endswith("_n"))
            compression = ue.TextureCompressionSettings
            self.assertIs(texture.compression_settings,
                          compression.TC_NORMALMAP if key.endswith("_n") else compression.TC_BC7)
            self.assertIs(texture.address_x, ue.TextureAddress.TA_CLAMP)
            self.assertIs(texture.address_y, ue.TextureAddress.TA_CLAMP)
            self.assertIs(texture.power_of_two_mode, ue.TexturePowerOfTwoSetting.STRETCH_TO_POWER_OF_TWO)

        for kind in ("Body", "Face", "Eye", "Hair", "Detail"):
            material = db[HERO + "M_" + kind]
            self.assertIs(material.blend_mode, ue.BlendMode.BLEND_OPAQUE)
            self.assertEqual(material.two_sided, kind in ("Hair", "Body"))
            self.assertNotIn(prop.MP_OPACITY_MASK, material.inputs)
            if kind not in ("Face", "Body"):
                expected_inputs = {prop.MP_BASE_COLOR, prop.MP_ROUGHNESS}
                if kind == "Hair":
                    expected_inputs.add(prop.MP_SPECULAR)
                    self.assertAlmostEqual(material.inputs[prop.MP_SPECULAR][0].r, .17)
                self.assertEqual(set(material.inputs), expected_inputs)
                vertex, pin = material.inputs[prop.MP_BASE_COLOR]
                self.assertIs(vertex.cls, ue.MaterialExpressionVertexColor)
                self.assertEqual(pin, "")
                self.assertEqual(material.inputs[prop.MP_ROUGHNESS], (vertex, "A"))
        body = db[HERO + "M_Body"].inputs
        sample(body[prop.MP_BASE_COLOR][0], "body", sampler.SAMPLERTYPE_COLOR)
        sample(body[prop.MP_NORMAL][0], "body_n", sampler.SAMPLERTYPE_NORMAL)
        vertex, pin = body[prop.MP_ROUGHNESS]
        self.assertIs(vertex.cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(pin, "R")
        self.assertNotIn(prop.MP_OPACITY, body)

        face = db[HERO + "M_Face"]
        self.assertIs(face.shading_model, ue.MaterialShadingModel.MSM_PREINTEGRATED_SKIN)
        base = face.inputs[prop.MP_BASE_COLOR][0]
        self.assertIs(base.cls, ue.MaterialExpressionMultiply)
        sample(base.inputs["A"][0], "face", sampler.SAMPLERTYPE_COLOR)
        self.assertIs(base.inputs["B"][0].cls, ue.MaterialExpressionVertexColor)
        self.assertIs(face.inputs[prop.MP_SUBSURFACE_COLOR][0].inputs["A"][0], base)
        self.assertTrue(0 < face.inputs[prop.MP_OPACITY][0].r < 1)
        limit = face.inputs[prop.MP_ROUGHNESS][0]
        self.assertIs(limit.cls, ue.MaterialExpressionSaturate)
        rough = limit.inputs[""][0]
        self.assertIs(rough.cls, ue.MaterialExpressionAdd)
        self.assertAlmostEqual(rough.const_b, .07)
        response, pin = rough.inputs["A"]
        sample(response, "face_r", sampler.SAMPLERTYPE_LINEAR_COLOR)
        self.assertEqual(pin, "R")
        scalp = face.inputs[prop.MP_SPECULAR][0]
        self.assertEqual(scalp.inputs["B"], (base.inputs["B"][0], "A"))
        spec = scalp.inputs["A"][0]
        self.assertEqual(spec.inputs["A"], (response, "G"))
        self.assertAlmostEqual(spec.const_b, .41)
        normal = face.inputs[prop.MP_NORMAL][0]
        sample(normal.inputs["SkinNormal"][0], "face_n", sampler.SAMPLERTYPE_NORMAL)
        self.assertIn("normalize(float3(SkinNormal.xy * 1.15, 1.0))", normal.code)

    def test_hero_optional_import_and_rebuild(self):
        self.build()
        self.assertFalse(any(key.startswith(HERO) for key in self.assets))
        self.write_hero()
        self.write_atlas("unused.png", folder="hero")
        self.build()
        self.assertEqual(len(self.assets), 26)
        self.assertNotIn(HERO + "Textures/unused", self.assets)
        save = self.ue.EditorAssetLibrary.save_loaded_asset
        graph = self.ue.MaterialEditingLibrary
        save.reset_mock()
        graph.recompile_material.reset_mock()
        self.build()
        save.assert_not_called()
        self.write_atlas("face_r.png", 1024, 2048, folder="hero")
        self.build()
        self.build()
        self.assertEqual(save.call_count, 2)
        graph.recompile_material.assert_called_once_with(self.assets[HERO + "M_Face"])

    def test_hero_missing_and_bad_map(self):
        self.write_hero()
        (self.source / "hero" / "face_r.png").unlink()
        with self.assertRaisesRegex(FileNotFoundError, "face_r.png"):
            self.build()
        self.write_atlas("face_r.png", folder="hero", color_type=0)
        with self.assertRaisesRegex(ValueError, "face_r.png"):
            self.build()
        self.assertFalse(self.assets)

    def test_vinyl_texture_validation(self):
        self.write_atlas("t_wrap_01.png")
        with self.assertRaisesRegex(FileNotFoundError, "t_wrap_00"):
            self.build()
        self.write_atlas("t_wrap_00.png", width=512)
        with self.assertRaisesRegex(ValueError, "RGBA8"):
            self.build()
        self.assertFalse(self.assets)

    def test_vinyl_upgrade_and_coating(self):
        self.build()
        ue = self.ue
        material = self.assets[ROOT + "M_Paint"]
        graph = ue.MaterialEditingLibrary
        graph.recompile_material.reset_mock()
        ue.PosadkaPaint.connect_coat.reset_mock()
        self.write_atlas("t_wrap_00.png")
        self.write_atlas("t_wrap_01.png")
        (self.source / "textures" / "t_wrapcard_01.png").write_bytes(b"card")
        self.build()
        self.build()
        graph.recompile_material.assert_called_once_with(material)
        self.assertTrue(material.metadata[self.script["STAMP"]].startswith("graph-v4-wrap-zones-"))
        for name in ("t_wrap_00", "t_wrap_01"):
            tex = self.assets[TEX + name]
            self.assertTrue(tex.srgb and tex.never_stream)
            self.assertFalse(tex.compression_no_alpha or tex.do_scale_mips_for_alpha_coverage)
            self.assertIs(tex.address_x, ue.TextureAddress.TA_CLAMP)
            self.assertIs(tex.address_y, ue.TextureAddress.TA_CLAMP)
            self.assertIs(tex.compression_settings, ue.TextureCompressionSettings.TC_BC7)
            self.assertIs(tex.mip_gen_settings, ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        card = self.assets[TEX + "t_wrapcard_01"]
        self.assertIs(card.lod_group, ue.TextureGroup.TEXTUREGROUP_UI)
        self.assertIs(card.mip_gen_settings, ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        self.assertFalse(card.compression_no_alpha)

        prop = ue.MaterialProperty
        rgb = material.inputs[prop.MP_BASE_COLOR][0]
        ink = rgb.inputs["B"][0]
        coverage = rgb.inputs["Alpha"][0]
        self.assertEqual((ink.r, ink.g, ink.b, ink.a), (True, True, True, False))
        self.assertEqual((coverage.r, coverage.g, coverage.b, coverage.a), (False, False, False, True))
        film = ink.inputs[""][0]
        self.assertIs(coverage.inputs[""][0], film)
        self.assertIs(film.output_type, ue.CustomMaterialOutputType.CMOT_FLOAT4)
        self.assertEqual(film.custom_inputs, set(film.inputs))
        params = {"FilmAtlas": "WrapAtlas", "FilmRight": "WrapRight", "FilmBack": "WrapBack",
                  "FilmLeft": "WrapLeft", "FilmFront": "WrapFront"}
        for pin, name in params.items():
            atlas = film.inputs[pin][0]
            self.assertIs(atlas.cls, ue.MaterialExpressionTextureObjectParameter)
            self.assertEqual(atlas.parameter_name, name)
            self.assertIs(atlas.texture, self.assets[TEX + "t_wrap_00"])
            self.assertIs(atlas.sampler_type, ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
            self.assertEqual(film.code.count(f"P35_INK({pin})"), 1)
        self.assertEqual(film.code.count("Texture2DSampleGrad("), 1)
        self.assertEqual(film.code.count("Texture2DSampleLevel("), 1)
        self.assertIn("P35_INK(Tex) P35_SAMPLE(Tex, FilmAtlasSampler)", film.code)
        self.assertIn("#define P35_STICKERS 0", film.code)
        self.assertNotIn("Stickers", film.inputs)
        self.assertIn("p.x > 0.0 ? leftZone : rightZone", film.code)
        self.assertIn("p.z > 0.0 ? frontZone : backZone", film.code)
        for zone, pin in (("top", "FilmAtlas"), ("left", "FilmLeft"),
                          ("right", "FilmRight"), ("back", "FilmBack")):
            self.assertIn(f"[branch] if (zone == {zone}Zone) ink = P35_INK({pin})", film.code)
        self.assertIn("else ink = P35_INK(FilmFront)", film.code)
        enabled = film.inputs["Enabled"][0]
        self.assertEqual((enabled.parameter_name, enabled.default_value), ("WrapEnabled", 0))
        uv = film.inputs["UV0"][0]
        self.assertIs(uv.cls, ue.MaterialExpressionTextureCoordinate)
        self.assertEqual((uv.coordinate_index, uv.u_tiling, uv.v_tiling), (0, 1, 1))
        self.assertFalse(uv.un_mirror_u or uv.un_mirror_v)
        self.assertIs(film.inputs["LocalCM"][0].cls, ue.MaterialExpressionLocalPosition)
        facing = film.inputs["LocalNormal"][0]
        self.assertIs(facing.inputs["B"][0].cls, ue.MaterialExpressionTwoSidedSign)
        rest = facing.inputs["A"][0].inputs[""][0]
        self.assertIs(rest.transform_source_type, ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
        self.assertIs(rest.transform_type, ue.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
        self.assertIs(film.inputs["Shade"][0].cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(film.inputs["PaintMask"], (film.inputs["Shade"][0], "A"))
        self.assertIn("ink.a *= saturate(Enabled)", film.code)
        self.assertIn("ink.a *= mask", film.code)
        self.assertIn("UV0.x < -0.5", film.code)
        self.assertIn("1.45 - 0.065", film.code)
        coat, gloss = ue.PosadkaPaint.connect_coat.call_args.args
        metal = material.inputs[prop.MP_METALLIC][0]
        rough = material.inputs[prop.MP_ROUGHNESS][0]
        for layer in (metal, rough, coat, gloss):
            self.assertIs(layer.inputs["Alpha"][0], coverage)
        self.assertIs(metal.inputs["B"][0].inputs["A"][0], metal.inputs["A"][0])
        self.assertEqual(metal.inputs["B"][0].const_b, .3)
        self.assertEqual((rough.const_b, coat.const_b, gloss.const_b), (.36, .54, .198))
        self.assertEqual(rgb.inputs["A"][0].inputs["Alpha"][0].description, "Metal flakes")
        relief = material.inputs[prop.MP_NORMAL][0].inputs["A"][0]
        self.assertIs(relief.cls, ue.MaterialExpressionAdd)
        normal = relief.inputs["A"][0]
        self.assertIs(rest.inputs[""][0].inputs[""][0], normal)
        self.assertIs(normal.inputs["B"][0].cls, ue.MaterialExpressionTextureSampleParameter2D)

        # Проект с единым атласом должен перейти на пять параметров.
        key = self.script["STAMP"]
        material.metadata[key] = material.metadata[key].replace("graph-v4-wrap-zones-", "graph-v3-wrap-")
        graph.recompile_material.reset_mock()
        self.build()
        self.build()
        graph.recompile_material.assert_called_once_with(material)

    def test_sticker_inputs_and_blending(self):
        # Обновление экспорта с пяти готовых панелей без динамического слоя.
        self.write_atlas("t_wrap_00.png")
        self.build()
        ue = self.ue
        ue.MaterialEditingLibrary.recompile_material.reset_mock()
        self.write_atlas("t_clear.png", 4, 4)
        self.write_atlas("t_stamps.png", 2048, 1024)
        self.build()
        self.build()
        material = self.assets[ROOT + "M_Paint"]
        ue.MaterialEditingLibrary.recompile_material.assert_called_once_with(material)
        self.assertTrue(material.metadata[self.script["STAMP"]].startswith("graph-v5-stickers-"))
        clear = self.assets[TEX + "t_clear"]
        ui = self.assets[TEX + "t_stamps"]
        for tex in (clear, ui):
            self.assertFalse(tex.compression_no_alpha or tex.do_scale_mips_for_alpha_coverage)
            self.assertIs(tex.compression_settings, ue.TextureCompressionSettings.TC_EDITOR_ICON)
            self.assertIs(tex.filter, ue.TextureFilter.TF_TRILINEAR)
            self.assertIs(tex.address_x, ue.TextureAddress.TA_CLAMP)
            self.assertIs(tex.address_y, ue.TextureAddress.TA_CLAMP)
        self.assertTrue(ui.srgb)
        self.assertIs(ui.lod_group, ue.TextureGroup.TEXTUREGROUP_UI)
        self.assertIs(ui.mip_gen_settings, ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        self.assertFalse(clear.srgb)
        self.assertIs(clear.mip_gen_settings, ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        rgb = material.inputs[ue.MaterialProperty.MP_BASE_COLOR][0]
        film = rgb.inputs["B"][0].inputs[""][0]
        self.assertIs(film, rgb.inputs["Alpha"][0].inputs[""][0])
        self.assertEqual(film.custom_inputs, set(film.inputs))
        atlas = film.inputs["Stickers"][0]
        self.assertIs(atlas.cls, ue.MaterialExpressionTextureObjectParameter)
        self.assertEqual(atlas.parameter_name, "StickerAtlas")
        self.assertIs(atlas.texture, clear)
        self.assertIs(atlas.sampler_type, ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        switch = film.inputs["StickerOn"][0]
        self.assertEqual((switch.parameter_name, switch.default_value), ("StickerEnabled", 0.0))
        self.assertIsNot(switch, film.inputs["Enabled"][0])
        code = film.code
        self.assertIn("#define P35_STICKERS 1", code)
        self.assertIn("Enabled <= 0.0 && !useStickers", code)
        self.assertEqual(code.count("P35_SAMPLE(Stickers, StickersSampler)"), 1)
        self.assertLess(code.index("[branch] if (Enabled > 0.0)"), code.index("ink = P35_INK("))
        self.assertLess(code.index("ink.a *= saturate(Enabled)"), code.index("[branch] if (useStickers)"))
        overlay = code.split("[branch] if (useStickers)")[1].split("#endif")[0]
        self.assertNotIn("Enabled", overlay)
        self.assertIn("P35_SAMPLE(Stickers, StickersSampler)", overlay)
        self.assertIn("decal.rgb / max(decal.a,", overlay)
        self.assertIn("step(0.04045, s)", overlay)
        self.assertIn("ink.a * (1.0 - decal.a)", overlay)
        self.assertIn("ink.a = decal.a + underneath", overlay)
        self.assertIn("rgb * decal.a + ink.rgb * underneath", overlay)
        self.assertLess(code.index(overlay), code.index("ink.a *= mask"))
        self.assertEqual(code.count("ink.a *= mask"), 1)

    def test_sticker_texture_validation(self):
        self.write_atlas("t_stamps.png", 2048, 1024)
        with self.assertRaisesRegex(FileNotFoundError, "t_clear"):
            self.build()
        self.write_atlas("t_clear.png", 4, 8)
        with self.assertRaisesRegex(ValueError, "4×4"):
            self.build()
        self.write_atlas("t_clear.png", 4, 4)
        self.write_atlas("t_stamps.png", 1024, 1024)
        with self.assertRaisesRegex(ValueError, "2048×1024"):
            self.build()
        self.assertFalse(self.assets)

    def write_mesh(self, model, *indices):
        meshes = self.source / "meshes"
        meshes.mkdir(exist_ok=True)
        # По одному треугольнику на секцию, как в P35Mesh.h.
        data = bytearray(struct.pack("<4sII", b"P35M", 1, len(indices)))
        for index in indices:
            data.extend(struct.pack("<3I", index, 3, 3))
            for x, y in ((0, 0), (1, 0), (0, 1)):
                data.extend(struct.pack("<8fI", x, y, 0, 0, 0, 1, x, y, 0xffffffff))
            data.extend(struct.pack("<3I", 0, 1, 2))
        path = meshes / f"{model}.p35"
        path.write_bytes(data)
        return path

    def test_matiz_contact_patch(self):
        self.rows[1] = dict(self.rows[0], base="", normal="")
        self.rows.append(dict(self.rows[0], normal="", metallic=0, roughness=1, emission=0))
        self.write_mesh("klassik_wheel_fl", 1)
        self.write_mesh("mod_tyre_0_l", 3, 2)
        self.build()
        output = self.ue.MaterialProperty.MP_WORLD_POSITION_OFFSET
        for slot, kind in [("StockTyre", "StockTyre"), ("3", "Tyre"), ("2", "TyrePrint")]:
            parent = self.assets[ROOT + "MI_" + slot].parent
            self.assertIs(parent, self.assets[ROOT + "M_" + kind])
            offset = parent.inputs[output][0]
            contact = offset.inputs[""][0]
            self.assertEqual(contact.code, self.script["TYRE_CONTACT"])
            loss = contact.inputs["DropCM"][0]
            self.assertTrue(loss.use_custom_primitive_data)
            self.assertEqual(loss.primitive_data_index, 0)
            self.assertEqual(loss.default_value, 0.)
        self.assertNotIn(output, self.assets[ROOT + "MI_1"].parent.inputs)
        wheel = self.assets[ROOT + "MI_StockWheel"].parent
        self.assertIs(wheel, self.assets[ROOT + "M_StockWheel"])
        self.assertNotIn(output, wheel.inputs)
        grain = wheel.inputs[self.ue.MaterialProperty.MP_ROUGHNESS][0]
        self.assertIn(self.script["MOULD_FINISH"], grain.code)
        self.assertIn("#define P35_TYRE 1", grain.code)

    def crash_setup(self):
        self.rows.append(dict(self.rows[0], type="Paint", paintColor=[.4, .1, .3],
                              clearCoat=.9, clearCoatRoughness=.1, flakeStrength=.75))
        self.write_atlas("t_clear.png", 4, 4)
        self.write_atlas("t_wrap_00.png")
        self.write_mesh("saray_base", 0, 1, 3)
        self.write_mesh("mod_hood_0", 2, 3)

    def test_vertex_finish_on_surface_and_crash_surface(self):
        self.crash_setup()
        self.rows.append(dict(self.rows[0], base="", normal=""))
        self.write_mesh("mod_hood_6", 4)
        self.build()
        ue, prop = self.ue, self.ue.MaterialProperty
        stamp = self.script["STAMP"]
        for prefix in ("", "Crash"):
            material = self.assets[ROOT + "M_" + prefix + "Surface"]
            rough = material.inputs[prop.MP_ROUGHNESS][0]
            metal = material.inputs[prop.MP_METALLIC][0]
            if prefix == "Crash":
                # Микрорельеф пластика читает декодированные свойства поверхности.
                self.assertIs(rough.cls, ue.MaterialExpressionCustom)
                self.assertIs(rough.output_type, ue.CustomMaterialOutputType.CMOT_FLOAT1)
                self.assertIn(self.script["MOULD_FINISH"], rough.code)
                self.assertIn("#define P35_TYRE 0", rough.code)
                self.assertIs(rough.inputs["SourceMetal"][0], metal)
                rough = rough.inputs["SourceRough"][0]
            for mask, channels in ((rough, (True, False)), (metal, (False, True))):
                self.assertIs(mask.cls, ue.MaterialExpressionComponentMask)
                self.assertEqual((mask.r, mask.g, mask.b, mask.a), (*channels, False, False))
            decode = rough.inputs[""][0]
            self.assertIs(metal.inputs[""][0], decode)
            self.assertIs(decode.cls, ue.MaterialExpressionCustom)
            self.assertIs(decode.output_type, ue.CustomMaterialOutputType.CMOT_FLOAT2)
            uv = decode.inputs["VertexUV"][0]
            self.assertIs(uv.cls, ue.MaterialExpressionTextureCoordinate)
            self.assertEqual(uv.coordinate_index, 0)
            for key, param in (("HasBase", "UseMap"), ("HasNormal", "UseNormal"),
                               ("SourceRough", "Roughness"), ("SourceMetal", "Metallic")):
                self.assertEqual(decode.inputs[key][0].parameter_name, param)
            # Обе карты запрещают подмену UV, включая вариант только с рельефом.
            code = "".join(decode.code.split())
            for part in ("-12.0-VertexUV", "HasBase+HasNormal<0.5", "all(pairValue>=-0.001)",
                         "all(pairValue<=1.001)", "clamp(pairValue,float2(0.045,0.0),float2(1.0,1.0))",
                         "returnfloat2(SourceRough,SourceMetal);"):
                self.assertIn(part, code)
            for index, enabled in ((0, 1), (4, 0)):
                instance = self.assets[ROOT + ("MI_Crash_" if prefix else "MI_") + str(index)]
                self.assertIs(instance.parent, material)
                for key in ("UseMap", "UseNormal"):
                    self.assertEqual(instance.parameters[key], enabled)
            # Проект со старыми графами пересобирает ровно два материала, один раз.
            self.assertIn("-rm1-", material.metadata[stamp])
            material.metadata[stamp] = material.metadata[stamp].replace("-rm1-", "-")
        recompile = ue.MaterialEditingLibrary.recompile_material
        recompile.reset_mock()
        self.build()
        self.build()
        self.assertEqual(recompile.call_count, 2)
        self.assertEqual({c.args[0].get_name() for c in recompile.call_args_list},
                         {"M_Surface", "M_CrashSurface"})

    def test_rain_card_hdr_depth_and_opacity(self):
        self.build()
        ue, rain = self.ue, self.assets[ROOT + "M_Rain"]
        prop = ue.MaterialProperty
        ue.log.assert_any_call("POSADKA_RAIN_OK materials=1")
        self.assertIs(rain.blend_mode, ue.BlendMode.BLEND_TRANSLUCENT)
        self.assertIs(rain.shading_model, ue.MaterialShadingModel.MSM_UNLIT)
        self.assertTrue(rain.two_sided and rain.enable_responsive_aa)
        self.assertFalse(rain.disable_depth_test)
        self.assertEqual(set(rain.inputs), {prop.MP_EMISSIVE_COLOR, prop.MP_OPACITY})
        rgb = rain.inputs[prop.MP_EMISSIVE_COLOR][0]
        alpha = rain.inputs[prop.MP_OPACITY][0]
        self.assertTrue(rgb.r and rgb.g and rgb.b and not rgb.a)
        self.assertTrue(alpha.a and not (alpha.r or alpha.g or alpha.b))
        particle = rgb.inputs[""][0]
        self.assertIs(particle, alpha.inputs[""][0])
        self.assertEqual(particle.inputs["UV0"][0].coordinate_index, 0)
        self.assertEqual(particle.inputs["Meta"][0].coordinate_index, 1)
        vertex = particle.inputs["Pigment"][0]
        self.assertIs(vertex.cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(particle.inputs["Coverage"], (vertex, "A"))
        depth = particle.inputs["SoftDepth"][0]
        self.assertIs(depth.cls, ue.MaterialExpressionDepthFade)
        self.assertEqual((depth.fade_distance_default, depth.opacity_default), (8., 1.))
        for fragment in ("clamp(Meta.y,1.0,16000.0)", "abs(UV0*2.0-1.0)", "Meta.x < 0.5",
                         "Meta.x < 1.5", "saturate(Coverage)*shape*soft"):
            self.assertIn(fragment, particle.code)

    def test_rain_on_clear_coat_before_and_after_crash(self):
        self.crash_setup()
        self.rows.append(CARBON.copy())
        self.write_mesh("mod_hood_1", 4)
        self.build()
        ue, db = self.ue, self.assets
        prop = ue.MaterialProperty
        src, dst = ue.MaterialVectorCoordTransformSource, ue.MaterialVectorCoordTransform
        for prefix in ("", "Crash"):
            for kind in ("Paint", "Carbon", "Glass"):
                normal = db[ROOT + "M_" + prefix + kind].inputs[prop.MP_NORMAL][0]
                self.assertIs(normal.cls, ue.MaterialExpressionAdd)
                tangent = normal.inputs["B"][0]
                self.assertIs(tangent.transform_source_type, src.TRANSFORMSOURCE_WORLD)
                self.assertIs(tangent.transform_type, dst.TRANSFORM_TANGENT)
                world = tangent.inputs[""][0]
                self.assertIs(world.transform_source_type, src.TRANSFORMSOURCE_LOCAL)
                self.assertIs(world.transform_type, dst.TRANSFORM_WORLD)
                drops = world.inputs[""][0]
                self.assertEqual(drops.code, self.script["RAIN_BEADS"])
                self.assertIs(drops.inputs["LocalCM"][0].included_offsets,
                              ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
                for pin, key in (("Amount", "RainAmount"), ("Seconds", "RainSeconds")):
                    self.assertIs(drops.inputs[pin][0].collection, db[WEATHER])
                    self.assertEqual(drops.inputs[pin][0].parameter_name, key)
                self.assertIn("if (Amount <= 0.0) return float3(0,0,0)", drops.code)
                self.assertLess(drops.code.index("Amount <= 0.0"), drops.code.index("ddx("))
                self.assertNotIn("Texture2D", drops.code)
        graph = ue.MaterialEditingLibrary
        graph.recompile_material.reset_mock()
        settings = db[WEATHER].scalar_parameters
        original = settings[0]
        settings.pop()
        self.build()
        self.assertIs(db[WEATHER].scalar_parameters[0], original)
        self.assertCountEqual([c.args[0].get_name() for c in graph.recompile_material.call_args_list],
                              ["M_Paint", "M_CrashPaint", "M_Carbon", "M_CrashCarbon", "M_Glass", "M_CrashGlass"])

    def test_weather_graph_and_repeat(self):
        self.crash_setup()
        self.rows.extend([dict(self.rows[0], roadSurface=role) for role in ("road", "dirt")])
        self.write_mesh("city_9", 0, 4, 5)
        self.write_mesh("garage", 0)
        self.build()
        db, ue = self.assets, self.ue
        ue.log.assert_any_call("POSADKA_WEATHER_OK roads=2")
        collection, road = db[WEATHER], db[ROOT + "M_Road"]
        self.assertIsInstance(collection, ue.MaterialParameterCollection)
        wet = collection.scalar_parameters[0]
        self.assertEqual([(p.parameter_name, p.default_value) for p in collection.scalar_parameters],
                         [("RoadWetness", 0.), ("RainAmount", 0.), ("RainSeconds", 0.)])
        for number in (4, 5):
            mi = db[ROOT + f"MI_{number}"]
            self.assertIs(mi.parent, road)
            self.assertEqual(mi.parameters["DirtRoad"], number - 4)
            self.assertEqual(mi.parameters["Roughness"], .6)
            self.assertEqual(mi.parameters["Metallic"], .1)
            self.assertEqual(mi.parameters["UseNormal"], 1)
            self.assertEqual(mi.parameters["UseMap"], 1)
        self.assertIs(db[ROOT + "MI_0"].parent, db[ROOT + "M_Surface"])
        self.assertIs(db[ROOT + "MI_Crash_0"].parent, db[ROOT + "M_CrashSurface"])
        self.assertNotIn("DirtRoad", db[ROOT + "MI_0"].parameters)
        prop = ue.MaterialProperty
        albedo = road.inputs[prop.MP_BASE_COLOR][0]
        self.assertIs(albedo.inputs["A"][0].inputs["A"][0].cls, ue.MaterialExpressionVertexColor)
        combined = road.inputs[prop.MP_NORMAL][0]
        self.assertIs(combined.cls, ue.MaterialExpressionAdd)
        normal = combined.inputs["A"][0]
        self.assertEqual(normal.inputs["A"][0].inputs["B"][0].parameter_name, "NormalMap")
        self.assertEqual(normal.inputs["B"][0].constant, (0, 0, 1, 1))
        rgb = albedo.inputs["B"][0]
        rough = road.inputs[prop.MP_ROUGHNESS][0]
        flatten = normal.inputs["Alpha"][0]
        film = rough.inputs[""][0]
        ripple = combined.inputs["B"][0]
        self.assertIs(ripple.transform_source_type, ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
        self.assertIs(ripple.transform_type, ue.MaterialVectorCoordTransform.TRANSFORM_TANGENT)
        self.assertEqual(ripple.inputs[""], (film, "RippleWS"))
        self.assertEqual(film.additional_outputs[0].output_name, "RippleWS")
        self.assertIs(film.additional_outputs[0].output_type, ue.CustomMaterialOutputType.CMOT_FLOAT3)
        self.assertEqual(film.inputs["Amount"][0].parameter_name, "RainAmount")
        self.assertEqual(film.inputs["Seconds"][0].parameter_name, "RainSeconds")
        self.assertIn("saturate(Amount)*slope", film.code)
        self.assertIn("1536u : 1024u", film.code)
        self.assertLess(film.code.index("RippleWS = float3(0,0,0)"), film.code.index("return float3("))
        for i, mask in enumerate((rgb, rough, flatten)):
            self.assertIs(mask.inputs[""][0], film)
            self.assertEqual((mask.r, mask.g, mask.b, mask.a), (i == 0, i == 1, i == 2, False))
        self.assertIs(film.output_type, ue.CustomMaterialOutputType.CMOT_FLOAT3)
        self.assertIs(film.inputs["WorldCM"][0].cls, ue.MaterialExpressionWorldPosition)
        self.assertEqual(film.inputs["Dirt"][0].parameter_name, "DirtRoad")
        self.assertEqual(film.inputs["SourceRough"][0].parameter_name, "Roughness")
        wet_input = film.inputs["Wetness"][0]
        self.assertIs(wet_input.cls, ue.MaterialExpressionCollectionParameter)
        self.assertIs(wet_input.collection, collection)
        self.assertEqual(wet_input.parameter_name, "RoadWetness")
        self.assertIn("if (rain <= 0.0) return float3(PigmentGain, SourceRough, 0.0);", film.code)
        self.assertIn("WorldCM.xy * 0.01", film.code)
        self.assertIn("fwidth(p)", film.code)
        self.assertNotIn("Texture2DSample", film.code)
        lib, graph = ue.EditorAssetLibrary, ue.MaterialEditingLibrary
        expressions = graph.create_material_expression.call_args_list
        self.assertCountEqual([c.args[0].get_name() for c in expressions if c.args[1] is wet_input.cls],
                              ["M_Road"] * 3 + ["M_Paint", "M_Glass", "M_CrashPaint", "M_CrashGlass"] * 2)
        lib.save_loaded_asset.reset_mock()
        graph.recompile_material.reset_mock()
        self.build()
        lib.save_loaded_asset.assert_not_called()
        graph.recompile_material.assert_not_called()
        self.assertIs(collection.scalar_parameters[0], wet)
        # Утрачены параметры. Повторно собираются только графы со ссылкой на коллекцию.
        collection.scalar_parameters = []
        self.build()
        self.assertCountEqual([c.args[0].get_name() for c in graph.recompile_material.call_args_list],
                              ["M_Road", "M_Paint", "M_CrashPaint", "M_Glass", "M_CrashGlass"])
        self.assertEqual(lib.save_loaded_asset.call_count, 6)
        self.assertEqual(collection.scalar_parameters[0].parameter_name, "RoadWetness")

    def ground_setup(self):
        for texture in ("yard", "n_yard", "mud", "n_mud"):
            self.write_atlas(texture + ".png")
        self.rows[0].update(ground=True, yardBase="yard", yardNormal="n_yard", mudBase="mud", mudNormal="n_mud")
        self.write_mesh("city_1", 0)
        self.write_mesh("detail_1", 0, 2)

    def test_ground_layers_and_shared_weather(self):
        self.ground_setup()
        self.rows.append(dict(self.rows[0], yardBase="leaves"))
        self.rows.append(dict(self.rows[0], meadow=True, ground=False, base="", normal=""))
        self.rows.append(dict(self.rows[0], ground=False, roadSurface="road"))
        self.write_mesh("city_2", 3, 5)
        self.write_mesh("tuft_0", 4)
        self.build()
        db, ue = self.assets, self.ue
        prop, channels = ue.MaterialProperty, ue.CustomMaterialOutputType
        ue.log.assert_any_call("POSADKA_GROUND_OK instances=2")
        ue.log.assert_any_call("POSADKA_MEADOW_OK instances=1")
        ue.log.assert_any_call("POSADKA_WEATHER_OK roads=1")
        ground = db[ROOT + "M_Ground"]
        self.assertIs(ground.blend_mode, ue.BlendMode.BLEND_OPAQUE)
        self.assertTrue(ground.tangent_space_normal)
        layers, pin = ground.inputs[prop.MP_BASE_COLOR]
        self.assertEqual(pin, "")
        self.assertIs(layers.output_type, channels.CMOT_FLOAT3)
        self.assertEqual(ground.inputs[prop.MP_NORMAL], (layers, "GroundNormal"))
        self.assertEqual(ground.inputs[prop.MP_ROUGHNESS], (layers, "GroundRoughness"))
        self.assertEqual({extra.output_name: extra.output_type for extra in layers.additional_outputs},
                         {"GroundNormal": channels.CMOT_FLOAT3, "GroundRoughness": channels.CMOT_FLOAT1})
        self.assertIs(layers.inputs["Region"][0].cls, ue.MaterialExpressionVertexColor)
        self.assertEqual(layers.inputs["UV0"][0].coordinate_index, 0)
        self.assertIs(layers.inputs["WorldCM"][0].cls, ue.MaterialExpressionWorldPosition)
        self.assertIs(layers.inputs["Wetness"][0].collection, db[WEATHER])
        self.assertEqual(layers.inputs["Wetness"][0].parameter_name, "RoadWetness")
        self.assertEqual(layers.inputs["SourceRough"][0].parameter_name, "Roughness")
        maps = {"BaseMap": "wall", "NormalMap": "n_wall", "YardMap": "yard", "YardNormal": "n_yard",
                "MudMap": "mud", "MudNormal": "n_mud"}
        for key, name in maps.items():
            node = layers.inputs[key][0]
            self.assertIs(node.cls, ue.MaterialExpressionTextureObjectParameter)
            self.assertEqual(node.parameter_name, key)
            normal = name.startswith("n_")
            self.assertEqual(node.texture.flip_green_channel, normal)
            self.assertEqual(node.texture.srgb, not normal)
            self.assertIs(node.sampler_type, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal
                          else ue.MaterialSamplerType.SAMPLERTYPE_COLOR)
            self.assertIs(db[ROOT + "MI_0"].parameters[key], db[TEX + name])
        self.assertIs(db[ROOT + "MI_3"].parent, ground)
        self.assertIs(db[ROOT + "MI_3"].parameters["YardMap"], db[TEX + "leaves"])
        self.assertEqual(set(db[ROOT + "MI_0"].parameters), set(maps) | {"Roughness"})
        for text in ("0.27/0.42", "0.36/0.42", "mul(nb,spin)", "GroundNormal = normalize",
                     "mask.r", "mask.g", "mask.b", "fwidth(p)", "slope*mud*(1.0-sand)"):
            self.assertIn(text, layers.code)
        graph = ue.MaterialEditingLibrary
        graph.recompile_material.reset_mock()
        self.build()
        graph.recompile_material.assert_not_called()
        db[WEATHER].scalar_parameters.clear()
        self.build()
        rebuilt = [c.args[0].get_name() for c in graph.recompile_material.call_args_list]
        self.assertCountEqual(rebuilt, ["M_Road", "M_Ground", "M_Meadow", "M_Paint", "M_Glass"])

    def test_meadow_wind_and_fade(self):
        self.rows[0].update(meadow=True, base="", normal="", roughness=.81)
        self.rows.append(dict(self.rows[0], meadow=False))
        self.write_mesh("tuft_4", 0)
        self.write_mesh("tuft_5", 3)
        self.build()
        db, ue = self.assets, self.ue
        prop = ue.MaterialProperty
        meadow = db[ROOT + "M_Meadow"]
        self.assertIs(db[ROOT + "MI_0"].parent, meadow)
        self.assertEqual(db[ROOT + "MI_0"].parameters, {"Roughness": .81})
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Surface"])
        self.assertNotIn(prop.MP_WORLD_POSITION_OFFSET, db[ROOT + "M_Surface"].inputs)
        self.assertNotIn(ROOT + "M_Road", db)
        self.assertTrue(meadow.used_with_instanced_static_meshes and meadow.dither_opacity_mask)
        self.assertFalse(meadow.two_sided)
        self.assertIs(meadow.blend_mode, ue.BlendMode.BLEND_MASKED)
        self.assertIs(meadow.shading_model, ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        self.assertIs(meadow.inputs[prop.MP_OPACITY_MASK][0].cls, ue.MaterialExpressionPerInstanceFadeAmount)
        wind = meadow.inputs[prop.MP_WORLD_POSITION_OFFSET][0]
        self.assertIs(wind.inputs["WorldCM"][0].cls, ue.MaterialExpressionWorldPosition)
        self.assertIs(wind.inputs["Seconds"][0].cls, ue.MaterialExpressionTime)
        self.assertEqual(wind.inputs["UV0"][0].coordinate_index, 0)
        self.assertIn("clamp(UV0.y,0.0,1.8)", wind.code)
        self.assertIn("min(7.5,9.0*heightM)*smoothstep(0.0,0.28,heightM)", wind.code)
        self.assertGreater(meadow.max_world_position_offset_displacement, 7.5)
        rgb = meadow.inputs[prop.MP_BASE_COLOR][0]
        self.assertIs(meadow.inputs[prop.MP_SUBSURFACE_COLOR][0].inputs["A"][0], rgb)
        tint = rgb.inputs[""][0]
        self.assertIs(tint.inputs["Wetness"][0].collection, db[WEATHER])
        self.assertIs(tint.inputs["Pigment"][0].cls, ue.MaterialExpressionVertexColor)
        alpha = meadow.inputs[prop.MP_ROUGHNESS][0]
        self.assertTrue(alpha.a)
        self.assertIs(alpha.inputs[""][0], tint)

    def test_canopy_alpha_weather_and_wind(self):
        # Обновление старого пакета. У обычных Cutout прежний родитель,
        # у берёз и городских кустов общий новый граф, текстура та же.
        self.rows.append(dict(self.rows[2], base="wall"))
        self.write_mesh("nature_0", 2)
        self.write_mesh("detail_12", 2, 3)
        self.build()
        db, ue = self.assets, self.ue
        self.assertNotIn(ROOT + "M_Canopy", db)
        self.assertIs(db[ROOT + "MI_2"].parent, db[ROOT + "M_Cutout"])
        self.rows[2].update(canopy=True, roughness=1., opacity=1.)
        self.build()
        ue.log.assert_any_call("POSADKA_CANOPY_OK instances=1")
        graph, prop = ue.MaterialEditingLibrary, ue.MaterialProperty
        canopy = db[ROOT + "M_Canopy"]
        self.assertIs(db[ROOT + "MI_2"].parent, canopy)
        self.assertEqual(db[ROOT + "MI_2"].parameters,
                         {"BaseMap": db[TEX + "leaves"], "Roughness": 1., "Opacity": 1.})
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Cutout"])
        self.assertNotIn(prop.MP_WORLD_POSITION_OFFSET, db[ROOT + "M_Cutout"].inputs)
        self.assertTrue(canopy.used_with_instanced_static_meshes and canopy.two_sided)
        self.assertFalse(canopy.dither_opacity_mask)
        self.assertIs(canopy.blend_mode, ue.BlendMode.BLEND_MASKED)
        self.assertIs(canopy.shading_model, ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
        rgb = canopy.inputs[prop.MP_BASE_COLOR][0]
        self.assertIs(canopy.inputs[prop.MP_SUBSURFACE_COLOR][0].inputs["A"][0], rgb)
        tint = rgb.inputs[""][0]
        self.assertIs(tint.inputs["Wetness"][0].collection, db[WEATHER])
        self.assertIs(tint.inputs["WorldCM"][0].cls, ue.MaterialExpressionWorldPosition)
        self.assertIn("float3 tint", tint.code)
        self.assertIn("0.24*wet", tint.code)
        self.assertIs(canopy.inputs[prop.MP_ROUGHNESS][0].inputs[""][0], tint)
        pigment = tint.inputs["Pigment"][0]
        self.assertIs(pigment.inputs["A"][0].cls, ue.MaterialExpressionVertexColor)
        sample = pigment.inputs["B"][0]
        self.assertEqual((sample.parameter_name, sample.const_coordinate), ("BaseMap", 0))
        self.assertIs(sample.texture, db[TEX + "leaves"])
        cut = canopy.inputs[prop.MP_OPACITY_MASK][0]
        self.assertEqual(cut.inputs["A"], (sample, "A"))
        self.assertEqual(cut.inputs["B"][0].parameter_name, "Opacity")
        self.assertEqual(canopy.opacity_mask_clip_value, .30)
        self.assertEqual(sample.texture.alpha_coverage_thresholds, (0., 0., 0., canopy.opacity_mask_clip_value))
        self.assertTrue(sample.texture.do_scale_mips_for_alpha_coverage)
        self.assertFalse(sample.texture.compression_no_alpha)
        self.assertIs(sample.texture.compression_settings, ue.TextureCompressionSettings.TC_BC7)
        self.assertIs(sample.texture.mip_gen_settings, ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
        wind = canopy.inputs[prop.MP_WORLD_POSITION_OFFSET][0]
        self.assertIs(wind.inputs["Seconds"][0].cls, ue.MaterialExpressionTime)
        self.assertIs(wind.inputs["WorldCM"][0], tint.inputs["WorldCM"][0])
        self.assertIs(wind.inputs["UV0"][0], tint.inputs["UV0"][0])
        self.assertIn("saturate(1.0-UV0.y)", wind.code)
        self.assertIn("float flex = tip*tip", wind.code)
        self.assertIn(self.script["WIND_FIELD"], wind.code)
        self.assertIn(self.script["WIND_FIELD"], self.script["MEADOW_WIND"])
        graph.recompile_material.reset_mock()
        ue.EditorAssetLibrary.save_loaded_asset.reset_mock()
        self.build()
        graph.recompile_material.assert_not_called()
        ue.EditorAssetLibrary.save_loaded_asset.assert_not_called()

    def test_canopy_requires_leaf_cards(self):
        original = dict(self.rows[2], canopy=True)
        self.write_mesh("nature_5", 2)
        for change in [dict(canopy=1), dict(meadow=True), dict(ground=True), dict(type="Surface"),
                       dict(base=""), dict(normal="n_wall"), dict(roadSurface="road")]:
            with self.subTest(change=change):
                self.rows[2] = dict(original, **change)
                with self.assertRaisesRegex(ValueError, "MI_2"):
                    self.build()
                self.assertFalse(self.assets)
        self.rows[2] = original
        self.write_mesh("garage", 2)
        with self.assertRaisesRegex(ValueError, "garage.p35"):
            self.build()
        self.assertFalse(self.assets)

    def test_landscape_rejects_invalid_textures_and_nonterrain_owners(self):
        self.ground_setup()
        original = self.rows[0].copy()
        for change in [dict(ground=1), dict(meadow=True), dict(type="Glass"), dict(roadSurface="road"),
                       dict(normal=""), dict(mudBase="n_yard"), dict(mudNormal="yard"),
                       dict(yardBase="missing"), dict(yardNormal=None)]:
            with self.subTest(change=change):
                self.rows[0] = dict(original, **change)
                with self.assertRaisesRegex(ValueError, "MI_0"):
                    self.build()
                self.assertFalse(self.assets)
        self.rows[0] = original
        self.write_mesh("garage", 0)
        with self.assertRaisesRegex(ValueError, "garage.p35"):
            self.build()
        self.write_mesh("garage", 2)
        self.rows.append(dict(self.rows[0], ground=False, meadow=True, base="", normal=""))
        self.write_mesh("tuft_5", 3)
        with self.assertRaisesRegex(ValueError, "tuft_5.p35"):
            self.build()
        self.assertFalse(self.assets)

    def test_legacy_road_and_shared_materials_stay_dry(self):
        # При отсутствии ролей учитывается точная пара текстур и принадлежность
        # только городским мешам. Индексы исходного пакета намеренно меняем.
        asphalt, dirt = list(self.script["LEGACY_ROADS"])
        for key in (*asphalt, *dirt):
            (self.source / "textures" / (key + ".png")).write_bytes(key.encode())
        for base, normal in (asphalt, dirt, (asphalt[0], dirt[1]), asphalt):
            self.rows.append(dict(self.rows[0], base=base, normal=normal))
        self.write_mesh("city_42", 0, 3, 4, 5, 6)
        self.write_mesh("garage", 6)
        self.write_mesh("saray", 4)
        self.build()
        db = self.assets
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Road"])
        self.assertEqual(db[ROOT + "MI_3"].parameters["DirtRoad"], 0)
        for number in (0, 4, 5, 6):
            self.assertIs(db[ROOT + f"MI_{number}"].parent, db[ROOT + "M_Surface"])
        # При появлении явных ролей старые совпадения больше не применяются.
        self.rows[0]["roadSurface"] = "dirt"
        self.build()
        self.assertIs(db[ROOT + "MI_0"].parent, db[ROOT + "M_Road"])
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Surface"])
        self.assertNotIn("DirtRoad", db[ROOT + "MI_3"].parameters)

    def test_invalid_road_metadata_and_foreign_collection(self):
        self.write_mesh("city_21", 0)
        self.rows[0]["roadSurface"] = "garage"
        with self.assertRaisesRegex(ValueError, "roadSurface"):
            self.build()
        self.assertFalse(self.assets)
        self.rows[0]["roadSurface"] = "road"
        self.assets[WEATHER] = self.ue.MaterialParameterCollection(WEATHER)
        with self.assertRaisesRegex(RuntimeError, "сторонний"):
            self.build()

    def test_crash_variants_only_for_body(self):
        self.crash_setup()
        for name in ("mod_disc_0", "mod_tyre_1", "mod_rims_9", "mod_caliper_5", "tile_42", "saray_tuned"):
            self.write_mesh(name, len(self.rows))
            self.rows.append(self.rows[0].copy())
        self.build()
        db, ue = self.assets, self.ue
        self.assertEqual({k for k in db if k.startswith(ROOT + "MI_Crash_")},
                         {ROOT + f"MI_Crash_{i}" for i in range(4)})
        ue.log.assert_any_call("POSADKA_CRASH_OK materials=4 instances=4")
        ue.log.assert_called_with("POSADKA_MATERIALS_OK materials=6 textures=7 instances=10")
        for i in range(4):
            original, deformed = db[ROOT + f"MI_{i}"], db[ROOT + f"MI_Crash_{i}"]
            self.assertIs(deformed.parent, db[ROOT + "M_Crash" + self.rows[i]["type"]])
            self.assertEqual(original.parameters, deformed.parameters)
            self.assertEqual(original.parent.two_sided, deformed.parent.two_sided)
            self.assertIs(original.parent.blend_mode, deformed.parent.blend_mode)
            self.assertFalse(getattr(deformed.parent, "used_with_instanced_static_meshes", False))
            self.assertNotIn(ue.MaterialProperty.MP_WORLD_POSITION_OFFSET, original.parent.inputs)
        self.assertEqual(db[ROOT + "M_CrashCutout"].opacity_mask_clip_value, .33)
        self.assertIn(ue.MaterialProperty.MP_OPACITY_MASK, db[ROOT + "M_CrashCutout"].inputs)
        ue.EditorAssetLibrary.save_loaded_asset.reset_mock()
        self.build()
        ue.EditorAssetLibrary.save_loaded_asset.assert_not_called()
        self.rows[0]["normal"] = ""
        self.build()
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count, 2)
        self.assertNotIn("NormalMap", db[ROOT + "MI_Crash_0"].parameters)

    def test_stock_crash_variants(self):
        # Второй запуск на старом пакете должен создать недостающие экземпляры,
        # сохранив обычные версии для машин трафика.
        self.crash_setup()
        bodies = ("klassik", "klin", "torp", "partner", "granit", "dps")
        for model in bodies:
            self.rows.append(dict(self.rows[3], paintColor=[.01 * len(self.rows), .2, .35]))
        for model in ("saray_steering", "saray", "driver_klassik", "klassik_fl"):
            self.write_mesh(model, len(self.rows))
            self.rows.append(self.rows[0].copy())
        self.build()
        for index, model in enumerate(bodies, 4):
            self.assertNotIn(ROOT + f"MI_Crash_{index}", self.assets)
            self.write_mesh(model, index, 0, 1, 2)
        self.ue.EditorAssetLibrary.save_loaded_asset.reset_mock()
        self.build()
        self.assertEqual(self.ue.EditorAssetLibrary.save_loaded_asset.call_count, len(bodies))
        self.assertEqual({k for k in self.assets if k.startswith(ROOT + "MI_Crash_")},
                         {ROOT + f"MI_Crash_{i}" for i in range(4 + len(bodies))})
        for index in range(4, 4 + len(bodies)):
            self.assertEqual(self.assets[ROOT + f"MI_Crash_{index}"].parameters,
                             self.assets[ROOT + f"MI_{index}"].parameters)
        self.write_mesh("dps", 850)
        with self.assertRaisesRegex(ValueError, "MI_850"):
            self.build()

    def test_crash_source_validation(self):
        self.write_mesh("saray_base", 0)
        with self.assertRaisesRegex(FileNotFoundError, "t_clear"):
            self.build()
        self.write_atlas("t_clear.png", 4, 4)
        path = self.write_mesh("mod_skirt_1", 0, 1)
        path.write_bytes(path.read_bytes()[:-1])
        with self.assertRaisesRegex(ValueError, "P35M"):
            self.build()
        self.write_mesh("mod_skirt_1", 850)
        with self.assertRaisesRegex(ValueError, "MI_850"):
            self.build()
        self.assertFalse(self.assets)

    def test_crash_field_and_local_normals(self):
        self.crash_setup()
        self.build()
        db, ue = self.assets, self.ue
        prop = ue.MaterialProperty
        src, dst = ue.MaterialVectorCoordTransformSource, ue.MaterialVectorCoordTransform

        def transformed(node, origin, target):
            self.assertIs(node.cls, ue.MaterialExpressionTransform)
            self.assertIs(node.transform_source_type, origin)
            self.assertIs(node.transform_type, target)
            return node.inputs[""][0]

        for kind in ("Surface", "Paint", "Glass", "Cutout"):
            material = db[ROOT + "M_Crash" + kind]
            shift = transformed(material.inputs[prop.MP_WORLD_POSITION_OFFSET][0],
                                src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD)
            position = shift.inputs["LocalCM"][0]
            self.assertIs(position.included_offsets, ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
            self.assertIs(position.local_origin, ue.LocalPositionOrigin.PRIMITIVE)
            field, enabled = shift.inputs["Field"][0], shift.inputs["Enabled"][0]
            self.assertIs(field.texture, db[TEX + "t_clear"])
            self.assertIs(field.sampler_type, ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            self.assertEqual((field.parameter_name, enabled.parameter_name, enabled.default_value),
                             ("CrashField", "CrashEnabled", 0.0))
            normal = material.inputs[prop.MP_NORMAL][0]
            if kind in ("Paint", "Glass"):
                normal = normal.inputs["A"][0]
            if kind == "Surface":
                # Рельеф от той же ноды, что меняет шероховатость, добавлен после удара.
                self.assertIs(normal.cls, ue.MaterialExpressionAdd)
                grain = transformed(normal.inputs["B"][0], src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_TANGENT)
                mould = transformed(grain, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD)
                self.assertIs(mould, material.inputs[prop.MP_ROUGHNESS][0])
                self.assertEqual(grain.inputs[""][1], "MouldSlope")
                self.assertIs(mould.inputs["LocalCM"][0].included_offsets, ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
                normal = normal.inputs["A"][0]
            if kind == "Paint":
                self.assertIs(normal.cls, ue.MaterialExpressionAdd)
                relief = transformed(normal.inputs["B"][0], src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_TANGENT)
                film, pin = relief.inputs[""]
                self.assertEqual(pin, "FilmSlope")
                self.assertEqual(film.code, self.script["COAT_RELIEF"])
                self.assertIs(film.inputs["LocalCM"][0], position)
                normal = normal.inputs["A"][0]
            self.assertIs(normal.cls, ue.MaterialExpressionAdd)
            mapped = normal.inputs["A"][0]
            self.assertEqual(mapped.inputs["B"][0].parameter_name, "NormalMap")
            world = transformed(normal.inputs["B"][0], src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_TANGENT)
            delta = transformed(world, src.TRANSFORMSOURCE_LOCAL, dst.TRANSFORM_WORLD)
            self.assertTrue(delta.r and delta.g and delta.b and not delta.a)
            impact = delta.inputs[""][0]
            rest = impact.inputs["LocalNormal"][0]
            world = transformed(rest, src.TRANSFORMSOURCE_WORLD, dst.TRANSFORM_LOCAL)
            self.assertIs(transformed(world, src.TRANSFORMSOURCE_TANGENT, dst.TRANSFORM_WORLD), mapped)
            for pin in ("Field", "Enabled", "LocalCM"):
                self.assertIs(shift.inputs[pin][0], impact.inputs[pin][0])
            for expression in (shift, impact):
                code = expression.code
                self.assertIn("#define P35_GLASS " + str(int(kind == "Glass")), code)
                self.assertLess(code.index("Enabled <= 0.5"), code.index("Texture2DSampleLevel"))
                self.assertIn(self.script["CRASH_GRID"], code)
                self.assertIn("#define P35_MOTOR " + str(int(kind == "Surface")), code)
                if kind == "Surface":
                    mask, channel = expression.inputs["Panel"]
                    self.assertIs(mask.cls, ue.MaterialExpressionVertexColor)
                    self.assertEqual(channel, "A")
                    self.assertIn("cross(turn,delta)", code)
                else:
                    self.assertNotIn("Panel", expression.inputs)
                self.assertIn("min(z0 + 1.0, 15.0)", code)
                self.assertIn("16.0*(Z) + 256.0*(B)", code)
                self.assertIn("(q.xy + 0.5) / float2(32.0, 1024.0)", code)
            self.assertIn("dot(lift,lobes*lobes)", shift.code)
            self.assertIn(self.script["FOLD_SLOPE"], impact.code)
            self.assertIn("dt*slope.x+du*slope.y", impact.code)
            for band, axis in enumerate("xyz", 1):
                self.assertIn(f"P35_BAND({band}).rgb * N.{axis}", impact.code)
            self.assertLess(impact.code.index("N -= dot(N, V)"), impact.code.index("P35_BAND(1).rgb"))
            if kind not in ("Paint", "Glass"):
                continue
            rgb = material.inputs[prop.MP_BASE_COLOR][0]
            rough = material.inputs[prop.MP_ROUGHNESS][0]
            wear = rgb.inputs["Alpha"][0].inputs[""][0]
            self.assertIs(wear, rough.inputs["Alpha"][0].inputs[""][0])
            if kind == "Glass":
                opacity = material.inputs[prop.MP_OPACITY][0]
                coverage = opacity.inputs["Alpha"][0]
                self.assertTrue(coverage.b and not (coverage.r or coverage.g or coverage.a))
                self.assertIs(coverage.inputs[""][0], wear)
                self.assertIs(wear.inputs["Field"][0], field)
                self.assertIs(transformed(wear.inputs["LocalView"][0], src.TRANSFORMSOURCE_WORLD,
                                          dst.TRANSFORM_LOCAL).cls, ue.MaterialExpressionCameraVectorWS)
                self.assertEqual(rough.const_b, .64)
                self.assertEqual(opacity.const_b, 1.0)
                pane = opacity.inputs["A"][0].inputs["B"][0]
                self.assertEqual(pane.inputs["BaseOpacity"][0].parameter_name, "Opacity")
                self.assertEqual(pane.code, self.script["WINDSCREEN"])
                self.assertEqual(rgb.inputs["A"][0].inputs[""], (pane, "PrintedColor"))
                self.assertEqual(material.inputs[prop.MP_SPECULAR], (pane, "PaneSpecular"))
                self.assertIn("Texture2DSampleLevel(Field,FieldSampler", wear.code)
                self.assertIn("paneMass +=", wear.code)
                self.assertIn("float sliceZ = j<5 ? 9.0 : 11.0", wear.code)
                self.assertIn("float4 forkRay", wear.code)
                self.assertIn("float3(frost,glint,opacity)", wear.code)
            else:
                metal = material.inputs[prop.MP_METALLIC][0]
                coat, gloss = next(c.args for c in ue.PosadkaPaint.connect_coat.call_args_list
                                   if c.args[0].material is material)
                self.assertIs(rgb.inputs["Alpha"][0], metal.inputs["Alpha"][0])
                self.assertIs(coat.inputs["Alpha"][0], metal.inputs["Alpha"][0])
                self.assertEqual(coat.const_b, 0.0)
                self.assertIs(gloss.inputs["Alpha"][0], rough.inputs["Alpha"][0])
                steel = rgb.inputs["B"][0].inputs["Alpha"][0]
                self.assertTrue(steel.b and not (steel.r or steel.g or steel.a))
                self.assertIs(steel.inputs[""][0], wear)
                for root, primer, bare in ((rough, .83, .37), (metal, .04, .87)):
                    target = root.inputs["B"][0]
                    self.assertIs(target.inputs["Alpha"][0], steel)
                    self.assertEqual((target.const_a, target.const_b), (primer, bare))
                self.assertEqual(wear.inputs["B"][1], "A")
                wear = wear.inputs["A"][0]
                self.assertIn("float3(matte,loss,steel)", wear.code)
                laminate = rgb.inputs["A"][0]
                film = laminate.inputs["B"][0].inputs[""][0]
                self.assertIs(film.inputs["LocalCM"][0], position)
                self.assertIs(laminate.inputs["A"][0].inputs["Alpha"][0].inputs["LocalCM"][0], position)
                facing = film.inputs["LocalNormal"][0]
                self.assertIs(facing.inputs["A"][0].inputs[""][0], rest)
                self.assertIs(facing.inputs["B"][0].cls, ue.MaterialExpressionTwoSidedSign)
                self.assertEqual(film.inputs["UV0"][0].coordinate_index, 0)
                self.assertEqual(film.inputs["Stickers"][0].parameter_name, "StickerAtlas")
            self.assertIs(wear.inputs["LocalCM"][0], position)
            self.assertIs(wear.inputs["NormalDelta"][0], delta)
            self.assertIs(wear.output_type, ue.CustomMaterialOutputType.CMOT_FLOAT3)
            self.assertIs(wear.inputs["Damage"][0].inputs[""][0], impact)
            self.assertTrue(wear.inputs["Damage"][0].a)
            self.assertIn("smoothstep(0.12, 0.85, shift.a)", impact.code)
            self.assertIn("if (Damage <= 0.0) return", wear.code)
            if kind == "Paint":
                self.assertNotIn("Field", wear.inputs)

    def test_wrap_vertex_masks_if_available(self):
        # Проверяем реальные P35M, включая отрицательный U на обвесах.
        # В браузере запрет вычисляется в вершинах. В UE сравниваем
        # интерполированный UV, поэтому треугольник должен иметь одну маску.
        data = SCRIPT.parents[1] / "PosadkaData"
        if not (data / "materials.json").is_file():
            self.skipTest("Для проверки масок нужен экспорт P35M")
        rows = json.loads((data / "materials.json").read_text(encoding="utf-8"))
        meshes = data / "meshes"
        blocked = dark_roof = trim = visible = 0
        for path in (meshes / "saray_base.p35", *meshes.glob("mod_*.p35")):
            body = path.read_bytes()
            offset = 12
            for _ in range(struct.unpack_from("<I", body, 8)[0]):
                number, count, indices = struct.unpack_from("<III", body, offset)
                start = offset + 12
                end = start + count * 36
                offset = end + indices * 4
                if rows[number]["type"] != "Paint":
                    continue
                negative = []
                # UE local Z, UV0.x и линейный RGBA из P35Mesh.h.
                for z, u, r, g, b, alpha in struct.iter_unpack("<8xf12xf4x4B", body[start:end]):
                    self.assertIn(alpha, (0, 255))
                    negative.append(u < -.5)
                    if alpha and u < -.5:
                        blocked += 1
                    elif alpha:
                        visible += 1
                    elif path.stem == "saray_base" and z >= 138.5:
                        self.assertLess(max(r, g, b)/255, .009)
                        dark_roof += 1
                    elif z < 95.5:
                        trim += 1
                if any(negative):
                    for a, b, c in struct.iter_unpack("<III", body[end:offset]):
                        self.assertTrue(negative[a] == negative[b] == negative[c], path.stem)
        self.assertTrue(min(blocked, dark_roof, trim, visible) > 0)

    def test_separate_paint_and_clear_coat(self):
        self.rows.append(dict(self.rows[0], type="Paint", paintColor=[.82, .055, .11],
                              clearCoat=.9, clearCoatRoughness=.065, flakeStrength=.75))
        self.build()
        ue = self.ue
        material = self.assets[ROOT + "M_Paint"]
        self.assertIs(material.shading_model, ue.MaterialShadingModel.MSM_CLEAR_COAT)
        self.assertTrue(material.two_sided)
        self.assertEqual(ue.PosadkaPaint.connect_coat.call_count, 3)
        coat, gloss = next(c.args for c in ue.PosadkaPaint.connect_coat.call_args_list
                           if c.args[0].material is material)
        self.assertEqual(coat.inputs["A"][0].parameter_name, "ClearCoat")
        self.assertEqual(coat.inputs["B"][1], "A")
        relief = gloss.inputs[""][0]
        self.assertTrue(gloss.b and not (gloss.a or gloss.r or gloss.g))
        self.assertEqual(relief.inputs["SourceGloss"][0].parameter_name, "ClearCoatRoughness")
        self.assertEqual(relief.inputs["SourceRough"][0].inputs["B"][0].parameter_name, "Roughness")
        self.assertEqual(relief.inputs["PaintMask"], coat.inputs["B"])
        self.assertEqual(relief.code, self.script["COAT_RELIEF"])
        self.assertIn("sqrt(sqrt(alpha*alpha+variance))", relief.code)
        self.assertIn("smoothstep(.065,.41,cm)", relief.code)
        self.assertIn("if (PaintMask <= 0.) return original", relief.code)
        self.assertNotIn("Texture2D", relief.code)
        normal = material.inputs[ue.MaterialProperty.MP_NORMAL][0].inputs["A"][0]
        self.assertEqual(normal.inputs["B"][0].inputs[""][0].inputs[""], (relief, "FilmSlope"))
        rough = material.inputs[ue.MaterialProperty.MP_ROUGHNESS][0].inputs["A"][0]
        self.assertTrue(rough.g and not (rough.r or rough.b or rough.a))
        self.assertIs(rough.inputs[""][0], relief)
        pigment = material.inputs[ue.MaterialProperty.MP_BASE_COLOR][0]
        flakes = pigment.inputs["Alpha"][0]
        self.assertEqual(flakes.inputs["PaintMask"][1], "A")
        self.assertEqual(flakes.inputs["Strength"][0].parameter_name, "FlakeStrength")
        self.assertIs(flakes.inputs["LocalCM"][0].cls, ue.MaterialExpressionLocalPosition)
        pearl = pigment.inputs["A"][0]
        self.assertEqual(pearl.description, "Pearl pigment")
        self.assertEqual(pearl.inputs["PaintMask"], flakes.inputs["PaintMask"])
        self.assertIs(pearl.inputs["UnitNormal"][0].cls, ue.MaterialExpressionPixelNormalWS)
        self.assertIs(pearl.inputs["UnitView"][0].cls, ue.MaterialExpressionCameraVectorWS)
        self.assertEqual(pearl.inputs["Strength"][0].parameter_name, "PearlStrength")
        dust = pearl.inputs["BaseRGB"][0]
        self.assertIs(dust.inputs["Alpha"][0].inputs[""][0], relief)
        self.assertTrue(dust.inputs["Alpha"][0].r)
        self.assertEqual(dust.inputs["A"][0].inputs["B"][0].inputs["B"][0].parameter_name, "PaintColor")
        params = self.assets[ROOT + "MI_3"].parameters
        self.assertEqual(params["PaintColor"], (.82, .055, .11, 1))
        self.assertEqual(params["FlakeStrength"], .75)
        for index in range(3):
            self.assertNotIn("PaintColor", self.assets[ROOT + f"MI_{index}"].parameters)
        self.rows[3]["paintColor"] = [2, 0, 0]
        with self.assertRaisesRegex(ValueError, "paintColor"):
            self.build()

    def test_carbon_twill_coating_and_crash(self):
        self.crash_setup()
        self.rows.append(CARBON.copy())
        self.write_mesh("mod_hood_2", 3, 4)
        self.write_mesh("mod_mirror_1", 4)
        self.write_mesh("saray_tuned", 4)
        self.build()
        db, ue = self.assets, self.ue
        prop = ue.MaterialProperty
        ue.log.assert_any_call("POSADKA_CRASH_OK materials=5 instances=5")
        ue.log.assert_called_with("POSADKA_MATERIALS_OK materials=7 textures=7 instances=5")
        for prefix, name in (("", "MI_4"), ("Crash", "MI_Crash_4")):
            m = db[ROOT + "M_" + prefix + "Carbon"]
            instance = db[ROOT + name]
            self.assertIs(instance.parent, m)
            self.assertEqual(instance.parameters, dict(Roughness=.42, Metallic=.35, ClearCoat=1,
                                                       ClearCoatRoughness=.065, Opacity=1, Emission=0))
            self.assertIs(m.shading_model, ue.MaterialShadingModel.MSM_CLEAR_COAT)
            self.assertIs(m.blend_mode, ue.BlendMode.BLEND_OPAQUE)
            self.assertTrue(m.two_sided)
            coat, gloss = next(c.args for c in ue.PosadkaPaint.connect_coat.call_args_list
                               if c.args[0].material is m)
            self.assertEqual(coat.parameter_name, "ClearCoat")
            self.assertEqual(m.inputs[prop.MP_METALLIC][0].parameter_name, "Metallic")
            rgb = m.inputs[prop.MP_BASE_COLOR][0]
            rough = m.inputs[prop.MP_ROUGHNESS][0]
            normal = m.inputs[prop.MP_NORMAL][0].inputs["A"][0]
            if prefix:
                wear = rgb.inputs["Alpha"][0].inputs[""][0]
                self.assertIs(wear, rough.inputs["Alpha"][0].inputs[""][0])
                self.assertIs(rough.inputs["Alpha"][0], gloss.inputs["Alpha"][0])
                self.assertIn(self.script["FOLD_PHASE"], wear.code)
                self.assertIn("saturate(Damage)*float2", wear.code)
                self.assertIn("fwidth(fold)", wear.code)
                delta_ws = normal.inputs["B"][0].inputs[""][0]
                delta_local = delta_ws.inputs[""][0]
                self.assertIs(wear.inputs["Damage"][0].inputs[""][0], delta_local.inputs[""][0])
                rgb, rough, gloss, normal = [node.inputs["A"][0] for node in (rgb, rough, gloss, normal)]
            self.assertEqual(gloss.parameter_name, "ClearCoatRoughness")
            self.assertEqual(normal.constant, (0., 0., 1., 1.))
            self.assertIs(rgb.inputs["A"][0].cls, ue.MaterialExpressionVertexColor)
            tone = rgb.inputs["B"][0]
            twill = tone.inputs[""][0]
            self.assertTrue(tone.r and rough.g)
            self.assertIs(twill, rough.inputs[""][0])
            self.assertEqual(twill.inputs["SourceRough"][0].parameter_name, "Roughness")
            position = twill.inputs["LocalCM"][0]
            self.assertIs(position.included_offsets, ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
            self.assertIs(position.local_origin, ue.LocalPositionOrigin.PRIMITIVE)
            self.assertIs(twill.inputs["LocalView"][0].inputs[""][0].cls, ue.MaterialExpressionCameraVectorWS)
            self.assertIs(twill.inputs["LocalNormal"][0].inputs[""][0].inputs[""][0], normal)
            self.assertNotIn("Texture2D", twill.code)
            for fragment in ("pitchCM = 0.5", "frac(phase*0.25)", "fwidth(p)", "smoothstep(0.46,1.5,span)",
                             "rsqrt(1.25+cosNV*cosNV)", "PIXELSHADER && !RAYTRACINGSHADER",
                             "return float2(average,SourceRough)"):
                self.assertIn(fragment, twill.code)
            if prefix:
                shift = m.inputs[prop.MP_WORLD_POSITION_OFFSET][0].inputs[""][0]
                self.assertIs(position, shift.inputs["LocalCM"][0])
                self.assertIs(position, wear.inputs["LocalCM"][0])
                self.assertEqual(shift.inputs["Field"][0].parameter_name, "CrashField")
                self.assertEqual(shift.inputs["Enabled"][0].parameter_name, "CrashEnabled")
                self.assertNotIn("Panel", shift.inputs)
            else:
                self.assertNotIn(prop.MP_WORLD_POSITION_OFFSET, m.inputs)
        ue.EditorAssetLibrary.save_loaded_asset.reset_mock()
        self.build()
        ue.EditorAssetLibrary.save_loaded_asset.assert_not_called()

    def test_carbon_validation_and_upgrade(self):
        self.rows.append(dict(self.rows[0]))
        self.build()
        db = self.assets
        self.assertNotIn(ROOT + "M_Carbon", db)
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Surface"])
        for change in (dict(clearCoat=-1), dict(clearCoatRoughness=None), dict(base="wall"), dict(normal="n_wall")):
            with self.subTest(change=change):
                self.rows[3] = dict(CARBON, **change)
                with self.assertRaisesRegex(ValueError, "MI_3"):
                    self.build()
                self.assertNotIn(ROOT + "M_Carbon", db)
        self.rows[3] = CARBON.copy()
        self.build()
        self.assertIs(db[ROOT + "MI_3"].parent, db[ROOT + "M_Carbon"])
        self.assertNotIn("BaseMap", db[ROOT + "MI_3"].parameters)
        self.assertNotIn("UseNormal", db[ROOT + "MI_3"].parameters)

    def test_rim_channels(self):
        for kind in ("RimFace", "RimLip"):
            self.rows.append(dict(self.rows[0], type=kind, opacity=1, rimColor=[.21, .13, .82],
                                  clearCoat=.32, clearCoatRoughness=.09))
        self.build()
        ue = self.ue
        for index in (3, 4):
            row = self.rows[index]
            instance = self.assets[ROOT + f"MI_{index}"]
            material = self.assets[ROOT + "M_" + row["type"]]
            self.assertIs(instance.parent, material)
            self.assertTrue(material.two_sided)
            self.assertIs(material.shading_model, ue.MaterialShadingModel.MSM_CLEAR_COAT)
            pearl = material.inputs[ue.MaterialProperty.MP_BASE_COLOR][0]
            self.assertEqual(pearl.description, "Pearl pigment")
            self.assertIs(pearl.inputs["PaintMask"][0].cls, ue.MaterialExpressionConstant)
            self.assertEqual(pearl.inputs["Strength"][0].parameter_name, "PearlStrength")
            rgb = pearl.inputs["BaseRGB"][0]
            self.assertIs(rgb.inputs["A"][0].inputs["A"][0].cls, ue.MaterialExpressionVertexColor)
            self.assertEqual(rgb.inputs["B"][0].parameter_name, "RimColor")
            coat, gloss = next(c.args for c in ue.PosadkaPaint.connect_coat.call_args_list
                               if c.args[0].material is material)
            self.assertEqual(coat.parameter_name, "ClearCoat")
            self.assertEqual(gloss.parameter_name, "ClearCoatRoughness")
            self.assertEqual(instance.parameters["RimColor"], (*row["rimColor"], 1))
            self.assertEqual(instance.parameters["ClearCoat"], row["clearCoat"])
            self.assertEqual(instance.parameters["ClearCoatRoughness"], row["clearCoatRoughness"])
            self.assertNotIn("FlakeStrength", instance.parameters)
            self.assertNotIn("PaintColor", instance.parameters)
        self.rows[3]["rimColor"] = [0, 0, 0]
        self.build()
        self.assertEqual(self.assets[ROOT + "MI_3"].parameters["RimColor"], (0, 0, 0, 1))
        self.assertEqual(self.assets[ROOT + "MI_4"].parameters["RimColor"], (.21, .13, .82, 1))
        self.rows[4]["rimColor"] = [0, 0, -1]
        with self.assertRaisesRegex(ValueError, "rimColor"):
            self.build()

    def test_windscreen_does_not_tint_lamps(self):
        self.write_atlas("t_clear.png", 4, 4)
        self.rows[1].update(opacity=.34)
        self.rows.extend([dict(self.rows[1], opacity=value) for value in (.10, .55, .62, .93)])
        self.write_mesh("saray_base", 0, 1, 3)
        self.build()
        ue = self.ue
        for tag in ("", "Crash"):
            parent = self.assets[ROOT + ("M_CrashGlass" if tag else "M_Glass")]
            self.assertIs(parent.translucency_lighting_mode, ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
            pane, pin = parent.inputs[ue.MaterialProperty.MP_SPECULAR]
            self.assertEqual(pin, "PaneSpecular")
            self.assertIs(pane.inputs["UnitNormal"][0].cls, ue.MaterialExpressionPixelNormalWS)
            self.assertIs(pane.inputs["UnitView"][0].cls, ue.MaterialExpressionCameraVectorWS)
            self.assertEqual(pane.inputs["Windscreen"][0].default_value, 0.)
            self.assertEqual(pane.inputs["UV0"][0].coordinate_index, 0)
            self.assertIs(pane.inputs["LocalCM"][0].included_offsets, ue.PositionIncludedOffsets.EXCLUDE_OFFSETS)
            self.assertIs(pane.inputs["LocalNormal"][0].transform_type, ue.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
            self.assertIn("UV0 - float2(2.,0.)", pane.code)
            self.assertIn("LocalCM.x < -55. && LocalNormal.x < -.35", pane.code)
            self.assertIn("abs(LocalNormal.y)<.3", pane.code)
            self.assertIn("(pane && rear)", pane.code)
            self.assertIn("fwidth(uv)", pane.code)
            for i in ((1, 3) if tag else (1, 3, 4, 5, 6)):
                instance = self.assets[ROOT + ("MI_Crash_" if tag else "MI_") + str(i)]
                self.assertEqual(instance.parameters["Windscreen"], float(i == 1))

    def test_windscreen_native_uvs(self):
        data = SCRIPT.parents[1] / "PosadkaData"
        if not (data / "meshes" / "saray.p35").exists():
            self.skipTest("Для проверки заводских стёкол нужен экспорт P35M")
        for name in ("saray", "klassik", "klin", "torp", "partner", "granit", "dps"):
            if (data / (name + "_source.json")).exists():
                continue  # Чужая развёртка не получает метку при запекании.
            body = (data / "meshes" / (name + ".p35")).read_bytes()
            offset = 12
            front, rear, side = [], [], []
            for _ in range(struct.unpack_from("<I", body, 8)[0]):
                material, verts, indices = struct.unpack_from("<III", body, offset)
                offset += 12
                if material == 2:
                    for vertex in range(verts):
                        x, _, z, nx, ny, _, u, v = struct.unpack_from("<8f", body, offset + 36*vertex)
                        if abs(ny) >= .3:
                            side.append((u, v))
                            continue
                        self.assertGreater(z, 80.)
                        self.assertTrue((x < -55. and nx < -.35) or (x > 8. and nx > .35), name)
                        (rear if x < -55. else front).append((u, v))
                offset += verts*36 + indices*4
            self.assertTrue(side, name)
            for pane in (front, rear):
                self.assertEqual(len(pane), 77, name)
                for axis in zip(*pane):
                    self.assertEqual((min(axis), max(axis)), (0., 1.), name)

    def test_workshop_rejects_bad_maps(self):
        target = self.source / "Workshop"
        target.mkdir()
        load = self.script["import_textures"]
        tools = self.ue.AssetToolsHelpers.get_asset_tools()
        for key, (w, h) in self.script["WORKSHOP_SIZES"].items():
            if key != "g_wall_n":
                self.write_atlas(key + ".png", w, h, "Workshop")
        with self.assertRaisesRegex(FileNotFoundError, "g_wall_n"):
            load(target, tools, workshop=True)
        for size, channels in ((1024, 6), (2048, 2)):
            self.write_atlas("g_wall_n.png", size, size, "Workshop", channels)
            with self.assertRaisesRegex(ValueError, "g_wall_n"):
                load(target, tools, workshop=True)
        tools.import_asset_tasks.assert_not_called()

    def test_workshop_rebuild_and_isolation(self):
        self.rows.extend([dict(self.rows[0], emission=0., metallic=0., roughness=.9),
                          dict(self.rows[0], emission=0., metallic=0., roughness=.88),
                          dict(self.rows[0], emission=0., metallic=1., roughness=1., normal=""),
                          dict(self.rows[0], emission=0., base="", normal=""),
                          dict(self.rows[0], emission=0., metallic=0., roughness=.73, normal=""),
                          dict(self.rows[0], emission=0., metallic=0., roughness=.78, normal="")])
        self.write_mesh("garage", 0, 3, 4, 5, 6, 7, 8)
        self.write_mesh("city_14", 0, 6)
        self.build()
        db, ue = self.assets, self.ue
        ue.log.assert_any_call("POSADKA_GARAGE_OK instances=7")
        for i, key in ((7, "g_poster"), (8, "g_wall")):
            self.assertIs(db[ROOT + f"MI_Garage_{i}"].parameters["BaseMap"], db[TEX + key])
            self.assertTrue(db[TEX + key].srgb)
            self.assertIs(db[ROOT + f"MI_{i}"].parameters["BaseMap"], db[TEX + "wall"])
        wall_n = db[TEX + "g_wall_n"]
        self.assertIs(db[ROOT + "MI_Garage_8"].parameters["NormalMap"], wall_n)
        self.assertTrue(wall_n.flip_green_channel)
        self.assertFalse(wall_n.srgb)
        self.assertIs(wall_n.compression_settings, ue.TextureCompressionSettings.TC_NORMALMAP)
        for role, i in enumerate((0, 3, 4, 5, 6)):
            mi = db[ROOT + f"MI_Garage_{i}"]
            self.assertIs(mi.parent, db[ROOT + "M_Garage"])
            self.assertEqual(mi.parameters["GarageRole"], float(role))
            self.assertIs(db[ROOT + f"MI_{i}"].parent, db[ROOT + "M_Surface"])
            self.assertNotIn("GarageRole", db[ROOT + f"MI_{i}"].parameters)
        prop = ue.MaterialProperty
        node = db[ROOT + "M_Garage"].inputs[prop.MP_BASE_COLOR][0]
        self.assertEqual(node.code, self.script["WORKSHOP"])
        for pin, (key, _, _) in self.script["WORKSHOP_MAPS"].items():
            texture = db[TEX + key]
            self.assertFalse(texture.srgb)
            self.assertIs(texture.compression_settings, ue.TextureCompressionSettings.TC_BC7)
            self.assertIs(node.inputs[pin][0].texture, texture)
        for pin, output in ((prop.MP_ROUGHNESS, "Finish"), (prop.MP_METALLIC, "Finish"),
                            (prop.MP_NORMAL, "NormalTS")):
            value = db[ROOT + "M_Garage"].inputs[pin][0]
            self.assertEqual(value.inputs[""], (node, output))
        ue.MaterialEditingLibrary.recompile_material.reset_mock()
        self.build()
        ue.MaterialEditingLibrary.recompile_material.assert_not_called()

    def test_street_weathering_and_isolation(self):
        plain = dict(self.rows[0], roughness=.55, metallic=0., emission=0., opacity=1., normal="", base="")
        self.rows.extend((plain, dict(plain, metallic=.35, roughness=.85),
                          dict(plain, base="wall", normal="n_wall"), dict(plain, base="wall"),
                          dict(plain, emission=.2), dict(plain, roughness=.13), plain.copy()))
        self.write_mesh("city_42", 0, 3, 5, 6, 7, 8, 9)
        self.rows.append(dict(plain, streetLens=True))
        self.write_mesh("detail_52", 4, 10)
        self.write_mesh("saray", 9)
        self.build()
        db, ue = self.assets, self.ue
        ue.log.assert_any_call("POSADKA_STREET_OK instances=4")
        parent = db[ROOT + "M_Street"]
        for i in (3, 4, 5):
            self.assertIs(db[ROOT + f"MI_{i}"].parent, parent)
        for i in (0, 6, 7, 8, 9):
            self.assertIs(db[ROOT + f"MI_{i}"].parent, db[ROOT + "M_Surface"])
        prop = ue.MaterialProperty
        node = parent.inputs[prop.MP_BASE_COLOR][0]
        self.assertEqual(node.code, self.script["STREET"])
        self.assertEqual(db[ROOT + "MI_10"].parameters["StreetLens"], 1.)
        self.assertEqual(db[ROOT + "MI_4"].parameters["StreetLens"], 0.)
        light = parent.inputs[prop.MP_EMISSIVE_COLOR][0]
        self.assertEqual(light.inputs["A"], node.inputs["Pigment"])
        self.assertEqual(light.inputs["B"][0].parameter_name, "Emission")
        self.assertIs(node.inputs["Mineral"][0].texture, db[TEX + "g_mineral"])
        self.assertIs(node.inputs["Concrete"][0].texture, db[TEX + "g_concrete"])
        self.assertEqual(node.inputs["Wetness"][0].parameter_name, "RoadWetness")
        self.assertEqual(node.inputs["HasNormal"][0].parameter_name, "UseNormal")
        for pin in (prop.MP_ROUGHNESS, prop.MP_METALLIC):
            self.assertEqual(parent.inputs[pin][0].inputs[""], (node, "Finish"))
        normal = parent.inputs[prop.MP_NORMAL][0].inputs[""][0]
        self.assertEqual(normal.inputs["B"][0].inputs[""], (node, "SlopeWS"))
        ue.MaterialEditingLibrary.recompile_material.reset_mock()
        self.build()
        ue.MaterialEditingLibrary.recompile_material.assert_not_called()
        # Если материал стал общим с кузовом, возвращаем родителя без погоды.
        self.write_mesh("saray", 9, 4)
        self.build()
        self.assertIs(db[ROOT + "MI_4"].parent, db[ROOT + "M_Surface"])

    def test_local_export_if_available(self):
        # Экспорт не входит в репозиторий. Когда он есть, проверяем ссылки
        # всех строк и неизменность набора ассетов на втором проходе.
        content = SCRIPT.parents[1]
        data = content / "PosadkaData"
        if not (data / "materials.json").is_file():
            self.skipTest("Сначала экспортируйте P35M для интеграционной проверки")
        self.ue.Paths.project_content_dir.return_value = str(content)
        rows = json.loads((data / "materials.json").read_text(encoding="utf-8"))
        count = len(rows)
        crash = self.script["crash_indices"](data, rows)
        carbon = any(row["type"] == "Carbon" for row in rows)
        kinds = {"Surface", "Paint", "Glass", "Cutout"}
        if carbon:
            kinds.add("Carbon")
        self.assertEqual({rows[i]["type"] for i in crash}, kinds)
        expected = count + 6 + int(carbon) + len(list((data / "textures").glob("*.png")))
        expected += len(self.script["RIM_UI"])
        expected += len(crash) + len(kinds)
        street = set()
        roads, landscape = self.script["outdoor_indices"](data, rows, street)
        self.assertTrue(street)
        self.assertFalse(street.intersection(set(crash) | set(roads) | set(landscape)))
        expected += 1  # M_Street на городских секциях
        self.assertEqual(sorted(roads.values()), ["dirt", "mark", "road"])
        garage = self.script["mesh_indices"](data / "meshes" / "garage.p35", rows)
        expected += len(garage) + 1 + len(self.script["WORKSHOP_SIZES"])
        tyres = self.script["tyre_indices"](data, rows)
        self.assertEqual(sorted(tyres.values()), [False, False, True])
        expected += 6  # M_Tyre, M_TyrePrint и пары M/MI для StockTyre и StockWheel
        for path in (data / "meshes").glob("mod_tyre_*.p35"):
            sections = self.script["mesh_indices"](path, rows)
            self.assertEqual(len(set(sections).intersection(tyres)), 1, path.name)
        expected += 3  # MPC_Weather, M_Road, M_Rain
        expected += len(set(landscape.values()))
        if (data / "hero").is_dir():
            expected += 10  # Пять PNG и пять материалов персонажа.
        self.script["main"]()
        self.script["main"]()
        self.assertEqual(len(self.assets), expected)
        self.assertEqual(self.ue.EditorAssetLibrary.save_loaded_asset.call_count, expected)
        for number in range(count):
            self.assertIn(ROOT + f"MI_{number}", self.assets)
            instance = self.assets[ROOT + f"MI_{number}"]
            self.assertEqual(ROOT + f"MI_Garage_{number}" in self.assets, number in garage)
            if number in garage:
                bay = self.assets[ROOT + f"MI_Garage_{number}"]
                self.assertIs(bay.parent, self.assets[ROOT + "M_Garage"])
                self.assertEqual(bay.parameters["GarageRole"], self.script["workshop_role"](rows[number]))
            self.assertEqual(instance.parent is self.assets[ROOT + "M_Tyre"], number in tyres)
            if number in tyres:
                texture = instance.parameters["TreadHeight"]
                self.assertIs(texture, instance.parameters["BaseMap"])
                self.assertEqual(instance.parameters["SemiSlick"], float(tyres[number]))
                self.assertIs(texture.compression_settings, self.ue.TextureCompressionSettings.TC_BC7)
                self.assertIs(texture.address_x, self.ue.TextureAddress.TA_WRAP)
                self.assertIs(texture.address_y, self.ue.TextureAddress.TA_CLAMP)
            if number in landscape:
                self.assertIs(instance.parent, self.assets[ROOT + "M_" + landscape[number]])
                self.assertNotIn(number, crash)
            self.assertEqual(instance.parent is self.assets[ROOT + "M_Road"], number in roads)
            self.assertEqual(instance.parent is self.assets[ROOT + "M_Street"], number in street)
            if number in roads:
                self.assertNotIn(number, crash)
                self.assertEqual(instance.parameters["DirtRoad"], float(roads[number] == "dirt"))
                self.assertEqual(instance.parameters["PigmentGain"], 4.1 if roads[number] == "mark" else 1.0)
            self.assertEqual(ROOT + f"MI_Crash_{number}" in self.assets, number in crash)
        # Проверяем фактические секции P35M для всего, что BuildTile
        # размещает через UInstancedStaticMeshComponent.
        world = json.loads((data / "runtime/world.json").read_text(encoding="utf-8"))
        bodies = tuple(car["body"] for car in world["vehicles"][1:])
        self.assertEqual(bodies, self.script["STOCK_BODIES"])
        for body in bodies:
            sections = self.script["mesh_indices"](data / "meshes" / f"{body}.p35", rows)
            self.assertTrue({1, 3, 4}.issubset(sections), body)
            for index in sections:
                original = self.assets[ROOT + f"MI_{index}"]
                deformed = self.assets[ROOT + f"MI_Crash_{index}"]
                self.assertIs(deformed.parent, self.assets[ROOT + "M_Crash" + rows[index]["type"]], body)
                # В MI_5 обычное стекло, в MI_Crash_5 — поликарбонат рассеивателя.
                parameters = original.parameters.copy()
                if index == 5:
                    self.assertEqual(parameters["VehicleLens"], 0.)
                    parameters["VehicleLens"] = 1.
                self.assertEqual(parameters, deformed.parameters, body)
                self.assertIn(self.ue.MaterialProperty.MP_WORLD_POSITION_OFFSET, deformed.parent.inputs, body)
                self.assertNotIn(self.ue.MaterialProperty.MP_WORLD_POSITION_OFFSET, original.parent.inputs, body)
        for menu in world["vehicles"][0]["custom"]["menu"]:
            if menu["id"] == "wrap":
                for entry in menu["options"]:
                    atlas = self.assets[TEX + entry["atlas"]]
                    self.assertIs(atlas.compression_settings, self.ue.TextureCompressionSettings.TC_BC7)
                    card = self.assets[TEX + entry["thumb"]]
                    self.assertIs(card.lod_group, self.ue.TextureGroup.TEXTUREGROUP_UI)
        models = {item["mesh"] for tile in world["tiles"] for item in tile["foliage"]}
        models.update(world.get("meadow", ()))
        self.assertTrue(models)
        for model in models:
            body = (data / "meshes" / f"{model}.p35").read_bytes()
            magic, version, sections = struct.unpack_from("<4sII", body)
            self.assertEqual((magic, version), (b"P35M", 1))
            offset = 12
            for _ in range(sections):
                number, vertices, indices = struct.unpack_from("<III", body, offset)
                parent = self.assets[ROOT + f"MI_{number}"].parent
                if rows[number].get("canopy"):
                    self.assertIs(parent, self.assets[ROOT + "M_Canopy"])
                    start = offset + 12
                    uv = list(struct.iter_unpack("<24x2f4x", body[start:start + vertices * 36]))
                    for channel in zip(*uv):
                        self.assertEqual((min(channel), max(channel)), (0., 1.))
                if model.startswith("tuft_"):
                    self.assertEqual(parent.get_name(), "M_Surface" if model == "tuft_5" else "M_Meadow")
                    if model != "tuft_5":
                        # Для ветра в V передаётся высота над землёй в метрах, без обычного 1-V.
                        start = offset + 12
                        heights = []
                        for z_cm, v in struct.iter_unpack("<8xf16xf4x", body[start:start + vertices * 36]):
                            self.assertAlmostEqual(v, max(0., z_cm * .01), delta=2e-6)
                            heights.append(v)
                        self.assertEqual(min(heights), 0)
                        self.assertGreater(max(heights), .1)
                self.assertTrue(getattr(parent, "used_with_instanced_static_meshes", False),
                                f"{model} — для MI_{number} нет шейдера ISM")
                offset += 12 + vertices * 36 + indices * 4
            self.assertEqual(offset, len(body))

    def test_no_partial_import_for_missing_texture(self):
        self.rows[1]["base"] = "missing"
        with self.assertRaisesRegex(ValueError, "MI_1"):
            self.build()
        self.assertFalse(self.assets)
        self.ue.log.assert_not_called()

    def test_foreign_content_and_failed_save(self):
        self.assets[TEX + "wall"] = self.ue.Texture2D()
        with self.assertRaisesRegex(RuntimeError, "сторонний"):
            self.build()
        self.assets.clear()
        self.ue.EditorAssetLibrary.save_loaded_asset.return_value = False
        with self.assertRaisesRegex(RuntimeError, "сохранить"):
            self.build()
        self.ue.log.assert_not_called()


if __name__ == "__main__":
    unittest.main()
