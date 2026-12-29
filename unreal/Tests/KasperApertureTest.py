"""Exercise the final Kasper eyelids including the inherited seal, lash and winding tests."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperContactTest
import KasperEyes
import KasperJaw
from KasperEyesTest import front


class ApertureTest(KasperContactTest.ContactTest):
    @classmethod
    def setUpClass(cls):
        original = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.before = tuple(map(KasperJaw.fit, original))
        cls.open, cls.closed = KasperAperture.fit(*cls.before)

    def test_only_upper_lids(self):
        src, shut = self.before
        for key in ('uv', 'triangles', 'joints', 'weights', 'ao', 'source_vertex'):
            np.testing.assert_array_equal(src[key], self.open[key])
        for key in ('positions', 'normals'):
            np.testing.assert_array_equal(shut[key], self.closed[key])
        _, first, inverse = np.unique(src['source_vertex'], return_index=True, return_inverse=True)
        xyz = self.open['positions']
        np.testing.assert_array_equal(xyz, xyz[first[inverse.ravel()]])
        moved = (src['positions'] != xyz).any(1)
        count = 0
        for centre in src['eyes']['centers']:
            a, b = [(x[moved].astype(float)-centre)*1000. for x in (src['positions'], xyz)]
            near = (abs(a[:, 0]) < 12.) & (a[:, 1] > -2.) & (a[:, 1] < 8.4) & (a[:, 2] > 4.)
            count += near.sum()
            self.assertGreater(near.sum(), 200)
            np.testing.assert_allclose(np.linalg.norm(a[near], axis=1), np.linalg.norm(b[near], axis=1),
                                       atol=.0001, rtol=0.)
            self.assertGreaterEqual((b-a)[near, 1].min(), 0.)
        self.assertEqual(count, moved.sum())

    def test_apex_and_lower_margin(self):
        eyes = KasperEyes.build(self.open['eyes'])
        for centre in self.open['eyes']['centers']:
            x, y, globe = front(eyes, centre, .0625)

            def limits(head):
                visible = globe > front(head, centre, .0625)[2]
                return np.array([(yy.max(), yy.min()) for i in (-9, -6, 0, 6, 9)
                                 for yy in (y[(x == i) & visible],)])

            old, new = map(limits, (self.before[0], self.open))
            lift = (new-old)[:, 0]
            np.testing.assert_array_equal(old[:, 1], new[:, 1])
            self.assertTrue(1. <= lift[2] <= 1.25)
            self.assertTrue(6.5 <= np.ptp(new[2]) <= 7.)
            for end, middle in ((0, 1), (4, 3)):
                self.assertTrue(0. <= lift[end] < .3 < lift[middle] < lift[2])


if __name__ == '__main__':
    unittest.main()
