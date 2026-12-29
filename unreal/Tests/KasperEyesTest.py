"""Run in unreal/ via PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperEyesTest.py."""
import unittest
import numpy as np

from KasperHead import decode
from KasperEyes import build, close_lids


def front(mesh, center, step=.25):
    """Sample front-facing triangles from +Z in orthographic millimetres."""
    points = (mesh['positions'].astype(float)-center)*1000.
    tri = points[mesh['triangles']]
    lo, hi = tri.min(axis=1), tri.max(axis=1)
    ok = ((hi[:, 0] > -14.) & (lo[:, 0] < 14.) & (hi[:, 1] > -9.) &
          (lo[:, 1] < 8.) & (hi[:, 2] > 0.))
    a, b, c = tri[ok].transpose(1, 0, 2)
    e, f = b-a, c-a
    det = e[:, 0]*f[:, 1]-e[:, 1]*f[:, 0]
    ymin, ymax = lo[ok, 1], hi[ok, 1]
    x, y = np.meshgrid(np.arange(-14., 14.01, step), np.arange(-9., 8.01, step))
    z = np.full_like(x, -np.inf)
    for row, yy in enumerate(y[:, 0]):
        mask = (ymax >= yy) & (ymin <= yy) & (det > 1.e-10)
        if not mask.any():
            continue
        origin, u, v, d = a[mask], e[mask], f[mask], det[mask, None]
        dx = x[row, None, :] - origin[:, 0, None]
        dy = yy - origin[:, 1, None]
        l = (dx*v[:, 1, None]-dy*v[:, 0, None])/d
        r = (u[:, 0, None]*dy-u[:, 1, None]*dx)/d
        inside = (l >= 0) & (r >= 0) & (l+r <= 1.)
        depth = origin[:, 2, None]+l*u[:, 2, None]+r*v[:, 2, None]
        z[row] = np.where(inside, depth, -np.inf).max(axis=0)
    return x, y, z


def rotated(mesh, center, degrees):
    angle = np.radians(degrees)
    c, s = np.cos(angle), np.sin(angle)
    mat = np.array([[c, 0, s], [0, 1, 0], [-s, 0, c]])
    return dict(mesh, positions=(mesh['positions']-center)@mat+center)


class Eyes(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = '../ppl/kasper_cine.json'
        cls.head = decode(source)
        cls.blink = decode(source, {'blinkL': 1., 'blinkR': 1.})
        cls.closed = close_lids(cls.head, cls.blink)
        cls.eyes = build(cls.head['eyes'])

    def test_surface(self):
        layer = self.eyes
        tri, p, n = layer['triangles'], layer['positions'], layer['normals']
        self.assertEqual((len(tri), len(p)), (9648, 4898))
        np.testing.assert_array_equal(np.unique(tri), np.arange(len(p)))
        self.assertTrue((layer['weights'] == [255, 0, 0, 0]).all())
        self.assertEqual(set(layer['joints'][:, 0]), {25, 26})
        self.assertFalse(np.ptp(layer['joints'][tri, 0], axis=1).any())
        self.assertTrue((np.abs(np.linalg.norm(n, axis=1)-1.) < 2.e-7).all())
        a, b, c = p[tri].astype('f8').transpose(1, 0, 2)
        face = np.cross(b-a, c-a)
        area = np.linalg.norm(face, axis=1)
        dot = np.einsum('ijk,ik->ij', n[tri], face/area[:, None])
        self.assertGreater(area.min()*5.e5, .015)
        self.assertGreater(dot.min(), .997)
        uv = layer['uv'][tri].astype('f8')
        self.assertLess(np.linalg.det(uv[:, 1:]-uv[:, :1]).max(), -1.e-5)
        print('Eyes, minimum area mm²', round(area.min()*5.e5, 6),
              'minimum normal dot', round(dot.min(), 6))

    def test_globe(self):
        layer = self.eyes
        for idx, center in enumerate(self.head['eyes']['centers']):
            mask = layer['joints'][:, 0] == 25+idx
            rel = layer['positions'][mask]-center
            r = self.head['eyes']['radii'][idx]
            depth = self.head['eyes']['front_z'][idx]-center[2]
            distance = np.linalg.norm(rel, axis=1)
            np.testing.assert_allclose(distance[0], depth, atol=2.e-8)
            np.testing.assert_allclose(distance.min(), r, atol=1.e-7)
            self.assertLess(distance.max(), depth+1.e-7)
            self.assertGreater((depth-r)*1000., .44)
            self.assertLess((depth-r)*1000., .51)
            c = layer['colors'][mask]
            self.assertTrue((c[0, :3] == 1).all())
            self.assertTrue((c[0, 3] < c[-1, 3]))
            self.assertGreater(c[:, 0].max(), 100)
            self.assertTrue((c[:, 0] >= c[:, 2]).all())

    def test_closed_pose(self):
        a, b = self.blink, self.closed
        delta = (a['positions']-b['positions'])*1000.
        self.assertEqual(np.count_nonzero(delta[:, 1]), 440)
        self.assertTrue((delta >= 0.).all())
        self.assertLess(delta.max(), .651)
        self.assertFalse(delta[:, [0, 2]].any())
        self.assertTrue((np.linalg.norm(b['normals'], axis=1) > .99999).all())

        def cross(m):
            p, q, r = m['positions'][m['triangles']].astype('f8').transpose(1, 0, 2)
            return np.cross(q-p, r-p)
        self.assertTrue(((cross(a)*cross(b)).sum(axis=1) > 0.).all())
        for k in ('triangles', 'joints', 'weights', 'uv'):
            np.testing.assert_array_equal(a[k], b[k])

    def test_visibility(self):
        for i, center in enumerate(self.head['eyes']['centers']):
            for angle in (-30., 0., 30.):
                step = .125
                x, y, globe = front(rotated(self.eyes, center, angle), center, step)
                counts = []
                for pose in (self.head, self.blink, self.closed):
                    _, _, lid = front(rotated(pose, center, angle), center, step)
                    counts.append(int((globe > lid).sum()))
                self.assertGreater(counts[0], 4000)
                self.assertGreater(counts[1], 0)
                self.assertEqual(counts[2], 0)
                print('Eye', 25+i, 'yaw', angle, 'rays', x.size,
                      'open, blink, corrected', counts)

    def test_invalid(self):
        data = self.head['eyes']
        for field, bad in [('iris', '#?'), ('centers', data['centers'][::-1]),
                           ('radii', [0., .015]), ('radii', [np.nan, .02]),
                           ('front_z', [1., 2.]), ('front_z', [.14])]:
            with self.subTest(field=field), self.assertRaises(ValueError):
                build(dict(data, **{field: bad}))
        with self.assertRaisesRegex(ValueError, 'Mismatched'):
            close_lids(self.head, dict(self.blink, triangles=self.blink['triangles'][::-1]))


if __name__ == '__main__':
    unittest.main()
