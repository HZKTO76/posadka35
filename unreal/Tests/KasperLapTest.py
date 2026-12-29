"""Checks on the seated trouser and shoe mesh. Run from unreal/, units mm."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperGather
import KasperHead
import KasperLap
import KasperSkin
from KasperCloth import _shirt
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class LapTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        raw = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        fitted = KasperBake.fit_clothes(raw, head)
        cls.source = KasperSkin.layout(KasperGather.fit(fitted))
        for channel in cls.source.values():
            channel.flags.writeable = False
        cls.posed = KasperLap.fit(cls.source)
        cls.p, cls.q = [b['positions'].astype(float)*1000. for b in (cls.source, cls.posed)]
        cls.tri = cls.source['triangles']
        cls.shirt = _shirt(cls.source)
        cls.legs = (cls.source['kind'] == 1) & ~cls.shirt
        cls.shoes = cls.source['kind'] == 2

    def test_channels_and_seams(self):
        fixed = ~(self.shoes | self.legs)
        for name, source in self.source.items():
            posed = self.posed[name]
            self.assertEqual(source.dtype, posed.dtype)
            self.assertEqual(source.shape, posed.shape)
            self.assertTrue(np.isfinite(posed).all())
            if name not in ('positions', 'normals'):
                np.testing.assert_array_equal(posed, source)
                continue
            np.testing.assert_array_equal(posed[fixed], source[fixed])
            key = np.column_stack((self.p, self.source['kind'], source))
            _, first, weld = np.unique(key, axis=0, return_index=True, return_inverse=True)
            np.testing.assert_array_equal(posed, posed[first[weld.ravel()]])
        waist = self.legs & (self.p[:, 1] >= 896.)
        np.testing.assert_array_equal(self.p[waist], self.q[waist])

    def test_surface(self):
        leg = self.legs[self.tri[:, 0]]
        shoe = self.shoes[self.tri[:, 0]]
        f = self.tri[leg | shoe]
        normals = self.posed['normals']
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=2.e-7)

        def surface(p):
            a, b, c = p[f].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            area = np.linalg.norm(n, axis=1)
            edges = np.linalg.norm(p[f]-np.roll(p[f], 1, axis=1), axis=2)
            return n/area[:, None], area, edges

        _, a, old = surface(self.p)
        n, b, new = surface(self.q)
        self.assertGreater((n*normals[f].mean(1)).sum(1).min(), .40)
        for ratio in (b/a, new/old):
            self.assertGreater(ratio.min(), .33)
            self.assertLess(ratio.max(), 2.4)
        fabric = self.legs[f[:, 0]]
        self.assertAlmostEqual(b[fabric].sum()/a[fabric].sum(), 1., delta=.01)
        np.testing.assert_allclose(new[~fabric], old[~fabric], rtol=0., atol=.00015)

    def test_support(self):
        q = self.q
        seat, floor = KasperLap.SEAT_MM, KasperLap.FLOOR_MM
        self.assertEqual(seat-floor, 430.)
        # Check the seat up to its front edge, including triangle interiors.
        front = 315.
        seated = self.legs & (q[:, 2] <= front)
        self.assertGreater(q[seated, 1].min(), seat)
        tri = self.tri[self.legs[self.tri[:, 0]]]
        i, j = tri.ravel(), np.roll(tri, 1, axis=1).ravel()
        cut = (q[i, 2] <= front) & (q[j, 2] > front)
        a, b = q[i[cut]], q[j[cut]]
        t = (front-a[:, 2])/(b[:, 2]-a[:, 2])
        self.assertGreater((a[:, 1]+t*(b[:, 1]-a[:, 1])).min(), seat)
        self.assertAlmostEqual(q[:, 1].min(), floor, delta=.0001)
        for side in (-1., 1.):
            half = side*q[:, 0] > 0.
            support = q[half & seated & (q[:, 1] < seat+4.)]
            self.assertGreater(np.ptp(support[:, 2]), 250.)
            sole = q[half & self.shoes & (q[:, 1] < floor+.0001)]
            self.assertGreaterEqual(len(sole), 3)
            self.assertGreater(np.ptp(sole[:, 2]), 90.)
            self.assertGreater(np.ptp(sole[:, 0]), 50.)
            self.assertEqual(np.linalg.matrix_rank(sole[1:]-sole[0]), 2)

    def test_knee_angles(self):
        # Use section centres of the actual trousers as joint proxies.
        for side in (-1., 1.):
            leg = self.legs & (side*self.p[:, 0] > 0.)
            y = self.p[:, 1]

            def centre(lo, hi):
                points = self.q[leg & (y > lo) & (y < hi)]
                return .5*(points.max(0)+points.min(0))

            hip, knee, ankle = centre(730., 790.), centre(450., 500.), centre(110., 155.)
            self.assertTrue(50. < side*(knee[0]-hip[0]) < 95.)
            self.assertLess(abs(knee[0]-ankle[0]), 20.)
            u, v = hip-knee, ankle-knee
            self.assertTrue(285. < -u[2] < 350. and 315. < -v[1] < 360.)
            angle = np.degrees(np.arccos(u@v/np.linalg.norm(u)/np.linalg.norm(v)))
            self.assertTrue(95. < angle < 115.)
            print(f'Leg {side:+.0f}, estimated knee angle {angle:.1f} degrees')

    def test_contacts(self):
        self.assertEqual(len(crossings(self.posed)), 0)
        leg = self.tri[self.legs[self.tri[:, 0]]]
        shirt = self.tri[self.shirt[self.tri[:, 0]]]
        gap = _clearance(self.q[leg], self.q[shirt], 5.)
        self.assertGreater(gap, 2.)
        print(f'No transverse intersections, shirt separation >= {gap:.4f} mm')


if __name__ == '__main__':
    unittest.main()
