"""Production red portrait. Check both poses after moving the mouth."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperGoatee
import KasperJaw
import KasperMidface
import KasperSpecs
import KasperTuft
from KasperContactTest import winding
from KasperGroomTest import hits
from KasperLipTest import _mouth_pairs, _samples
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class MidfaceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pair = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.bind = KasperAperture.fit(*map(KasperJaw.fit, pair))
        cls.poses = tuple(map(KasperMidface.fit, cls.bind))

    def test_skin(self):
        for src, pose in zip(self.bind, self.poses):
            p = pose['positions']
            self.assertIs(pose['complexion_positions'], src['positions'])
            np.testing.assert_array_equal(p[:, ::2], src['positions'][:, ::2])
            oral = src['source_vertex'][src['source_uv'][:, 1] > .86]
            bridge = (src['positions'][:, 1] >= 1.646) & ~np.isin(src['source_vertex'], oral)
            np.testing.assert_array_equal(p[bridge], src['positions'][bridge])
            area, dot, flips = winding(pose['triangles'], p, pose['normals'])
            print('Skin min area mm² / facing', area, dot)
            self.assertGreater(area, .004)
            self.assertGreater(dot, .045)
            self.assertEqual(flips, 0)
            self.assertEqual(len(crossings(pose)), 0)

    def test_mouth(self):
        for src, pose in zip(self.bind, self.poses):
            p = pose['positions'].astype(float)*1000.
            skin = p[pose['triangles']]
            for name, threshold in [('teeth', .15), ('tongue', .5)]:
                self.assertFalse(_mouth_pairs(pose, name))
                part = pose['solids'][name]
                points = part['positions'].astype(float)*1000.
                shift = points-src['solids'][name]['positions'].astype(float)*1000.
                np.testing.assert_allclose(shift[:, 1], 4.45, atol=.0002)
                np.testing.assert_array_equal(shift[:, ::2], 0.)
                bound = _clearance(points[part['triangles']], skin, 1.)
                print(name, 'lower bound mm', bound)
                self.assertGreater(bound, threshold)
            p[:, 1] -= 4.45
            gap = _samples(dict(pose, positions=p*.001))
            print('328 lip cuts min / median / max mm', gap.min(), np.median(gap), gap.max())
            self.assertGreater(gap.min(), .01)
            self.assertLess(np.median(gap), .05)
            self.assertLess(gap.max(), .13)

    def test_pads(self):
        for pose in self.poses:
            skin = pose['positions'][pose['triangles']].astype(float)*1000.
            pads = np.concatenate([p[f] for key, p, f, _ in KasperSpecs._parts(pose) if key == 'pad'])
            self.assertGreater(_clearance(pads, skin, 1.), .05)

    def test_beard(self):
        bind = self.bind[0]
        tuft = KasperTuft.fit(bind, KasperBake.groom(bind, 'beard'))
        groom = KasperGoatee.fit(bind, tuft)
        layer = KasperMidface.carry(bind, self.poses[0], groom)
        strips = layer['positions'].astype(float).reshape(-1, 3, 2, 3)*1000.
        guide = bind['hair']['beard']
        ids = layer['strand_ids']
        tri = bind['triangles'][guide['triangle'][ids]]
        w = guide['barycentric'][ids].astype(float)
        w /= w.sum(1, keepdims=True)
        start = strips[:, 1]-strips[:, 0]
        roots = strips[:, 0].mean(1)
        strips[:, 0] += start*np.minimum(.95, .20/np.linalg.norm(start, axis=2))[:, :, None]
        f = layer['triangles'].reshape(-1, 4, 3)
        test = dict(layer, positions=strips.reshape(-1, 3)*.001,
                    triangles=np.concatenate((f[:, :2], f), axis=1).reshape(-1, 3))
        for pose in self.poses:
            expected = np.einsum('ij,ijk->ik', w, pose['positions'][tri])*1000.
            self.assertLess(np.linalg.norm(expected-roots, axis=1).max(), .001)
            count = hits(pose, test).sum()
            self.assertEqual(count, 0)


if __name__ == '__main__':
    unittest.main()
