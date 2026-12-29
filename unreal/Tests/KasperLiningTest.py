"""Check the complete oral cavity in the final neutral and closed poses."""
import unittest

import numpy as np

import KasperBake
import KasperCorner
import KasperEar
import KasperHead
import KasperLip
import KasperSeal
import KasperStubble
from KasperLipTest import _mouth_pairs
from KasperSpecsTest import _clearance


class LiningTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = '../ppl/kasper_cine.json'
        smile = dict(smileL=.16, smileR=.13)
        opened, shut = KasperBake._margins(KasperHead.decode(path, smile), KasperHead.decode(
            path, dict(smile, blinkL=1., blinkR=1.)))
        cls.before = [KasperLip.fit(KasperEar.fit(m)) for m in
                      (KasperCorner.fit(opened), KasperSeal.fit(shut))]
        cls.after = KasperBake.expressions(path)

    def test_unchanged_exterior_and_dentition(self):
        for old, new in zip(self.before, self.after):
            for key in ('triangles', 'source_vertex', 'source_uv', 'uv', 'ao', 'joints', 'weights'):
                np.testing.assert_array_equal(old[key], new[key])
            for solid in old['solids']:
                for key, values in old['solids'][solid].items():
                    np.testing.assert_array_equal(values, new['solids'][solid][key])
            exterior = old['source_uv'][:, 1] <= .86
            for key in ('positions', 'normals'):
                np.testing.assert_array_equal(old[key][exterior], new[key][exterior])
            src = old['source_vertex']
            first = np.unique(src, return_index=True)[1]
            p = new['positions']
            np.testing.assert_array_equal(p, p[first[src]])
            mm = np.linalg.norm(old['positions']-p, axis=1)*1000.
            self.assertLess(mm.max(), 17.)
        for key in ('positions', 'normals'):
            np.testing.assert_array_equal(self.before[0][key]-self.before[1][key],
                                          self.after[0][key]-self.after[1][key])

    def test_exterior_growth_only(self):
        before = KasperStubble.build(self.before[0])
        after = KasperStubble.build(self.after[0])
        for key in before:
            np.testing.assert_array_equal(before[key], after[key])
        face = self.after[0]
        hair = face['triangles'][after['surface']]
        self.assertTrue((face['source_uv'][hair, 1] <= .86).all())

    def test_lining(self):
        for old, new in zip(self.before, self.after):
            f = new['triangles']
            p = new['positions']
            active = f[(p != old['positions']).any(1)[f].any(1)]
            area = []
            for face in (old, new):
                x, y, z = face['positions'][active].astype(float).transpose(1, 0, 2)
                area.append(np.cross(y-x, z-x))
            a, b = area
            dot = (a*b).sum(1)/(np.linalg.norm(a, axis=1)*np.linalg.norm(b, axis=1))
            self.assertGreater(dot.min(), .88)
            self.assertGreater((b*new['normals'][active].mean(1)).sum(1).min(), 0.)

    def test_separation(self):
        for old, new in zip(self.before, self.after):
            skin = new['positions'][new['triangles']].astype(float)*1000.
            for name, original, limit in (('teeth', 121, .15), ('tongue', 108, .5)):
                self.assertEqual(len(_mouth_pairs(old, name)), original)
                self.assertFalse(_mouth_pairs(new, name))
                part = new['solids'][name]
                xyz = part['positions'][part['triangles']].astype(float)*1000.
                bound = _clearance(xyz, skin, 1.)
                print(name, 'pairs', original, '-> 0, separation >=', round(bound, 5), 'mm')
                self.assertGreater(bound, limit)
