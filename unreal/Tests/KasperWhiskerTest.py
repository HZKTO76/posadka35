"""Check the secondary comb on the finished Kasper beard without baking a rig."""
import unittest

import numpy as np

import KasperBake
import KasperBeard
import KasperGroom
import KasperHead
import KasperWhisker
from KasperBeardTest import _section, _strips


class WhiskerTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        decoded = KasperHead.decode('../ppl/kasper_cine.json', {'smileL': .16, 'smileR': .13})
        cls.head = KasperBake.portrait(decoded)
        groom = KasperGroom.build(cls.head, 'beard', refine=True)
        cls.before = KasperBeard.fit(cls.head, groom)
        for arr in cls.before.values():
            arr.flags.writeable = False
        cls.after = KasperWhisker.fit(cls.head, cls.before)
        cls.paths = [_strips(g).mean(2) for g in (cls.before, cls.after)]

    def test_root_pairs(self):
        a, b = self.before, self.after
        repeat = KasperWhisker.fit(self.head, a)
        self.assertEqual(len(b['strand_ids']), 11000)
        for key, values in a.items():
            np.testing.assert_array_equal(b[key], repeat[key])
            if key not in ('positions', 'normals', 'colors'):
                np.testing.assert_array_equal(b[key], values)
        np.testing.assert_array_equal(_strips(a)[:, 0], _strips(b)[:, 0])

    def test_chin_outline(self):
        # Measure the bridge separately from the side stubble, which
        # crosses the same horizontal section once the fold is softened.
        # The fan of KasperWhisker.fit ends 21 mm from its part.
        old, new = self.paths
        bridge = abs(old[:, 0, 0]-.7) < 21.

        def span(q, y):
            return np.ptp(np.percentile(_section(q[bridge], y), [10, 90]))

        for y in (1570., 1567., 1563.):
            entire = [np.ptp(np.percentile(_section(q, y), [10, 90])) for q in (old, new)]
            self.assertLess(abs(entire[1]-entire[0]), 3.)
        for y in (1584., 1579., 1570., 1567., 1563.):
            print('Beard central span at', y, 'mm', round(span(old, y), 2),
                  '->', round(span(new, y), 2))
        self.assertLess(span(new, 1584.), span(old, 1584.))
        self.assertGreater(span(new, 1570.), span(old, 1570.)+3.)
        self.assertTrue(1.25 < span(new, 1570.)/span(new, 1584.) < 1.6)
        self.assertLess(span(new, 1570.), span(new, 1567.))
        self.assertLess(span(new, 1567.), span(new, 1563.))
        x, y, _ = new[:, 0].T
        middle = (abs(x) < 10.) & (y < 1558.)
        offset = new[middle, 2, 1]-old[middle, 2, 1]
        self.assertTrue(-9. < np.median(offset) < -3.)
        lip = (abs(x) < 28.) & (y > 1605.)
        self.assertGreater(np.median(old[lip, 2, 1]-new[lip, 2, 1]), .5)
        self.assertGreater(np.sum(abs(_section(new, 1605.)) < 4.),
                           np.sum(abs(_section(old, 1605.)) < 4.))

    def test_shading(self):
        x, y, _ = self.paths[1][:, 0].T
        a, b = (g['colors'].reshape(-1, 3, 2, 4).astype(float)
                for g in (self.before, self.after))
        chin = (abs(x) < 16.) & (y < 1556.)
        lum = [np.mean(row[chin, :, :, :3]@[.2126, .7152, .0722]) for row in (a, b)]
        self.assertTrue(.7 < lum[1]/lum[0] < .9)
        rough = b[:, :, :, 3]/255.
        print('Chin linear luma ratio', round(lum[1]/lum[0], 3),
              'roughness range', round(rough.min(), 3), round(rough.max(), 3))
        self.assertGreater(rough.min(), .5)
        self.assertLess(rough.max(), .87)
        self.assertTrue((np.diff(rough, axis=1) > 0.).all())


if __name__ == '__main__':
    unittest.main()
