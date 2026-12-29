"""Cross-body strap on Kasper's fitted body. Run from unreal/, distances in mm."""
import unittest

import numpy as np
from scipy.spatial import cKDTree

import KasperBake
import KasperBody
import KasperCloth
import KasperSkin
import KasperSling
import KasperWebbing
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class SlingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.heads = KasperBake.expressions('../ppl/kasper_cine.json')
        head = cls.heads[0]
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = KasperSkin.layout(KasperBake.fit_clothes(body, head))
        cls.mesh = KasperSling.build(cls.body)
        cls.p = cls.mesh['positions'].astype(float)*1000.
        cls.f = cls.mesh['triangles']
        # The two sides run in opposite order across the strap. Each of
        # twelve repeats shares its final row with the next one's start.
        cls.grid = np.arange(len(cls.p)).reshape(2, 12, 25, 19)

    def test_budget_and_skin(self):
        m, f = self.mesh, self.f
        count = len(self.p)
        for name, cols, dtype in [('positions', 3, '<f4'), ('normals', 3, '<f4'), ('uv', 2, '<f4'),
                                  ('colors', 4, 'u1'), ('joints', 4, 'u1'), ('weights', 4, 'u1'),
                                  ('triangles', 3, '<i4')]:
            self.assertEqual(m[name].shape, (len(f) if name == 'triangles' else count, cols))
            self.assertEqual(m[name].dtype, dtype)
            self.assertTrue(np.isfinite(m[name]).all())
        size = count*KasperBake.VERTEX.itemsize+f.nbytes
        print('Sling vertices, triangles, extra Body bytes', count, len(f), size)
        self.assertLessEqual(count+len(self.body['positions']), 160000)
        self.assertLessEqual(count, 12000)
        self.assertLessEqual(len(f), 21000)
        self.assertLessEqual(size, 950000)
        np.testing.assert_array_equal(np.unique(f), np.arange(count))
        self.assertTrue((m['weights'] == [255, 0, 0, 0]).all() and (m['joints'][:, 0] == 2).all())
        self.assertTrue((m['colors'][:, 3] == 255).all())

    def test_closed_and_smooth(self):
        m, f = self.mesh, self.f
        _, first, weld = np.unique(self.p, axis=0, return_index=True, return_inverse=True)
        weld = weld.ravel()
        self.assertEqual(len(first), 12*24*36)
        for key in ('positions', 'normals', 'colors', 'joints', 'weights'):
            values = m[key]
            a = values[self.grid]
            np.testing.assert_array_equal(a[:, :, -1], np.roll(a[:, :, 0], -1, axis=1))
            np.testing.assert_array_equal(a[0, :, :, [0, 18]], a[1, :, :, [18, 0]])
            np.testing.assert_array_equal(values, values[first[weld]])
        # A closed oriented torus after welding. Every directed edge has
        # exactly one reverse, including both rounded rims.
        t = weld[f]
        edges = np.column_stack((t.ravel(), np.roll(t, -1, 1).ravel()))
        unique = np.unique(edges, axis=0)
        self.assertEqual(len(unique), len(edges))
        np.testing.assert_array_equal(unique, np.unique(edges[:, ::-1], axis=0))
        self.assertEqual(len(first)-len(edges)//2+len(f), 0)
        a, b, c = self.p[f].transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        area = np.linalg.norm(n, axis=1)
        self.assertGreater(area.min()*.5, 1.)
        np.testing.assert_allclose(np.linalg.norm(m['normals'], axis=1), 1., atol=2.e-7)
        dot = np.einsum('ij,ikj->ik', n/area[:, None], m['normals'][f])
        self.assertGreater(dot.min(), .89)
        self.assertEqual(len(crossings(m)), 0)

    def test_chart(self):
        uv = self.mesh['uv']
        limits = KasperWebbing.uv([0, 1], [0, 1])
        self.assertTrue(((uv >= limits[0]) & (uv <= limits[1])).all())
        chart = uv[self.grid]
        np.testing.assert_array_equal(chart[:, :, 0, :, 0], limits[0, 0])
        np.testing.assert_array_equal(chart[:, :, -1, :, 0], limits[1, 0])
        np.testing.assert_array_equal(chart[0], chart[1, :, :, ::-1])
        self.assertTrue((np.diff(chart[:, :, :, :, 0], axis=2) > 0.).all())
        # Mirrored inner UVs must keep their opposite handedness even in
        # the half-precision UV stream. Neither side can collapse at a rim.
        for dtype in ('f4', 'f2'):
            a, b, c = uv.astype(dtype).astype(float)[self.f].transpose(1, 0, 2)
            u, v = b-a, c-a
            det = u[:, 0]*v[:, 1]-v[:, 0]*u[:, 1]
            self.assertGreater(abs(det).min(), 2.e-6)
            self.assertTrue((det[:len(det)//2] > 0).all() and (det[len(det)//2:] < 0).all())
        tangent, sign = KasperBake.tangent_frame(self.mesh, True)
        np.testing.assert_allclose(np.linalg.norm(tangent, axis=1), 1., atol=1.e-6)
        self.assertTrue((sign[self.grid[0]] == 1).all() and (sign[self.grid[1]] == -1).all())

    def test_size_and_route(self):
        outer, inner = self.p[self.grid[:, :, :-1]].reshape(2, -1, 19, 3)
        width = np.linalg.norm(outer[:, 0]-outer[:, -1], axis=1)
        line = inner[:, 9]
        thickness = np.linalg.norm(outer[:, 9]-line, axis=1)
        length = np.linalg.norm(np.roll(line, -1, axis=0)-line, axis=1).sum()
        print('Inner length, width range, thickness mm', length, width.min(), width.max(), thickness.mean())
        np.testing.assert_allclose(width, 42., atol=1.6)
        np.testing.assert_allclose(thickness, 2.06, atol=.01)
        self.assertLess(abs(length/(12*KasperWebbing.PERIOD_MM)-1.), .05)
        # In the front view the band descends from image right to left.
        x, y, z = line.T
        front = (z > 130.) & (y > 1030.) & (y < 1440.)
        self.assertGreater(np.ptp(y[front]), 380.)
        self.assertTrue((np.diff(y[front]) < 0.).all() and (np.diff(x[front]) < 0.).all())
        np.testing.assert_allclose(x[front], .73*(y[front]-1240.)-21., atol=2.)
        self.assertTrue(y.max() > 1500. and 910. < y.min() < 970. and z.min() < -160.)

    def test_contacts(self):
        strip = self.p[self.f]
        body = self.body
        p = body['positions'].astype(float)*1000.
        f = body['triangles']
        # A positive lower bound by separating axes also excludes coplanar
        # intersections. The query radius caps the reported bound.
        gap = _clearance(strip, p[f], 1.5)
        skin = _clearance(strip, p[f[body['kind'][f[:, 0]] == 0]], 18.)
        heads = [_clearance(strip, h['positions'].astype(float)[h['triangles']]*1000., 15.)
                 for h in self.heads]
        print('Minimum gaps to body, skin and both head poses, mm >=', gap, skin, heads)
        self.assertGreater(gap, .75)
        self.assertGreater(skin, 10.)
        self.assertGreater(min(heads), 8.)
        # Check both rolled edges independently. A nearest fabric vertex
        # gives an upper bound on the local distance to the shirt surface.
        shirt = cKDTree(p[KasperCloth._shirt(body)])
        for col in (0, 18):
            edge = self.grid[0, :, :, col].ravel()
            ids = np.isin(self.f, edge).any(1)
            lower = _clearance(strip[ids], p[f], 2.)
            upper = shirt.query(self.p[edge])[0]
            print('Side', col, 'gap bounds mm', lower, upper.max())
            self.assertGreater(lower, 1.)
            self.assertLess(np.median(upper), 5.)
            self.assertLess(upper.max(), 15.)


if __name__ == '__main__':
    unittest.main()
