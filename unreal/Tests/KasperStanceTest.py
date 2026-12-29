"""Checks on Kasper's actual mesh. Run from unreal/ with NumPy installed."""
from pathlib import Path
import unittest

import numpy as np

from KasperBody import decode
from KasperStance import fit

SOURCE = Path(__file__).resolve().parents[2]/'ppl'/'kasper.json'


def crossings(body):
    """Triangle-to-triangle penetration test with a 0.2 micron tolerance.

    Sweep boxes along X. Ignore touching neighbours and coplanar contact.
    A transverse crossing must straddle both planes and overlap along
    each of the nine axes formed by a pair of triangle edges.
    """
    p = body['positions'].astype(np.float64)
    t = body['triangles']
    points = p[t]
    low = points.min(axis=1)
    high = points.max(axis=1)
    order = np.argsort(low[:, 0])
    x = low[order, 0]
    starts = np.arange(len(order))+1
    count = np.searchsorted(x, high[order, 0], side='right')-starts
    i = np.repeat(np.arange(len(order)), count)
    j = np.arange(len(i))+np.repeat(starts-(np.cumsum(count)-count), count)
    a, b = order[i], order[j]
    for axis in (1, 2):
        overlap = (low[a, axis] <= high[b, axis]) & (low[b, axis] <= high[a, axis])
        a, b = a[overlap], b[overlap]
    _, weld = np.unique(p, axis=0, return_inverse=True)
    ids = weld.ravel()[t]
    shared = (ids[a, :, None] == ids[b, None, :]).any(axis=(1, 2))
    a, b = a[~shared], b[~shared]
    edges = np.roll(points, -1, axis=1)-points
    n = np.cross(edges[:, 0], edges[:, 1])
    n /= np.linalg.norm(n, axis=1)[:, None]
    tol = .0000002
    for _ in range(2):
        projection = np.einsum('tij,tj->ti', points[b]-points[a, :1], n[a])
        passed = (projection.min(axis=1) < -tol) & (projection.max(axis=1) > tol)
        a, b = b[passed], a[passed]
    for ea in range(3):
        for eb in range(3):
            axis = np.cross(edges[a, ea], edges[b, eb])
            margin = tol*np.linalg.norm(axis, axis=1)
            pa = np.einsum('tij,tj->ti', points[a], axis)
            pb = np.einsum('tij,tj->ti', points[b], axis)
            passed = ((pa.max(axis=1)-pb.min(axis=1) >= margin)
                      & (pb.max(axis=1)-pa.min(axis=1) >= margin))
            a, b = a[passed], b[passed]
    return np.sort(np.column_stack((a, b)), axis=1)


class Stance(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = decode(SOURCE)
        for values in cls.source.values():
            values.flags.writeable = False
        cls.posed = fit(cls.source)

    def test_channels_and_seams(self):
        for channel, source in self.source.items():
            actual = self.posed[channel]
            self.assertEqual(actual.dtype, source.dtype)
            self.assertEqual(actual.shape, source.shape)
            self.assertTrue(np.isfinite(actual).all())
            if channel not in ('positions', 'normals'):
                np.testing.assert_array_equal(actual, source)
        p = self.source['positions']
        kind = self.source['kind']
        untouched = (kind == 2) | ((kind == 0) & (p[:, 1] > 1.34))
        for channel in ('positions', 'normals'):
            source, actual = self.source[channel], self.posed[channel]
            np.testing.assert_array_equal(actual[untouched], source[untouched])
            match = np.column_stack((p, kind, source))
            _, first, ids = np.unique(match, axis=0, return_index=True, return_inverse=True)
            np.testing.assert_array_equal(actual, actual[first[ids.ravel()]])

    def test_geometry(self):
        p = self.posed['positions']
        n = self.posed['normals']
        t = self.posed['triangles']
        np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=2.e-7)
        a, b, c = p[t].transpose(1, 0, 2)
        area = np.cross(b-a, c-a)
        self.assertTrue((np.linalg.norm(area, axis=1) > 1.e-10).all())
        # The original trouser mesh has a few sharp folds. None are on arms.
        upper = (p[t, 1].min(axis=1) > 1.) | (self.posed['kind'][t[:, 0]] == 0)
        dot = np.einsum('ij,ij->i', area, n[t].mean(axis=1))
        self.assertTrue((dot[upper] > 0.).all())

    def test_relaxed_posture(self):
        src = self.source['positions']
        p = self.posed['positions']
        k = self.posed['kind']
        for side in (-1, 1):
            arm = (k == 0) & (side*p[:, 0] > 0)
            wrist = arm & (np.abs(src[:, 1]-.84) < .02)
            elbow = arm & (np.abs(src[:, 1]-1.09) < .02)
            self.assertGreater(np.ptp(p[wrist, 0]), 1.30*np.ptp(src[wrist, 0]))
            x, y, z = p[wrist].mean(axis=0)
            self.assertTrue(.285 < side*x < .35 and .84 < y < .93)
            self.assertGreater(z, p[elbow, 2].mean()+.04)
            self.assertGreater(side*p[elbow, 0].mean(), side*x+.04)
            self.assertTrue(.46 < np.max(side*p[arm, 0]) < .50)

    def test_crossing_detector(self):
        points = np.array([[0.,0.,0.], [1.,0.,0.], [0.,1.,0.],
                           [.1,.1,1.], [.1,.1,-1.], [.8,.8,1.]])
        triangles = np.arange(6).reshape(2,3)

        def count():
            return len(crossings(dict(positions=points, triangles=triangles)))

        self.assertEqual(count(), 1)
        points[3:, :2] += .5  # overlapping boxes, disjoint triangles
        self.assertEqual(count(), 0)
        points[3:, :2] -= .5
        points[4, 2] = 0.  # contact only
        self.assertEqual(count(), 0)

    def test_no_new_crossings(self):
        before = set(map(tuple, crossings(self.source)))
        after = set(map(tuple, crossings(self.posed)))
        self.assertEqual(after-before, set())
        joints, weights = self.posed['joints'], self.posed['weights']
        arms = np.isin(joints, [5, 6, 7, 8, 9, 10, 11, 12, 21, 22, 23, 24])
        affected = (arms & (weights > 0)).any(axis=1)
        on_arm = affected[self.posed['triangles']].any(axis=1)
        self.assertFalse(any(on_arm[i] or on_arm[j] for i, j in after))
        self.assertGreater(len(before-after), 1000)
        print(f'Crossing triangle pairs: {len(before)} -> {len(after)}, '
              f'{len(after-before)} introduced, none on arms or sleeves')


if __name__ == '__main__':
    unittest.main()
