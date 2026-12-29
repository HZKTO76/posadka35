"""Measure the fold below Kasper's goatee on the final smiling portrait."""
import unittest
from unittest.mock import patch

import numpy as np

import KasperBake
import KasperChin
import KasperHead


def _section(head, x):
    """Cut the exterior triangles at fixed X and sample the frontmost Z (mm)."""
    tri = head['triangles']
    skin = tri[(head['source_uv'][tri, 1] <= .86).all(1)]
    p = head['positions'][skin].astype(float)*1000.
    p = p[(p[:, :, 0].min(1) <= x) & (p[:, :, 0].max(1) > x)]
    # Each triangle contributes a segment. Keep both intersections on
    # that triangle so that an overhang cannot create a false bridge.
    q = np.roll(p, 1, axis=1)
    cut = (p[:, :, 0] <= x) != (q[:, :, 0] <= x)
    a, b = p[cut], q[cut]
    t = (x-a[:, 0])/(b[:, 0]-a[:, 0])
    ends = (a+t[:, None]*(b-a)).reshape(-1, 2, 3)
    u, v = ends[:, 0], ends[:, 1]
    y = np.arange(1544., 1570.5, .5)
    z = []
    for level in y:
        hit = (u[:, 1] <= level) != (v[:, 1] <= level)
        a, b = u[hit], v[hit]
        fraction = (level-a[:, 1])/(b[:, 1]-a[:, 1])
        z.append(np.max(a[:, 2]+fraction*(b[:, 2]-a[:, 2])))
    return y, np.asarray(z)


def _metrics(head, x):
    y, z = _section(head, x)
    chord = np.interp(y, y[[0, -1]], z[[0, -1]])
    # Secants span 1 mm, compare directions 2 mm apart.
    slope = np.arctan((z[2:]-z[:-2])/(y[2:]-y[:-2]))
    turn = np.degrees(abs(slope[4:]-slope[:-4])).max()
    return (chord-z).max(), turn


class ChinTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperHead.decode('../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13))
        with patch.object(KasperChin, 'fit', lambda h: h):
            cls.before = KasperBake.portrait(head)
        cls.after = KasperBake.portrait(head)

    def test_profile(self):
        for x in (-25., 25.):
            a, b = [_metrics(head, x) for head in (self.before, self.after)]
            print(f'Chin X={x:+.0f} mm, depth {a[0]:.2f} -> {b[0]:.2f} mm, '
                  f'peak turn over 2 mm {a[1]:.2f} -> {b[1]:.2f} degrees')
            self.assertTrue(1. < b[0] < 3.)
            self.assertLess(b[0], .55*a[0])
            self.assertLess(b[1], 25.)
            self.assertLess(b[1], .25*a[1])

    def test_locality_and_seam(self):
        old, new = self.before, self.after
        for key in ('triangles', 'source_vertex', 'uv', 'source_uv', 'joints', 'weights'):
            np.testing.assert_array_equal(old[key], new[key])
        x, y, z = old['positions'].astype(float).T*1000.
        oral = old['source_uv'][:, 1] > .86
        fixed = oral | (abs(x) <= 3.) | (abs(x) >= 53.) | (z <= 126.) | (y < 1525.) | (y > 1594.)
        np.testing.assert_array_equal(old['positions'][:, 0], new['positions'][:, 0])
        for key in ('positions', 'ao'):
            np.testing.assert_array_equal(old[key][fixed], new[key][fixed])
        ids = new['source_vertex']
        _, first, weld = np.unique(ids, return_index=True, return_inverse=True)
        for key in ('positions', 'normals', 'ao'):
            np.testing.assert_array_equal(new[key], new[key][first[weld.ravel()]])
        delta = np.linalg.norm(old['positions']-new['positions'], axis=1)*1000.
        moved = delta > 0.
        self.assertTrue(np.any(moved & (np.bincount(ids)[ids] > 1)))
        self.assertLess(delta.max(), 9.)
        self.assertTrue((new['ao'] >= old['ao']).all())
        self.assertGreater(new['ao'][moved].min(), old['ao'][moved].min())

        # Recomputed normals can extend one quad beyond moved positions.
        tri = new['triangles']
        q = ids[tri.reshape(-1, 6)[:, [0, 1, 2, 5]]]
        dirty = np.zeros(len(first), bool)
        dirty[q[moved[first][q].any(1)]] = True
        keep = ~dirty[ids]
        np.testing.assert_array_equal(old['normals'][keep], new['normals'][keep])
        np.testing.assert_allclose(np.linalg.norm(new['normals'], axis=1), 1., atol=2.e-7)
        patch_faces = tri[moved[tri].any(1)]
        a, b, c = new['positions'][patch_faces].astype(float).transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        n /= np.linalg.norm(n, axis=1, keepdims=True)
        facing = (n[:, None]*new['normals'][patch_faces]).sum(2)
        self.assertGreater(facing.min(), .70)
        print(f'Chin moved {moved.sum()} vertices, maximum {delta.max():.3f} mm, '
              f'minimum corner cosine {facing.min():.3f}, '
              f'minimum AO {old["ao"][moved].min()} -> {new["ao"][moved].min()}')


if __name__ == '__main__':
    unittest.main()
