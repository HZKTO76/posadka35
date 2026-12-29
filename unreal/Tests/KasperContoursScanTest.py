"""Independent checks for the sections and angles of the C++ contour scanner."""
import unittest

import numpy as np

from KasperContoursScan import _chin, _cut, _front, _normals, _profiles, _turn


class ContoursScanTest(unittest.TestCase):
    def test_overhang(self):
        # At Y=0 the two triangles span different parts of the same XZ section.
        # The front of the overlap is determined by different sheets at X=0 and X=1.5.
        triangles = np.array([[[-2., 0., 3.], [2., 0., 3.], [0., 1., 4.]],
                              [[-4., -1., 0.], [4., -1., 8.], [0., 1., 0.]]])
        segments = _cut(triangles, 0.)
        self.assertAlmostEqual(_front(segments, 0.), 3.)
        self.assertAlmostEqual(_front(segments, 1.5), 3.5)
        with self.assertRaises(ValueError):
            _front(segments, 3.)

    def test_sections(self):
        # A 100 mm wide planar sheet facing +Z with a known diagonal tilt.
        points = np.array([[-50., 1530., 70.], [50., 1530., 120.],
                           [50., 1640., 120.], [-50., 1640., 70.]])
        tri = np.array([[0, 1, 2], [0, 2, 3]])
        report = _profiles(points, tri)
        rows = np.array(report['sections_mm'])
        np.testing.assert_array_equal(rows[:, 0], np.arange(1540., 1632., 2.))
        np.testing.assert_allclose(rows[:, 3], 100.)
        np.testing.assert_allclose(rows[:, 7], 95.)
        np.testing.assert_allclose(rows[:, 5], 170./np.sqrt(2.), atol=1.e-5)
        normals, area = _normals(points, tri)
        np.testing.assert_allclose(normals[:, 2], 2./np.sqrt(5.))
        np.testing.assert_allclose(area, 2750.*np.sqrt(5.))

    def test_fold_and_angle(self):
        y = np.arange(-9., 9.5, .5)
        z = abs(y)
        result = _chin(y, z)
        self.assertEqual(result['depth_below_chord_mm'], 9.)
        self.assertEqual(result['deepest_y_mm'], 0.)
        self.assertEqual(result['peak_turn'], dict(degrees=90., y_mm=0., secant_height_mm=6.))
        self.assertEqual(_turn(y, y*.5, 12)['degrees'], 0.)


if __name__ == '__main__':
    unittest.main()
