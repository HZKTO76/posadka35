"""Run from unreal/ with Content/Python/Kasper in PYTHONPATH. Units mm."""
import unittest
import numpy as np

import KasperBody
import KasperCloth
import KasperCollar
import KasperHead
import KasperStance
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


def _surfaces(head, body):
    p = body['positions'].astype('f8')
    x = head['positions'].astype('f8')
    selector = body['triangles']
    active = p[selector, 1].max(1) > 1.41
    garment = body['kind'][selector[:, 0]] == 1
    shirt = selector[active & garment]
    throat = selector[active & ~garment]
    face = head['triangles']
    face = face[x[face, 1].min(1) < 1.58]
    return p, x, shirt, throat, face


def _contacts(head, body):
    p, x, shirt, throat, face = _surfaces(head, body)
    tri = np.vstack((shirt, throat, face+len(p)))
    pairs = crossings(dict(positions=np.vstack((p, x)), triangles=tri))
    u, v = pairs.T
    row = u < len(shirt)
    skin = len(shirt)+len(throat)
    return np.array([(row & (v >= skin)).sum(),
                     ((u >= len(shirt)) & (u < skin) & (v >= skin)).sum(),
                     (v < skin).sum()])


def _boundary(body):
    # No overlapping seam or reversed winding is permissible. One new
    # boundary is expected at the end of the turn-under, inside the shirt.
    p, tri = body['positions'], body['triangles']
    tri = tri[body['kind'][tri[:, 0]] == 1]
    unique, weld = np.unique(p, axis=0, return_inverse=True)
    ids = weld.ravel()[tri]
    e = np.column_stack((ids.ravel(), np.roll(ids, -1, axis=1).ravel()))
    e = e[unique[e, 1].min(1) > 1.495]
    if np.unique(e, axis=0).shape != e.shape:
        raise ValueError('Doubled directed edge')
    # Select edges by both end points so both incident faces count together.
    pair, count = np.unique(np.sort(e, axis=1), axis=0, return_counts=True)
    return unique[pair[count == 1]]


class CollarTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = '../ppl/kasper_cine.json'
        cls.head = KasperHead.portrait(KasperHead.decode(path, {'smileL': .16, 'smileR': .13}))
        cls.source = KasperCloth.refine(KasperStance.fit(KasperBody.decode(
            '../ppl/kasper.json', float(cls.head['cut'][0]))))
        for array in cls.source.values():
            array.flags.writeable = False
        cls.body = KasperCollar.fit(cls.head, cls.source)

    def test_contact(self):
        before = _contacts(self.head, self.source)
        after = _contacts(self.head, self.body)
        print('Head / shirt, head / lining, local self-intersections', before, '->', after)
        self.assertTrue(np.all(before[:2] > 200))
        self.assertFalse(after.any())
        p, x, shirt, throat, face = _surfaces(self.head, self.body)
        for a, b in [(x[face], p[shirt]), (x[face], p[throat]), (p[shirt], p[throat])]:
            distance = _clearance(a*1000, b*1000, 2.)
            print('Lower bound mm', round(distance, 6))
            self.assertGreater(distance, .5)

    def test_binding(self):
        p, f = self.body['positions'], self.body['triangles']
        rows = len(self.source['triangles'])
        self.assertLessEqual(len(f)-rows, 5000)
        np.testing.assert_array_equal(self.source['triangles'], f[:rows])
        # All original material, UV and weights remain intact.
        for field in ('uv', 'joints', 'weights', 'kind'):
            old = self.source[field]
            np.testing.assert_array_equal(old, self.body[field][:len(old)])
        self.assertTrue((self.body['weights'].sum(1) == 255).all())
        edge = _boundary(self.body)
        self.assertEqual(len(edge), len(_boundary(self.source)))
        self.assertEqual(len(edge), 160)
        active = f[p[f, 1].max(1) > 1.42]
        a, b, c = (p[active]*1000.).transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        length = np.linalg.norm(n, axis=1)
        self.assertGreater(length.min(), .25)
        align = (n*self.body['normals'][active].mean(axis=1)).sum(1)/length
        self.assertGreater(align.min(), .65)
        print('Neck min area mm2', round(length.min()/2., 5), 'alignment', round(align.min(), 4))
        tri = self.body['uv'][f[rows:]]
        u, v = (tri[:, 1:]-tri[:, :1]).transpose(1, 0, 2)
        self.assertGreater(abs(u[:, 0]*v[:, 1]-v[:, 0]*u[:, 1]).min(), 1.e-9)
        stable = self.source['positions'][:, 1] < 1.41
        for field in ('positions', 'normals'):
            old = self.source[field]
            np.testing.assert_array_equal(old[stable], self.body[field][:len(old)][stable])

    def test_reject_open_ring(self):
        rim = KasperCollar._neckline(self.source)
        tri = self.source['triangles']
        partial = tri[~np.isin(tri, rim[:2]).any(1)]
        with self.assertRaises(ValueError):
            KasperCollar.fit(self.head, dict(self.source, triangles=partial))


if __name__ == '__main__':
    unittest.main()
