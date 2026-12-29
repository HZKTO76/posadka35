"""Small independent geometry checks for the seated P35H scanner."""
import unittest

import numpy as np

from KasperSeatScan import _counts, _crossings, _gap
from KasperStanceTest import crossings


class SeatScanTest(unittest.TestCase):
    def test_partition(self):
        # One long triangle crosses many partition boundaries and a pair
        # of its contacts are deliberately on opposite sides of the split.
        points = [[-120., -10., 0.], [120., -10., 0.], [0., 40., 0.]]
        for x in np.arange(-160., 161., 8.):
            points.extend([[x, -5., -4.], [x, -5., 4.], [x+2., 1., -2.]])
        p = np.asarray(points)
        f = np.arange(len(p)).reshape(-1, 3)
        whole = crossings(dict(positions=p*.001, triangles=f))
        self.assertGreater(len(whole), 10)
        result = _crossings(p, f, limit=6)
        np.testing.assert_array_equal(result, np.unique(whole, axis=0))

    def test_triangle_gap(self):
        # The nearest vertices are far apart. One triangle projects into
        # the other, so its real gap is just the offset of the planes.
        a = np.array([[[0., 0., 0.], [40., 0., 0.], [0., 40., 0.]]])
        b = np.array([[[8., 8., .6], [9., 8., .6], [8., 9., .6]]])
        self.assertAlmostEqual(_gap(a, b), .6)
        b[0, 0, 2] = -1.
        self.assertAlmostEqual(_gap(a, b), 0.)

    def test_reported_groups(self):
        regions = np.array(['hands', 'arms', 'sleeves', 'abdomen', 'trousers', 'shoes', 'shirt'])
        p = np.array([[0, 4], [1, 2], [3, 4], [4, 5], [4, 6], [2, 2]])
        result = _counts(p, regions)
        self.assertEqual(result['total'], 6)
        self.assertEqual(result['arms_and_hands_to_clothes'], 2)
        self.assertEqual(result['arms_and_hands_to_sleeves'], 1)
        self.assertEqual(result['jersey_to_trousers'], 2)
        self.assertEqual(result['abdomen_to_trousers'], 1)
        self.assertEqual(result['shoes_to_trousers'], 1)
        self.assertEqual(result['by_region']['sleeves/sleeves'], 1)


if __name__ == '__main__':
    unittest.main()
