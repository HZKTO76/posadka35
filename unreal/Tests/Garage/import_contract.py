"""Garage-only assertions over the shared editor mock. Does not launch Unreal."""
from pathlib import Path
import runpy
import unittest

MOCK = Path(__file__).resolve().parents[3] / "tools" / "test" / "test_make_materials.py"


def workshop():
    harness = runpy.run_path(str(MOCK))
    case = harness["MaterialImportTest"]("test_workshop_rebuild_and_isolation")
    result = unittest.TestResult()
    case.run(result)
    if not result.wasSuccessful() or result.skipped:
        raise RuntimeError(result.errors, result.failures, result.skipped)
    ue, db, prop = case.ue, case.assets, case.ue.MaterialProperty
    material = db[harness["ROOT"] + "M_Garage"]
    node = material.inputs[prop.MP_BASE_COLOR][0]
    pins = case.script["WORKSHOP_INPUTS"]
    assert len(pins) == 12
    colors = {"Slab", "Brick", "Enamel", "Plaster", "Labels"}
    for pin, (key, _, _) in pins.items():
        image = db[harness["TEX"] + key]
        param = node.inputs[pin][0]
        assert image is param.texture and image.srgb == (pin in colors)
        sampler = ue.MaterialSamplerType
        assert param.sampler_type is (sampler.SAMPLERTYPE_COLOR if pin in colors else sampler.SAMPLERTYPE_LINEAR_COLOR)
        assert image.compression_settings is ue.TextureCompressionSettings.TC_BC7
    labels = db[harness["TEX"] + "g_labels"]
    assert labels.address_x is labels.address_y is ue.TextureAddress.TA_CLAMP
    # The new gain belongs to the garage master only. The original MI_29
    # and the other surfaces of the scene retain the scalar input.
    glow = material.inputs[prop.MP_EMISSIVE_COLOR][0].inputs["B"][0]
    assert glow.inputs["A"][0].parameter_name == "Emission"
    gain = glow.inputs["B"][0]
    assert gain.cls is ue.MaterialExpressionMax and gain.const_b == 1.
    mask = gain.inputs["A"][0]
    assert mask.g and not (mask.r or mask.b or mask.a)
    assert mask.inputs[""][0] is node.inputs["Texcoord"][0]
    common = db[harness["ROOT"] + "M_Surface"]
    assert common.inputs[prop.MP_EMISSIVE_COLOR][0].inputs["B"][0].parameter_name == "Emission"
    print("Workshop import OK, 12 texture parameters, 5 sRGB, lamp gain from UV0.y")


if __name__ == "__main__":
    workshop()
