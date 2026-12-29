"""Check the grey jersey on Kasper's fitted body, before the skin atlas."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperGather
import KasperHead
from KasperCloth import _shirt
from KasperStanceTest import crossings


class GatherTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        raw = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.before = KasperBake.fit_clothes(raw, head)
        for value in cls.before.values():
            value.flags.writeable = False
        cls.after = KasperGather.fit(cls.before)
        cls.shirt = _shirt(cls.before)
        cls.p, cls.q = [b['positions'].astype(float)*1000. for b in (cls.before, cls.after)]
        cls.moved = (cls.q != cls.p).any(1)
        cls.tri = cls.before['triangles']

    def test_scope(self):
        # Only the first 85616 shirt triangles are the original panels.
        # The remaining triangles form the neck, cuff and waist bindings.
        fixed = ~self.shirt | (self.p[:, 1] < 1060.) | (self.p[:, 1] > 1435.)
        fixed[self.tri[self.shirt[self.tri[:, 0]]][85616:]] = True
        for name, original in self.before.items():
            fitted = self.after[name]
            if name in ('positions', 'normals'):
                self.assertEqual(fitted.dtype, original.dtype)
                np.testing.assert_array_equal(fitted[fixed], original[fixed])
            else:
                np.testing.assert_array_equal(fitted, original)
        np.testing.assert_array_equal(self.p[:, :2], self.q[:, :2])
        for name, key in [('positions', self.p), ('normals', np.c_[self.p, self.before['normals']])]:
            _, first, weld = np.unique(key, axis=0, return_index=True, return_inverse=True)
            fitted = self.after[name]
            np.testing.assert_array_equal(fitted, fitted[first[weld.ravel()]])

    def test_folds(self):
        x, y, z = self.p.T
        shift = self.q[:, 2]-z
        self.assertLess(abs(shift).max(), 6.)
        for side in (-1., 1.):
            s = x*side
            front = self.shirt & (z > 245.) & (s > 0.) & (s < 140.)
            d = y-1192.5-.00091*x*x-6.*np.sin(.018*x+.7)+.022*x
            crest = np.median(shift[front & (d > -19.) & (d < -10.)])
            trough = np.median(shift[front & (d > 3.) & (d < 9.)])
            self.assertGreater(crest, 3.)
            self.assertLess(trough, -1.8)
            high = self.shirt & (z > 60.) & (y > 1250.) & (y < 1380.)
            chest = shift[high & (s > 130.) & (s < 245.)]
            sleeve = shift[high & (s > 270.) & (s < 360.)]
            self.assertGreater(np.sum(chest > 1.), 120)
            self.assertGreater(np.sum(chest < -1.), 55)
            self.assertGreater(np.sum(sleeve > 3.), 90)
            self.assertGreaterEqual(sleeve.min(), 0.)
            print(f'Side {side:+.0f}, under-chest roll {crest:.3f}/{trough:.3f} mm, '
                  f'sleeve lift {sleeve.max():.3f} mm')

    def test_winding(self):
        f = self.tri[self.moved[self.tri].any(1)]

        def surface(points):
            a, b, c = points[f].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            area = np.linalg.norm(n, axis=1)
            return n/area[:, None], area

        n, a = surface(self.p)
        m, b = surface(self.q)
        normal = self.after['normals']
        np.testing.assert_allclose(np.linalg.norm(normal[self.moved], axis=1), 1., atol=2.e-7)
        self.assertGreater((n*m).sum(1).min(), .92)
        self.assertGreater((b/a).min(), .80)
        self.assertLess((b/a).max(), 1.25)
        cosine = (m[:, None]*normal[f]).sum(2)
        self.assertGreater(cosine.min(), .55)
        self.assertGreater(cosine.mean(1).min(), .75)
        print(f'{len(f)} triangles, area ratio {(b/a).min():.3f} to {(b/a).max():.3f}, '
              f'minimum corner cosine {cosine.min():.3f}')

    def test_contacts(self):
        # Include all neighbouring skin, binding and panel triangles that
        # could intersect the changed surface. Keep the original metre scale.
        xyz = self.q[self.tri]
        affected = xyz[self.moved[self.tri].any(1)]
        lo, hi = affected.min((0, 1)), affected.max((0, 1))
        near = ((xyz.max(1) >= lo) & (xyz.min(1) <= hi)).all(1)
        self.assertTrue((~self.shirt[self.tri[near, 0]]).any())
        self.assertEqual(len(crossings(dict(self.after, triangles=self.tri[near]))), 0)


if __name__ == '__main__':
    unittest.main()
