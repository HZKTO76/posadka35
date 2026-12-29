"""Cage, bind and beard attachment invariants for both Kasper portraits."""
from pathlib import Path
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperJaw
import KasperMidface
import KasperNeckline
import KasperProfile


class ProfileTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = KasperBake.expressions(Path('../ppl/kasper_cine.json'))

    def test_bind(self):
        for grey in (False, True):
            pair = KasperAperture.fit(*(KasperJaw.fit(head, grey) for head in self.source))
            for pose in pair:
                with self.subTest(grey=grey):
                    head = pose if grey else KasperNeckline.throat(KasperMidface.fit(pose))
                    p = head['positions'].copy()
                    out = KasperProfile.fit(head, grey)
                    np.testing.assert_array_equal(head['positions'], p)
                    ids = out['source_vertex']
                    first = np.unique(ids, return_index=True)[1]
                    np.testing.assert_array_equal(out['positions'], out['positions'][first][ids])
                    mouth = out['source_uv'][:, 1] > .86
                    fixed = mouth | (p[:, 1] > 1.655) | (p[:, 1] < 1.475) | (p[:, 2] < .024)
                    np.testing.assert_array_equal(p[fixed], out['positions'][fixed])
                    delta = np.linalg.norm(out['positions']-p, axis=1)*1000.
                    self.assertLess(delta.max(), 17.)
                    self.assertGreater(delta.max(), 11.)
                    self.assertGreater(np.count_nonzero(delta > .001), 700)
                    norms = np.linalg.norm(out['normals'], axis=1)
                    np.testing.assert_allclose(norms, 1., atol=2.e-6)

    def test_independent_shapes(self):
        p = np.array([[-99., 1613., 90.], [99., 1613., 90.], [0., 1498., 138.]])
        red = KasperProfile._shape(p, False)-p
        grey = KasperProfile._shape(p, True)-p
        self.assertLess(red[0, 0], -11.)
        self.assertTrue(1. < red[1, 0] < 5.)
        self.assertLess(red[2, 1], -5.)
        self.assertGreater(red[2, 2], 3.)
        self.assertGreater(grey[0, 0], 1.)
        self.assertLess(grey[1, 0], -1.)
        np.testing.assert_array_equal(grey[2], 0.)

    def test_root_translation(self):
        # Use a non-uniform displacement on all three axes so a Y-only
        # transfer or a nearest-vertex transfer fails this test.
        bind = dict(positions=np.zeros((3, 3)), triangles=np.array([[2, 0, 1]]),
                    hair={'beard': dict(triangle=np.array([0]), barycentric=np.array([[1., 2., 4.]]))})
        p = np.arange(18.).reshape(6, 3)
        layer = dict(strand_ids=np.array([0]), positions=p.copy())
        result = KasperMidface.carry(bind, dict(positions=np.eye(3)*7.), layer)
        np.testing.assert_array_equal(result['positions'], p+[2., 4., 1.])
        np.testing.assert_array_equal(layer['positions'], p)


if __name__ == '__main__':
    unittest.main()
