"""Standing hand regression on the real P35H skin and the original joint weights."""
import unittest

import numpy as np

import KasperBake
import KasperGather
import KasperHang
import KasperHangScan
import KasperSeat
from KasperStanceTest import crossings


class Hanging(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperBake.KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        cls.raw = KasperBake.KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        outfit = KasperBake.fit_clothes(cls.raw, head, standing=True)
        cls.body = KasperBake.KasperSkin.layout(KasperGather.fit(outfit))
        cls.body['colors'] = np.zeros((len(cls.body['positions']), 4), 'u1')
        for values in cls.body.values():
            values.flags.writeable = False
        cls.standing = KasperHang.fit(cls.body)
        cls.arm = (cls.body['kind'] == 0) & (cls.body['positions'][:, 1] < 1.15)
        f = cls.body['triangles']
        cls.faces = f[cls.arm[f].any(1)]

    def test_axes(self):
        p = self.standing['positions'].astype(float)*1000.
        for side in (-1, 1):
            a = KasperHangScan._side(self.raw, p, p[self.faces], side)
            self.assertLess(a['max_front_deg'], 12.)
            self.assertLess(a['wrist_deg'], 9.)
            self.assertTrue(all(22. < val < 45. for val in a['fingers_deg']))

    def test_mesh(self):
        b, new = self.body, self.standing
        p = new['positions']
        for key in b.keys()-{'positions', 'normals'}:
            np.testing.assert_array_equal(b[key], new[key])
        np.testing.assert_array_equal(b['positions'][~self.arm], p[~self.arm])
        _, first, weld = np.unique(b['positions'][self.arm], axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(p[self.arm], p[self.arm][first[weld.ravel()]])
        n = new['normals'][self.arm]
        np.testing.assert_array_equal(n, n[first[weld.ravel()]])
        self.assertEqual(len(crossings(dict(positions=p, triangles=self.faces))), 0)
        triangles = p[self.faces].astype(float)
        a, b, c = triangles.transpose(1, 0, 2)
        normals = np.cross(b-a, c-a)
        dots = np.einsum('ij,ikj->ik', normals, new['normals'][self.faces])
        self.assertGreater(dots.min(), 0.)

    def test_seated_payload(self):
        lap = KasperSeat.fit(self.body)
        old = KasperSeat.encode(self.body, lap, KasperBake.pack)
        new = KasperSeat.encode(self.body, lap, KasperBake.pack, standing=True)
        self.assertNotEqual(old[12:16], new[12:16])
        self.assertEqual(old[16:], new[16:])
        self.assertEqual(new, KasperSeat.encode(self.standing, lap, KasperBake.pack))


if __name__ == '__main__':
    unittest.main()
