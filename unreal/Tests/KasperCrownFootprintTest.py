"""Screen clip and foreshortening controls independent of the current export."""
import unittest

import numpy as np

from KasperCrownFootprint import _clip, _measure


class FootprintTest(unittest.TestCase):
    def test_border_and_winding(self):
        tri = np.array([[0., 0.], [2., 0.], [0., 2.]])
        for v in (tri, tri[::-1]):
            for size, area in (([1, 1], 1.), ([2, 2], 2.), ([1, 2], 1.5)):
                self.assertAlmostEqual(_clip(v, size), area)
            self.assertEqual(_clip(v-2., [2, 2]), 0.)

    def test_oblique_edge(self):
        # Oblique 3-4-5 terminal edge, horizontal growth. Its perpendicular
        # component is four pixels, independent of the three-pixel skew.
        p = np.array([[1., 2.], [1., 6.], [4., 2.], [7., 6.]])
        tri = np.array([[0, 1, 2], [1, 3, 2]])
        row = _measure(p, tri, np.array([2]), np.array([0]), np.array([8, 8]))
        self.assertEqual(row['median_width_px'], 4.)
        self.assertEqual(row['sum_px2'], 18.)
        self.assertEqual(row['tips'], 1)
        self.assertEqual(row['below_one_px'], 0)

    def test_end_on(self):
        p = np.array([[1., 2.], [1., 6.], [1., 3.], [1., 5.]])
        with self.assertRaisesRegex(ValueError, 'misses'):
            _measure(p, np.array([[0, 1, 2]]), np.array([2]), np.array([0]), np.array([8, 8]))


if __name__ == '__main__':
    unittest.main()
