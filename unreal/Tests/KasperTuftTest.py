"""Red portrait chin tuft. Run from unreal/ with the fitted jaw, units mm."""
import unittest

import numpy as np

import KasperBake
import KasperJaw
import KasperTuft
from KasperBeardTest import _strips
from KasperGroomTest import hits


class TuftTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.lid = [KasperJaw.fit(h) for h in KasperBake.expressions('../ppl/kasper_cine.json')]
        cls.original = KasperBake.groom(cls.head, 'beard')
        for item in cls.original.values():
            item.flags.writeable = False
        cls.tuft = KasperTuft.fit(cls.head, cls.original)
        cls.a, cls.b = [_strips(g).mean(2) for g in (cls.original, cls.tuft)]

    def test_anchors_and_moustache(self):
        repeat = KasperTuft.fit(self.head, self.original)
        x, y, z = self.a[:, 0].T
        fixed = (y >= 1575.) | (abs(x) >= 37.)
        for key, before in self.original.items():
            after = self.tuft[key]
            self.assertEqual(before.dtype, after.dtype)
            self.assertEqual(before.shape, after.shape)
            np.testing.assert_array_equal(after, repeat[key])
            if key in ('positions', 'normals', 'colors'):
                old, new = [v.reshape(len(x), 3, 2, -1) for v in (before, after)]
                np.testing.assert_array_equal(old[:, 0], new[:, 0])
                np.testing.assert_array_equal(old[fixed], new[fixed])
            else:
                np.testing.assert_array_equal(before, after)

    def test_outline(self):
        x, y, z = self.a[:, 0].T
        low = (y < 1555.) & (abs(x) < 36.)
        pad = (y >= 1555.) & (y < 1561.) & (abs(x) < 36.)
        high = []
        span = []
        for p in (self.a, self.b):
            high.append(np.percentile(p[low, -1, 1], 5))
            span.append(np.ptp(np.percentile(p[pad, -1, 0], [5, 95])))
        print(f'Tuft lower edge p05 Y {high[0]:.2f} -> {high[1]:.2f} mm, '
              f'p05–p95 span {span[0]:.2f} -> {span[1]:.2f} mm')
        self.assertTrue(6. < high[1]-high[0] < 12.)
        self.assertTrue(.7 < span[1]/span[0] < .9)
        # Preserve irregular growth at the lower edge and a longer centre.
        tips = self.b[low, -1]
        centre = tips[abs(tips[:, 0]) < 7., 1]
        sides = tips[abs(tips[:, 0]) > 19., 1]
        self.assertGreater(np.ptp(np.percentile(centre, [10, 90])), 4.)
        self.assertGreater(np.percentile(sides, 10)-np.percentile(centre, 10), 2.)

    def test_surface(self):
        mesh = self.tuft
        f = mesh['triangles']
        a, b, c = mesh['positions'][f].astype(float).transpose(1, 0, 2)*1000.
        n = np.cross(b-a, c-a)
        size = np.linalg.norm(n, axis=1)
        self.assertGreater(size.min()*.5, .00008)
        np.testing.assert_allclose(np.linalg.norm(mesh['normals'], axis=1), 1., atol=2.e-7)
        facing = np.einsum('ik,ijk->ij', n/size[:, None], mesh['normals'][f])
        self.assertGreater(facing.min(), .65)
        width = np.linalg.norm(np.diff(_strips(mesh), axis=2), axis=3)
        self.assertTrue((np.diff(width, axis=1) < 0.).all())
        changed = (self.a[:, -1, 1] != self.b[:, -1, 1])
        self.assertGreater(changed.sum(), 2000)
        tint = mesh['colors'].reshape(len(changed), 3, 2, 4)
        self.assertGreater(np.std(tint[changed, -1, 0, 0]), 1.)
        self.assertTrue((np.diff(tint[changed, :, 0, 3].astype(float), axis=1)[:, 1] > 0.).all())

    def test_free_segments(self):
        for skin in self.head, self.lid:
            self.assertEqual(hits(skin, self.tuft).sum(), 0)


if __name__ == '__main__':
    unittest.main()
