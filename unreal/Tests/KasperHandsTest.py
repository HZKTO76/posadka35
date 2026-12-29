"""Checks for Kasper's neutral hands after the cuff and shoulder fit."""
from pathlib import Path
import unittest
import numpy as np
import KasperBody
import KasperCloth
import KasperHands
import KasperRelax
import KasperStance
from KasperStanceTest import crossings


class HandsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = KasperBody.decode(Path('../ppl/kasper.json'))
        clothed = KasperCloth.refine(KasperStance.fit(source))
        cls.before = KasperRelax.fit(clothed)
        for channel in cls.before.values():
            channel.flags.writeable = False
        cls.after = KasperHands.fit(cls.before)

    def test_uv_splits(self):
        p, k = self.before['positions'], self.before['kind']
        fixed = (k != 0) | (p[:, 1] > 1.10)
        for key, src in self.before.items():
            dst = self.after[key]
            self.assertEqual(dst.dtype, src.dtype)
            self.assertEqual(dst.shape, src.shape)
            self.assertTrue(np.isfinite(dst).all())
            if key not in ('positions', 'normals'):
                np.testing.assert_array_equal(src, dst)
                continue
            np.testing.assert_array_equal(src[fixed], dst[fixed])
            _, i, inv = np.unique(np.column_stack((p, src, k)), axis=0,
                                  return_index=True, return_inverse=True)
            np.testing.assert_array_equal(dst, dst[i[inv.ravel()]])

    def test_flexion(self):
        # Sample rings at the same skinned vertices in both poses.
        def weight(index):
            j = self.before['joints']
            return ((j == index)*self.before['weights']).sum(1)

        def angle(a, b):
            return np.degrees(np.arccos(a@b/(np.linalg.norm(a)*np.linalg.norm(b))))

        old = self.before['positions']
        new = self.after['positions']
        for arm, digit in [(9, 22), (5, 21)]:
            rings = [(weight(i) > 67) & (weight(i+1) > 67) for i in range(arm, arm+3)]
            finger = np.flatnonzero(weight(digit) > 127)
            tip = finger[np.argsort(old[finger, 1])[:12]]

            def pose(p):
                elbow, wrist, knuckle = [p[ring].mean(0) for ring in rings]
                end = p[tip].mean(0)
                return (angle(wrist-elbow, knuckle-wrist),
                        angle(knuckle-wrist, end-knuckle), np.linalg.norm(end-wrist))

            a, b, c = pose(old)
            x, y, z = pose(new)
            print(f'Arm {arm}: wrist {a:.1f} -> {x:.1f} deg, fingers {b:.1f} -> {y:.1f} deg, '
                  f'wrist-tip chord {1000*c:.1f} -> {1000*z:.1f} mm')
            self.assertLess(x, min(10., a-5.))
            self.assertTrue(b+20. < y < 64.)
            self.assertTrue(.86*c < z < .95*c)

    def test_surface(self):
        p, q = self.before['positions'], self.after['positions']
        tri = self.before['triangles']
        touched = np.any(p != q, axis=1)[tri].any(1)
        f = tri[touched]

        def area(coords):
            a, b, c = coords[f].transpose(1, 0, 2)
            return np.cross(b-a, c-a)

        old, new = area(p), area(q)
        normals = self.after['normals']
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=2.e-7)
        # Each fingertip both twists and flexes, so compare face winding
        # with the resulting adjacent normals in its new local frame.
        self.assertGreater((new*normals[f].mean(1)).sum(1).min(), 0.)
        ratio = np.linalg.norm(new, axis=1)/np.linalg.norm(old, axis=1)
        self.assertGreater(ratio.min(), .50)
        self.assertLess(ratio.max(), 1.70)
        lo = q[f].min((0, 1))
        hi = q[f].max((0, 1))
        candidates = ((q[tri].min(1) <= hi) & (q[tri].max(1) >= lo)).all(1)
        cuts = crossings(dict(positions=q, triangles=tri[candidates]))
        self.assertFalse(touched[candidates][cuts].any())


if __name__ == '__main__':
    unittest.main()
