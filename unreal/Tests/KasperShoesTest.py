"""Check both shoe openings, hems and sock tubes in the posed, refined body.
From unreal/ run PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperShoesTest.py.
"""
import unittest
import numpy as np

import KasperBody
import KasperCloth
import KasperShoes
import KasperStance
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class ShoesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = KasperBody.decode('../ppl/kasper.json')
        cls.before = KasperCloth.refine(KasperStance.fit(source))
        for v in cls.before.values():
            v.flags.writeable = False
        cls.after = KasperShoes.fit(cls.before)
        tri, p = cls.before['triangles'], cls.before['positions']
        cls.local = tri[p[tri, 1].min(1) < .4]
        k = cls.before['kind']
        u, v = cls.before['uv'].T
        cls.socks = (k == 2) & (u > .950) & (v > .359)
        cls.shoes = (k == 2) & ~cls.socks

    def test_boundaries(self):
        a, b = self.before, self.after
        p, q = a['positions'], b['positions']
        for key in a:
            self.assertEqual(a[key].dtype, b[key].dtype)
            if key not in ('positions', 'normals'):
                np.testing.assert_array_equal(a[key], b[key])
        for key in ('positions', 'normals'):
            fixed = (p[:, 1] > .25) | self.shoes
            np.testing.assert_array_equal(a[key][fixed], b[key][fixed])
        # Changing a UV split must not open one side of a surface seam.
        _, first, weld = np.unique(p, axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(q[first[weld.ravel()]], q)
        self.assertLess(np.linalg.norm(q-p, axis=1).max(), .020)
        self.assertTrue((np.sum(a['normals']*b['normals'], axis=1) > .96).all())
        np.testing.assert_allclose(np.linalg.norm(b['normals'], axis=1), 1., atol=2.e-7)

    def test_no_flip(self):
        def area(body):
            a, b, c = body['positions'][self.local].astype('f8').transpose(1, 0, 2)
            return np.cross(b-a, c-a)
        original, fitted = area(self.before), area(self.after)
        self.assertTrue((np.sum(original*fitted, axis=1) > 0.).all())
        ratio = np.linalg.norm(fitted, axis=1)/np.linalg.norm(original, axis=1)
        self.assertGreater(ratio.min(), .70)
        self.assertLess(ratio.max(), 1.10)
        n = self.after['normals'][self.local].mean(1)
        self.assertTrue((np.sum(n*fitted, axis=1) > 0.).all())

    def test_crossings(self):
        before, after = [crossings(dict(positions=b['positions'], triangles=self.local))
                         for b in (self.before, self.after)]
        sock = self.socks[self.local[:, 0]]
        shoes = self.shoes[self.local[:, 0]]
        self.assertEqual(int(sock[before].sum()), 90)
        self.assertTrue((shoes[before].sum(1) == 1).all())
        self.assertEqual(len(before), 230)
        self.assertEqual(len(after), 0)
        print('Kasper lower legs, crossing triangle pairs', len(before), '->', len(after))

    def test_separation(self):
        p = self.after['positions'].astype('f8')*1000.
        for side in (-1, 1):
            groups = []
            for mask in (self.shoes, self.socks, self.after['kind'] == 1):
                tri = self.local[(mask & (side*p[:, 0] > 0))[self.local].all(1)]
                self.assertTrue(len(tri) > 200)
                groups.append(p[tri])
            shoe, sock, hem = groups
            gaps = [_clearance(a, b, 8.) for a, b in ((shoe, hem), (shoe, sock), (sock, hem))]
            self.assertGreater(min(gaps), .9)
            print('Kasper foot', side, 'SAT mm, shoe-hem, shoe-sock, sock-hem', np.round(gaps, 4))


if __name__ == '__main__':
    unittest.main()
