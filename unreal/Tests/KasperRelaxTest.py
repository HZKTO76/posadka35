"""Run from unreal/ with Content/Python/Kasper and Tests on PYTHONPATH."""
import unittest
from pathlib import Path
import numpy as np
from KasperBody import decode
from KasperCloth import refine
from KasperStance import fit as stance
from KasperStanceTest import crossings
from KasperRelax import fit


class RelaxTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.first = refine(stance(decode(Path('../ppl/kasper.json'))))
        for channel in cls.first.values():
            channel.flags.writeable = False
        cls.last = fit(cls.first)

    def test_welds(self):
        p = self.first['positions']
        k = self.first['kind']
        fixed = ((k == 2) | ((k == 0) & (p[:, 1] > 1.39)) |
                 ((k == 1) & ((np.abs(p[:, 0]) < .15) | (p[:, 2] > .24) |
                              (p[:, 1] < .942) | (self.first['uv'][:, 1] >= .515))))
        for name, src in self.first.items():
            dst = self.last[name]
            self.assertEqual(src.shape, dst.shape)
            self.assertEqual(src.dtype, dst.dtype)
            self.assertTrue(np.isfinite(dst).all())
            if name not in ('positions', 'normals'):
                np.testing.assert_array_equal(src, dst)
                continue
            np.testing.assert_array_equal(src[fixed], dst[fixed])
            _, i, r = np.unique(np.column_stack((p, src, k)), axis=0,
                                return_index=True, return_inverse=True)
            np.testing.assert_array_equal(dst, dst[i[r.ravel()]])

    def test_face_basis(self):
        f = self.first['triangles']
        def area(body):
            a, b, c = body['positions'][f].transpose(1, 0, 2)
            return np.cross(b-a, c-a)
        old = area(self.first)
        new = area(self.last)
        normals = self.last['normals']
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=2.e-7)
        size = np.linalg.norm(new, axis=1)
        initial = np.linalg.norm(old, axis=1)
        self.assertGreater(((old*new).sum(1)/(size*initial)).min(), .9)
        self.assertGreater((size/initial).min(), .55)
        self.assertLess((size/initial).max(), 1.25)
        moved = np.any(self.first['positions'] != self.last['positions'], axis=1)
        changed = moved[f].any(1)
        facing = (new*normals[f].mean(1)).sum(1)
        self.assertGreater(facing[changed].min(), 0.)

    def test_width_and_wrist(self):
        old, new = [a['positions'] for a in (self.first, self.last)]
        for y, lo, hi in ((1.4, .640, .70), (1.1, .84, .89)):
            def width(p):
                return np.ptp(p[abs(p[:, 1]-y) < .02, 0])
            after, before = width(new), width(old)
            self.assertLess(lo, after)
            self.assertLess(after, hi)
            self.assertLess(after, before-.090)
            print(f'Span at {y:.2f}±.02 m: {before*1000:.1f} -> {after*1000:.1f} mm')
        for side in (-1., 1.):
            hand = (self.first['kind'] == 0) & (old[:, 1] < .83) & (old[:, 0]*side > 0.)
            self.assertGreater(int(hand.sum()), 1000)
            # Each palm and all its fingers rotate together about the wrist.
            before, after = old[hand], new[hand]
            before = np.linalg.norm(before-before.mean(0, dtype='f8'), axis=1)
            after = np.linalg.norm(after-after.mean(0, dtype='f8'), axis=1)
            np.testing.assert_allclose(before, after, atol=2.e-7)
            tips = hand & (old[:, 1] < .751)
            self.assertGreater(side*(new[tips, 0]-old[tips, 0]).mean(), .020)

    def test_arm_clearance(self):
        p, f = self.last['positions'], self.last['triangles']
        changed = (self.first['positions'] != p).any(axis=1)[f].any(1)
        # Cull only boxes that cannot contain a triangle affected by the fit.
        lo = p[f[changed]].min((0, 1))
        hi = p[f[changed]].max((0, 1))
        points = p[f]
        possible = ((points.min(1) <= hi) & (points.max(1) >= lo)).all(1)
        cuts = crossings(dict(positions=p, triangles=f[possible]))
        self.assertFalse(changed[possible][cuts].any())


if __name__ == '__main__':
    unittest.main()
