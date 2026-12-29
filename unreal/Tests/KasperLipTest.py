"""Check both fitted P35H lip surfaces without an engine. Distances in mm."""
import unittest

import numpy as np

import KasperBake
import KasperEyes
import KasperHead
import KasperLids
import KasperLip
import KasperStubble
from KasperGroomTest import hits
from KasperStanceTest import crossings


def _face_normals(tri):
    a, b, c = tri.transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    return n/np.linalg.norm(n, axis=1, keepdims=True)


def _samples(head):
    """Independent sagittal cuts through both lips, at 1/8 mm intervals.

    Intersect edges with each cutting plane, then compare upper and lower
    segment heights at both ends of their shared depth interval.
    """
    tri = head['positions'][head['triangles']].astype('f8')*1000.
    ny = _face_normals(tri)[:, 1]
    x, y, z = tri.mean(1).T
    band = (abs(ny) > .53) & (abs(y-1602.2) < 1.5) & (z > 143.)
    tri, ny = tri[band], ny[band]
    distances = []
    for x in np.arange(-20.5, 20.5, .125)+.0625:
        valid = (tri[:, :, 0].min(1) < x) & (tri[:, :, 0].max(1) >= x)
        left = tri[valid]
        right = np.roll(left, -1, axis=1)
        cross = (left[:, :, 0] < x) != (right[:, :, 0] < x)
        a, b = left[cross], right[cross]
        t = (x-a[:, 0])/(b[:, 0]-a[:, 0])
        points = (a+(b-a)*t[:, None]).reshape(-1, 2, 3)
        lines = points[np.arange(len(points))[:, None], np.argsort(points[:, :, 2], axis=1)]
        lower, upper = lines[ny[valid] > 0], lines[ny[valid] < 0]
        back = np.maximum(lower[:, None, 0, 2], upper[None, :, 0, 2])
        front = np.minimum(lower[:, None, 1, 2], upper[None, :, 1, 2])
        i, j = np.where(front > back)
        depth = np.stack((back[i, j], front[i, j]), axis=1)

        def height(line):
            r = line[:, 1]-line[:, 0]
            return line[:, :1, 1]+(depth-line[:, :1, 2])*(r[:, 1]/r[:, 2])[:, None]

        distances.append(np.min(height(upper[j])-height(lower[i])))
    return np.array(distances)


def _mouth_pairs(head, solid):
    """All face vs teeth or tongue pairs, retaining the original IDs."""
    item = head['solids'][solid]
    p, f = head['positions'], head['triangles']
    s, t = item['positions'], item['triangles']
    lo, hi = s.min(0), s.max(0)
    region = np.flatnonzero(((p[f].max(1) >= lo) & (p[f].min(1) <= hi)).all(1))
    tri = np.vstack((f[region], t+len(p)))
    i, j = crossings(dict(positions=np.vstack((p, s)), triangles=tri)).T
    mask = (i < len(region)) & (j >= len(region))
    return set(zip(region[i[mask]], j[mask]-len(region)))


class LipTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Reconstruct the two pre-contact poses independently of the final
        # expression pipeline, which may already contain other contact fits.
        path = '../ppl/kasper_cine.json'
        pose = {'smileL': .16, 'smileR': .13}
        head = KasperBake._contour(KasperHead.decode(path, pose))
        blink = KasperBake._contour(KasperHead.decode(path, dict(pose, blinkL=1., blinkR=1.)))
        cls.source = (KasperLids.fit(head), KasperLids.fit(KasperEyes.close_lids(head, blink)))
        for head in cls.source:
            for values in head.values():
                if isinstance(values, np.ndarray):
                    values.flags.writeable = False
        cls.fitted = tuple(map(KasperLip.fit, cls.source))

    def test_contacts(self):
        for old, new in zip(self.source, self.fitted):
            p, v, f = old['positions'], new['positions'], old['triangles']
            changed = (p != v).any(1)[f].any(1)
            count = []
            for xyz in (p, v):
                # Include every possible collision partner of any moving face.
                tri = xyz[f]
                lo, hi = tri[changed].min((0, 1)), tri[changed].max((0, 1))
                active = ((tri.min(1) <= hi) & (tri.max(1) >= lo)).all(1)
                count.append(len(crossings(dict(positions=xyz, triangles=f[active]))))
            print('Lip crossings', *count)
            self.assertEqual(count, [230, 0])
            for part in ('teeth', 'tongue'):
                before, after = (_mouth_pairs(g, part) for g in (old, new))
                print('Skin vs', part, 'pairs', len(before), '->', len(after))
                self.assertEqual(before, after)

    def test_seal(self):
        before = _samples(self.source[0])
        self.assertLess(before.min(), -.4)
        for pose in self.fitted:
            gap = _samples(pose)
            print(len(gap), 'lip cuts, min / median / max mm', np.percentile(gap, [0, 50, 100]))
            self.assertGreater(gap.min(), .01)
            self.assertLess(np.median(gap), .05)
            self.assertLess(gap.max(), .13)

    def test_scope(self):
        for old, new in zip(self.source, self.fitted):
            for key, src in old.items():
                if key not in ('positions', 'normals'):
                    self.assertIs(new[key], src)
                    continue
                self.assertEqual(new[key].shape, src.shape)
                self.assertEqual(new[key].dtype, src.dtype)
                self.assertTrue(np.isfinite(new[key]).all())
            p, v, f = old['positions'], new['positions'], old['triangles']
            np.testing.assert_array_equal(p[:, ::2], v[:, ::2])
            dy = (v[:, 1]-p[:, 1])*1000.
            self.assertLess(abs(dy).max(), .4)
            print('Vertical change mm', dy.min(), dy.max())
            xyz = p[dy != 0]*1000.
            self.assertTrue((abs(xyz[:, 0]) < 26.).all())
            self.assertTrue((abs(xyz[:, 1]-1602.25) < 2.5).all())
            self.assertTrue((xyz[:, 2] > 144.).all())
            n = new['normals']
            np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=2.e-7)
            active = f[(dy[f] != 0.).any(1)]
            a, b = (_face_normals(q[active].astype('f8')) for q in (p, v))
            self.assertGreater((a*b).sum(1).min(), .85)
            self.assertGreater((b*n[active].mean(1)).sum(1).min(), 0.)
        for key in ('positions', 'normals'):
            a, b = (g[key] for g in self.source)
            c, d = (g[key] for g in self.fitted)
            np.testing.assert_array_equal(b-a, d-c)

    def test_groom(self):
        old, new = self.source[0], self.fitted[0]
        a, b = (KasperBake.groom(g, 'beard') for g in (old, new))
        for key in a:
            np.testing.assert_array_equal(a[key], b[key])
        first, last = map(KasperStubble.build, (old, new))
        for key in first:
            np.testing.assert_array_equal(first[key], last[key])
        # Check both segments of every moustache hair past its 0.2 mm root.
        strips = b['positions'].astype('f8').reshape(-1, 3, 2, 3)
        x, y, _ = strips[:, 0].mean(1).T
        upper = (y > 1.585) & ((abs(x) > .020) | (y > 1.597))
        start = strips[:, 1]-strips[:, 0]
        strips[:, 0] += start*np.minimum(.95, .0002/np.linalg.norm(start, axis=2))[:, :, None]
        f = b['triangles'].reshape(-1, 4, 3)[upper]
        test = dict(positions=strips.reshape(-1, 3), strand_ids=b['strand_ids'][upper],
                    triangles=np.concatenate((f[:, :2], f), axis=1).reshape(-1, 3))
        for pose in self.fitted:
            count = hits(pose, test)
            print('Moustache guides', len(f), 'intersections', count.sum())
            self.assertFalse(count.any())


if __name__ == '__main__':
    unittest.main()
