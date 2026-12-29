"""Verify the seated grey-jersey arms, including contact after the whole pose."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperForearms
import KasperGather
import KasperHead
import KasperSeat
import KasperSkin
from KasperCloth import _shirt
from KasperSeatProjection import envelope
from KasperSeatScan import _crossings, _gap


class ForearmsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        raw = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.source = KasperSkin.layout(KasperGather.fit(KasperBake.fit_clothes(raw, head)))
        for value in cls.source.values():
            value.flags.writeable = False
        cls.arms = KasperForearms.fit(cls.source)
        cls.seated = KasperSeat.fit(cls.source)
        cls.p, cls.q, cls.r = [b['positions'].astype(float)*1000.
                               for b in (cls.source, cls.arms, cls.seated)]
        cls.shirt = _shirt(cls.source)
        cls.skin = (cls.source['kind'] == 0) & (cls.p[:, 1] < 1400.)
        cls.hand = cls.skin & (cls.source['uv'][:, 0]*2240. < 410.)
        cls.tri = cls.source['triangles']

    def test_scope(self):
        x, _, z = self.p.T
        fixed = ~(self.skin | self.shirt) | (abs(x) < 129.)
        # The folded neck binding is sewn onto the high inside edge.
        binding = self.tri[self.shirt[self.tri[:, 0]]][85616:].ravel()
        fixed[binding[self.p[binding, 1] > 1490.]] = True
        untouched = fixed | (self.shirt & (abs(x) < 250.) & (z > 180.))
        for channel, source in self.source.items():
            actual = self.arms[channel]
            self.assertEqual(source.shape, actual.shape)
            self.assertEqual(source.dtype, actual.dtype)
            self.assertTrue(np.isfinite(actual).all())
            if channel in ('positions', 'normals'):
                keep = untouched if channel == 'positions' else fixed
                np.testing.assert_array_equal(actual[keep], source[keep])
                keys = np.column_stack((self.p, source))
                _, first, ids = np.unique(keys, axis=0, return_index=True, return_inverse=True)
                np.testing.assert_array_equal(actual, actual[first[ids.ravel()]])
            else:
                np.testing.assert_array_equal(actual, source)
        np.testing.assert_array_equal(self.q[self.skin], self.r[self.skin])

    def test_pose(self):
        # Dominant joints identify wrist, palm, fingers and thumb independently
        # of the seated pose. Both thumbs should be inward of the index side.
        joints = self.source['joints'][:, 0]
        for side, ids in ((1, (7, 8, 21, 23)), (-1, (11, 12, 22, 24))):
            wrist, palm, fingers, thumb = [self.r[self.skin & (joints == i)].mean(0)
                                            for i in ids]
            self.assertLess(np.linalg.norm(palm-[side*220., 895., 440.]), 40.)
            self.assertGreater(side*(palm[0]-thumb[0]), 35.)
            self.assertGreater(wrist[1]-fingers[1], 40.)
            self.assertGreater(fingers[2]-wrist[2], 35.)
            self.assertGreater(palm[1]-fingers[1], 12.)
            self.assertLess(side*(fingers[0]-palm[0]), -20.)
        x, y, z = self.p.T
        cap = self.shirt & (x > 225.) & (x < 260.) & (y > 1460.) & (z > 0.)
        self.assertGreater(cap.sum(), 10)
        self.assertGreater(np.median(self.r[cap, 1]-y[cap]), 60.)

    def test_silhouette(self):
        # A 10 mm sampling step follows the actual triangle edges in front
        # and oblique views, including extrema between longitudinal rings.
        x, y, z = self.r.T
        for side in (-1, 1):
            top = [y[self.shirt & (abs(x*side-band) < 6.)].max()
                   for band in range(165, 301, 10)]
            self.assertLess(np.ptp(top), 35.)
            arm = self.tri[(self.skin & (x*side > 0.))[self.tri[:, 0]]]
            for angle in (0., .45):
                projected = np.column_stack((y, side*x*np.cos(angle)+z*np.sin(angle)))
                heights = np.arange(965., 1246., 10.)
                outline = [envelope(projected, arm, h)[-1][1] for h in heights]
                slope = np.rad2deg(np.arctan(np.diff(outline)/10.))
                turn = np.max(abs(np.diff(slope)))
                self.assertLess(turn, 22.)
                print(f'Side {side:+d}, view {angle:.2f} rad, max elbow turn {turn:.2f}°')

    def test_surfaces(self):
        moved = np.any(self.q != self.p, axis=1)
        f = self.tri[moved[self.tri].any(1)]

        def surface(p):
            a, b, c = p[f].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            area = np.linalg.norm(n, axis=1)
            return n/area[:, None], area

        _, before = surface(self.p)
        _, after = surface(self.q)
        ratio = after/before
        self.assertGreater(ratio.min(), .20)
        self.assertLess(ratio.max(), 2.50)
        fingers = (self.skin & (self.p[:, 1] < 850.))[f].all(1)
        np.testing.assert_allclose(ratio[fingers], 1., atol=.003)
        normals = self.seated['normals']
        np.testing.assert_allclose(np.linalg.norm(normals[moved], axis=1), 1., atol=2.e-7)
        face, _ = surface(self.r)
        cosine = (face[:, None]*normals[f]).sum(2)
        self.assertGreater(cosine.min(), 0.)
        print(f'{len(f)} arm and sleeve facets, area ratios {ratio.min():.3f}–{ratio.max():.3f}, '
              f'minimum seated corner cosine {cosine.min():.3f}')

    def test_contacts(self):
        # Test the final body with the chest rolls and thighs in place.
        self.assertEqual(len(_crossings(self.r, self.tri)), 0)
        xyz = self.r[self.tri]
        first = self.tri[:, 0]
        jersey = xyz[self.shirt[first]]
        trousers = xyz[((self.source['kind'] == 1) & ~self.shirt)[first]]
        for side in (-1, 1):
            half = self.p[:, 0]*side > 0.
            sleeve = _gap(xyz[(self.skin & half)[first]], jersey)
            thigh = _gap(xyz[(self.hand & half)[first]], trousers)
            self.assertGreater(sleeve, .5)
            self.assertGreater(thigh, .4)
            self.assertLess(thigh, 7.)
            print(f'Side {side:+d}, arm to jersey {sleeve:.3f} mm, hand to lap {thigh:.3f} mm')


if __name__ == '__main__':
    unittest.main()
