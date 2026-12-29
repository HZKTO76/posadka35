"""Red portrait. Check the combed beard on the fitted jaw, before lip placement."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperGoatee
import KasperJaw
import KasperTuft
from KasperBeardTest import _section, _strips
from KasperGroomTest import hits


class GoateeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.head, cls.lid = KasperAperture.fit(*map(KasperJaw.fit, source))
        cls.before = KasperTuft.fit(cls.head, KasperBake.groom(cls.head, 'beard'))
        for item in cls.before.values():
            item.flags.writeable = False
        cls.after = KasperGoatee.fit(cls.head, cls.before)
        cls.paths = tuple(_strips(g).mean(2) for g in (cls.before, cls.after))

    def test_roots_and_attributes(self):
        repeat = KasperGoatee.fit(self.head, self.before)
        for key, old in self.before.items():
            new = self.after[key]
            self.assertEqual(old.shape, new.shape)
            self.assertEqual(old.dtype, new.dtype)
            self.assertTrue(np.isfinite(new).all())
            np.testing.assert_array_equal(repeat[key], new)
            if key in ('positions', 'normals', 'colors'):
                np.testing.assert_array_equal(old.reshape(-1, 6, old.shape[1])[:, :2],
                                              new.reshape(-1, 6, new.shape[1])[:, :2])
            else:
                np.testing.assert_array_equal(new, old)
        np.testing.assert_array_equal(self.before['colors'][:, 3], self.after['colors'][:, 3])

    def test_curl_and_outline(self):
        x, y, _ = self.paths[0][:, 0].T
        low = (y < 1560.) & (abs(x) < 19.)
        bends = [np.median(abs(q[low, 1, 0]-.5*(q[low, 0, 0]+q[low, 2, 0]))) for q in self.paths]
        self.assertGreater(bends[1], 1.15*bends[0])
        spans = np.array([[np.ptp(np.percentile(_section(q, h), [1, 99]))
                           for h in (1530., 1540., 1550.)] for q in self.paths])
        print('Median lateral bend mm', *bends, '98% spans mm', spans)
        self.assertTrue(np.all(spans[1] < spans[0]))
        self.assertGreater(spans[1, 0], 29.)
        self.assertTrue(np.all(np.diff(spans[1]) > 2.))
        bridge = [np.count_nonzero(abs(_section(q, 1570.)) < 4.) for q in self.paths]
        self.assertGreater(bridge[1], 1.2*bridge[0])

    def test_part_and_corners(self):
        centre = [np.count_nonzero(abs(_section(q, 1605.)) < 4.) for q in self.paths]
        self.assertTrue(25 < centre[1] < .85*centre[0])
        q = self.paths[1]
        x, y, _ = q[:, 0].T
        dx, dy, _ = (q[:, 2]-q[:, 0]).T
        angle = np.degrees(np.arctan2(dx*np.sign(x), -dy))
        for r in x, -x:
            wing = np.median(angle[(r > 5.) & (r < 21.) & (y > 1605.)])
            corner = np.median(angle[(r > 28.) & (r < 36.) & (y > 1595.)])
            self.assertTrue(10. < corner < wing-8. < 45.)

    def test_surface(self):
        g = self.after
        width = np.linalg.norm(np.diff(_strips(g), axis=2), axis=3)
        self.assertTrue((np.diff(width, axis=1) < 0.).all())
        f = g['triangles']
        a, b, c = g['positions'][f].astype(float).transpose(1, 0, 2)*1000.
        n = np.cross(b-a, c-a)
        size = np.linalg.norm(n, axis=1)
        self.assertGreater(.5*size.min(), .00008)
        np.testing.assert_allclose(np.linalg.norm(g['normals'], axis=1), 1., atol=2.e-7)
        facing = np.einsum('ik,ijk->ij', n/size[:, None], g['normals'][f])
        self.assertGreater(facing.min(), .65)

    def test_both_segments(self):
        # Duplicate the pair skipped by hits() so only 0.2 mm at each root is exempt.
        g = self.after
        p = _strips(g)
        start = p[:, 1]-p[:, 0]
        p[:, 0] += start*np.minimum(.95, .20/np.linalg.norm(start, axis=2))[:, :, None]
        f = g['triangles'].reshape(-1, 4, 3)
        test = dict(g, positions=p.reshape(-1, 3)*.001,
                    triangles=np.concatenate((f[:, :2], f), axis=1).reshape(-1, 3))
        for pose in self.head, self.lid:
            self.assertFalse(hits(pose, test).any())


if __name__ == '__main__':
    unittest.main()
