"""Final Kasper forearm geometry, welds and projection. Run from unreal/."""
import unittest
import numpy as np
import KasperHemTest
from KasperStanceTest import crossings
from KasperWrist import fit


def _corner(p, triangles, side):
    """Largest outer contour turn above the wrist in the figure camera."""
    eye = np.array([2.09, .266, 1.452])
    forward = np.array([.095, 0., 1.237])-eye
    forward /= np.linalg.norm(forward)
    right = np.cross(forward, [0., 0., 1.])
    right /= np.linalg.norm(right)
    down = np.cross(forward, right)
    v = p[:, [2, 0, 1]]-eye
    xy = (v@np.array([right, down]).T)/(v@forward)[:, None]
    tri = triangles[(p[triangles, 0]*side > .20).all(1)]
    i, j = tri.ravel(), np.roll(tri, 1, axis=1).ravel()
    y0, y1 = xy[i, 1], xy[j, 1]
    # Intersect edges at projected vertex heights. Include the surrounding
    # contours so that a turn at the edge of the measurement band is valid.
    samples = []
    for row in np.unique(y0):
        candidates = np.flatnonzero((y0 <= row) & (y1 >= row) & (y1 > y0))
        if not len(candidates):
            continue
        t = (row-y0[candidates])/(y1[candidates]-y0[candidates])
        a, b = i[candidates], j[candidates]
        xs = xy[a, 0]*(1.-t)+xy[b, 0]*t
        k = np.argmax(side*xs)
        samples.append((xs[k], row, p[a[k], 1]*(1.-t[k])+p[b[k], 1]*t[k]))
    samples = np.array(samples)
    dx, dy = np.diff(samples[:, :2], axis=0).T
    turns = abs(np.diff(np.degrees(np.arctan2(dx, dy))))
    height = samples[1:-1, 2]
    return turns[(height > .89) & (height < 1.11)].max()


class WristTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        KasperHemTest.HemTest.setUpClass()
        cls.before = KasperHemTest.HemTest.fitted
        for values in cls.before.values():
            values.flags.writeable = False
        cls.after = fit(cls.before)

    def test_scope_and_welds(self):
        p = self.before['positions']
        arm = (self.before['kind'] == 0) & (p[:, 1] < 1.39)
        for key, src in self.before.items():
            dst = self.after[key]
            self.assertEqual(dst.shape, src.shape)
            self.assertEqual(dst.dtype, src.dtype)
            self.assertTrue(np.isfinite(dst).all())
            if key not in ('positions', 'normals'):
                np.testing.assert_array_equal(dst, src)
                continue
            lo, hi = (.89, 1.116) if key == 'positions' else (.83, 1.15)
            fixed = ~arm | (p[:, 1] <= lo) | (p[:, 1] >= hi)
            np.testing.assert_array_equal(dst[fixed], src[fixed])
        _, first, weld = np.unique(p[arm], axis=0, return_index=True, return_inverse=True)
        for key in ('positions', 'normals', 'weights', 'joints'):
            v = self.after[key][arm]
            np.testing.assert_array_equal(v, v[first[weld.ravel()]])
        n = self.before['normals'][arm].astype(float)
        n /= np.linalg.norm(n, axis=1)[:, None]
        chord = np.linalg.norm(n-n[first[weld.ravel()]], axis=1)
        worst = np.degrees(2.*np.arcsin(.5*chord.max()))
        print(f'Wrist normal discontinuity {worst:.2f} -> 0 deg')
        self.assertGreater(worst, 10.)
        np.testing.assert_allclose(np.linalg.norm(self.after['normals'], axis=1), 1., atol=2.e-7)

    def test_contour(self):
        p, q = self.before['positions'], self.after['positions']
        f = self.before['triangles']
        region = (self.before['kind'] == 0) & (p[:, 1] > .79) & (p[:, 1] < 1.21)
        for side in (-1, 1):
            a, b = [_corner(x, f[region[f].all(1)], side) for x in (p, q)]
            print(f'Forearm {side:+} maximum turn {a:.1f} -> {b:.1f} deg')
            self.assertLess(b, .75*a)
        self.assertLess(np.linalg.norm(p-q, axis=1).max(), .007)

    def test_integrity(self):
        p, q = self.before['positions'], self.after['positions']
        f = self.before['triangles']
        moved = (p != q).any(1)[f].any(1)
        tri = f[moved]
        def area(points):
            a, b, c = points[tri].transpose(1, 0, 2)
            return np.cross(b-a, c-a)
        old, new = area(p), area(q)
        ratio = np.linalg.norm(new, axis=1)/np.linalg.norm(old, axis=1)
        self.assertGreater(ratio.min(), .85)
        self.assertLess(ratio.max(), 1.16)
        self.assertGreater((new*self.after['normals'][tri].mean(1)).sum(1).min(), 0.)
        for side in (-1, 1):
            section = q[tri[(p[tri[:, 0], 0]*side > 0)]]
            lo, hi = section.min((0, 1)), section.max((0, 1))
            nearby = ((q[f].min(1) <= hi) & (q[f].max(1) >= lo)).all(1)
            pairs = crossings(dict(positions=q, triangles=f[nearby]))
            self.assertFalse(moved[nearby][pairs].any())


if __name__ == '__main__':
    unittest.main()
