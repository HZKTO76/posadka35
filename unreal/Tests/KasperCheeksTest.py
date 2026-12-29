"""Measure both cheeks on the posed Kasper mesh before packing P35H."""
import unittest
from unittest.mock import patch

import numpy as np

import KasperBake
import KasperBody
import KasperCheeks
import KasperCurb
import KasperSkin
from KasperContactTest import winding
from KasperContourTest import _normals
from KasperStanceTest import crossings


def _profile(head, side):
    # Actual intersections of horizontal planes with triangle edges.
    # Project each half of the head on the horizontal axis of each view.
    p = head['positions'].astype(float)*1000.
    p[:, 0] *= side
    tri = head['triangles']
    heights = np.arange(1548., 1617., 2.)
    i, j = tri.ravel(), np.roll(tri, 1, axis=1).ravel()
    valid = ((p[i, 1] > heights.min()) & (p[j, 1] <= heights.max()) &
             (p[i, 1] > p[j, 1]) & (p[i, 0] > 35.))
    a, b = p[i[valid]], p[j[valid]]
    angle = np.deg2rad([0., 15., 30., 40., 50.])
    axis = np.stack((np.cos(angle), np.zeros_like(angle), np.sin(angle)))
    result = []
    for y in heights:
        t = (a[:, 1]-y)/(a[:, 1]-b[:, 1])
        c = a+t[:, None]*(b-a)
        result.append((c[(t >= 0.) & (t < 1.)]@axis).max(0))
    return np.asarray(result)


class CheeksTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = '../ppl/kasper_cine.json'
        with patch.object(KasperCheeks, 'fit', lambda h: h):
            cls.before = KasperBake.expressions(source)
        cls.after = KasperBake.expressions(source)

    def test_scope(self):
        for old, new in zip(self.before, self.after):
            x, y, z = old['positions'].T*1000.
            ear = (y >= 1616.) & (y < 1652.) & (z > 34.) & (z < 77.) & (abs(x) > 66.)
            fixed = ear | (abs(x) <= 51.) | (y >= 1636.) | (y < 1519.)
            for key in ('positions', 'normals'):
                np.testing.assert_array_equal(old[key][fixed], new[key][fixed])
                self.assertEqual(old[key].dtype, new[key].dtype)
                self.assertTrue(np.isfinite(new[key]).all())
            for key in ('triangles', 'source_vertex', 'uv', 'source_uv', 'joints', 'weights', 'ao'):
                np.testing.assert_array_equal(old[key], new[key])
            np.testing.assert_array_equal(old['positions'][:, 1], new['positions'][:, 1])
            n, a = _normals(old)
            m, b = _normals(new)
            self.assertGreater((n*m).sum(1).min(), .80)
            self.assertGreater((b/a).min(), .57)
            self.assertLess((b/a).max(), 1.22)
        for key in ('positions', 'normals'):
            np.testing.assert_array_equal(self.before[0][key]-self.before[1][key],
                                          self.after[0][key]-self.after[1][key])

    def test_shape(self):
        for side in (-1., 1.):
            a, b = [_profile(poses[0], side) for poses in (self.before, self.after)]
            # At 1580 mm measure projection beyond the chord joining the
            # lower neck at 1548 mm to the upper cheek at 1612 mm.
            old, new = [p[16]-.5*(p[0]+p[32]) for p in (a, b)]
            print('Side', side, 'projection at 0/15/30/40/50 degrees (mm)',
                  old.round(2), '->', new.round(2))
            self.assertTrue((new > 1.).all())
            self.assertTrue((new < old).all())
            self.assertTrue((new[2:] < .55*old[2:]).all())
            self.assertLess(abs(b[:, 0]-a[:, 0]).max(), 2.)
            # Reject a new kink where the upper cheek meets the jowl.
            def bend(profile):
                slopes = np.arctan((profile[2:]-profile[:-2])/4.)
                return np.degrees(abs(slopes[2:]-slopes[:-2])).max(0)
            print('Peak turn (degrees)', bend(a).round(2), '->', bend(b).round(2))
            self.assertLess(bend(b)[0], 10.)
            self.assertTrue((bend(b)[2:] < bend(a)[2:]).all())
            self.assertLess(abs(np.diff(b[:, 2:], axis=0)).max()/2., 1.)

    def test_attachments(self):
        old, new = self.before[0], self.after[0]
        source = KasperBody.decode('../ppl/kasper.json', float(old['cut'][0]))
        body = KasperSkin.layout(KasperBake.fit_clothes(source, new))
        for layer in (lambda h: KasperBake.groom(h, 'beard'), lambda h: KasperCurb.build(h, body)):
            a, b = layer(old), layer(new)
            for key in ('positions', 'normals'):
                np.testing.assert_array_equal(a[key], b[key])

    def test_full_blink(self):
        opened, closed = self.after
        tri = opened['triangles']
        for t in np.linspace(0., 1., 33, dtype='f4'):
            p, n = [opened[key]+t*(closed[key]-opened[key]) for key in ('positions', 'normals')]
            n /= np.linalg.norm(n, axis=1, keepdims=True)
            area, dot, _ = winding(tri, p, n)
            self.assertGreater(area, .004, t)
            self.assertGreater(dot, .045, t)
            self.assertEqual(len(crossings(dict(positions=p, triangles=tri))), 0, t)


if __name__ == '__main__':
    unittest.main()
