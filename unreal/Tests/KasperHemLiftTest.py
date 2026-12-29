"""Exercise the Ramen-specific export on the real project mesh."""
from pathlib import Path
import unittest

import numpy as np

import KasperBake
from KasperLidScan import decode
from KasperSeatScan import _crossings


def seam(v, f):
    """Weld UV cuts and ensure only the hidden upper torso remains open."""
    p, first, weld = np.unique(v['p'], axis=0, return_index=True, return_inverse=True)
    weld = weld.ravel()
    colour = v['colors'][:, 0]
    skin = (colour >= 129) & (colour <= 135)
    fabric = colour == 230
    shared = np.intersect1d(weld[skin], weld[fabric])
    if len(shared) != 124:
        raise ValueError('Missing connection at the turned waistband')
    mask = np.isin(weld, shared)
    for key in ('weights', 'joints'):
        np.testing.assert_array_equal(v[key][mask], v[key][first[weld[mask]]])
    faces = weld[f[(skin | fabric)[f].all(1)]]
    edges = np.column_stack((faces.ravel(), np.roll(faces, -1, axis=1).ravel()))
    ids, inv, count = np.unique(np.sort(edges, axis=1), axis=0, return_inverse=True,
                                return_counts=True)
    directed = np.bincount(inv.ravel(), np.sign(edges[:, 1]-edges[:, 0]))
    if (count > 2).any() or (directed[count == 2] != 0.).any():
        raise ValueError('Non-manifold or reversed join')
    border = ids[count == 1]
    band = p[border, 1]
    if ((band.max(1) > .8) & (band.min(1) < 1.12)).any():
        raise ValueError('Open waist seam')
    return len(shared)


class HemLift(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw, _, _, _ = KasperBake.assemble(Path('../ppl'), False, ramen=True)
        cls.v, cls.f, _ = decode(raw)['Body']
        cls.p = cls.v['p'].astype(float)*1000.
        cls.abdomen = cls.v['uv'][:, 1]*1648. > 1136.

    def test_surface(self):
        v, f = self.v, self.f
        self.assertTrue(69000 < len(v) < 74000)
        self.assertEqual(len(np.unique(f)), len(v))
        self.assertTrue((v['weights'].sum(1) == 255).all())
        self.assertTrue((v['joints'] < 25).all())
        self.assertEqual(seam(v, f), 124)
        a, b, c = self.p[f].transpose(1, 0, 2)
        normal = np.cross(b-a, c-a)
        area = np.linalg.norm(normal, axis=1)
        self.assertGreater(area.min(), .01)
        self.assertGreater(np.einsum('ij,ikj->ik', normal/area[:, None], v['n'][f]).min(), 0.)
        self.assertEqual(len(_crossings(self.p, f)), 0)

    def test_charts(self):
        v, f = self.v, self.f
        uv = v['uv'].astype(float)*[2240., 1648.]
        a, b, c = uv[f].transpose(1, 0, 2)
        det = np.linalg.det(np.stack((b-a, c-a), axis=1))
        self.assertGreater(abs(det).min(), 1.e-6)
        patch = self.abdomen
        self.assertFalse((patch[f].any(1) & ~patch[f].all(1)).any())
        self.assertTrue((det[patch[f[:, 0]]] < 0.).all())
        np.testing.assert_array_equal(patch, np.isin(v['colors'][:, 0], np.arange(129, 136)))
        lo, hi = [uv[patch].min(0), uv[patch].max(0)]
        self.assertTrue((lo >= [15.99, 1152.]).all() and (hi <= [2224.01, 1632.]).all())
        left = np.flatnonzero(patch & (uv[:, 0] < 16.01))
        right = np.flatnonzero(patch & (uv[:, 0] > 2223.99))
        self.assertGreater(len(left), 40)
        for key in ('p', 'n', 'joints', 'weights'):
            np.testing.assert_array_equal(v[key][left], v[key][right])

    def test_navel_and_print(self):
        x, y, z = self.p.T
        dot = self.abdomen & (abs(y-1004.5) < 1.) & (abs(x+4.) < 1.5) & (z > 300.)
        flank = self.abdomen & (abs(y-1004.5) < 1.) & (abs(abs(x)-49.) < 3.) & (z > 300.)
        self.assertTrue(18. < z[flank].mean()-z[dot].mean() < 37.)
        cloth = self.v['colors'][:, 0]
        front = (abs(x) < 35.) & (z > 308.) & (cloth > 180) & (cloth < 230)
        self.assertTrue(1092. < y[front].min() < 1111.)
        # The cloth must actually cover the upper opening from outside.
        last = self.abdomen & (y > 1139.)
        self.assertGreater(last.sum(), 150)
        self.assertGreater(y[last].min()-y[front].min(), 30.)


if __name__ == '__main__':
    unittest.main()
