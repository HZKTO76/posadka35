"""Из unreal — python -B Tests/CityBoundsCheck.py. Геометрия без исходных данных."""
from itertools import permutations
import math
import unittest

import CityLinks as paths


def crossing(points, i, side):
    _, k, limit = next(edge for edge in paths.EDGES if edge[0] == side)
    p, q = points[i], points[i+1]
    t = (limit-p[k])/(q[k]-p[k])
    return [side, i, 0, "", 123, 0, i, i+1, "", 0, 0, 0, *paths.lerp(p, q, t)]


class Bounds(unittest.TestCase):
    def test_two_cuts_on_same_segment(self):
        points = [(paths.N-10., 0.), (paths.S+10., 0.)]
        a, b = [crossing(points, 0, side) for side in ("N", "S")]
        span, = paths.spans([0, 1], points, [b, a])
        self.assertTrue(span[-1])
        self.assertAlmostEqual(span[-2], paths.S-paths.N)
        for cuts in ([a, a], [b], [a, b[:4]+[333]+b[5:]], [["W"]+a[1:], b], [a, b[:12]+[0., 0.]]):
            with self.assertRaises(ValueError):
                list(paths.spans([0, 1], points, cuts))
        for ids in ([0, 1, 0], [0, 1, 0, 1]):
            with self.assertRaises(ValueError):
                list(paths.spans(ids, points, [a, b]))

    def test_multiple_entries(self):
        points = [(paths.N+(-1)**i, i) for i in range(5)]
        cuts = [crossing(points, i, "N") for i in range(4)]
        for order in permutations(cuts):
            spans = list(paths.spans(list(range(5)), points, order))
            self.assertEqual([s[-1] for s in spans], [False, True, False])
            self.assertEqual([s[2] for s in spans], [[1], [2], [3]])
        for omitted in (cuts[::2], [cuts[0], cuts[-1]]):
            with self.assertRaises(ValueError):
                list(paths.spans(list(range(5)), points, omitted))

    def test_corner_and_tangent(self):
        for points in ([(paths.N+1., 0.), (paths.N, 1.), (paths.N+1., 2.)],
                       [(paths.N+1., paths.E+1.), (paths.N-1., paths.E-1.), (paths.N+1., paths.E+1.)]):
            with self.assertRaises(ValueError):
                list(paths.spans([0, 1, 2], points, [crossing(points, i, "N") for i in range(2)]))

    def test_surface_height_and_gaps(self):
        tri = [(0., 0., 1.), (2., 0., 3.), (0., 2., 5.)]
        for vertices in permutations(tri):
            result = paths.interval((-1., 1.), (3., 1.), vertices)
            self.assertEqual(result, (.25, .5, 3., 4.))
            self.assertIsNone(paths.interval((-1., 2.), (3., 2.), vertices))
        self.assertIsNone(paths.interval((0., 0.), (2., 1.), [(0., 0., z) for z in range(3)]))
        rows = [(0., 12., "ground"), (0., 3., "road"), (2., 4., "road"), (8., 12., "road")]
        self.assertEqual(paths.merged(rows, {"road"}), [[0., 4.], [8., 12.]])
        self.assertEqual(paths.merged(rows, {"dirt"}), [])
        self.assertTrue(math.isclose(paths.in_frame((paths.N+1., 0.), (paths.N-1., 0.)), 1.))


if __name__ == "__main__":
    unittest.main()
