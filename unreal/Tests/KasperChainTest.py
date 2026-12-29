"""Run from unreal/ with Content/Python/Kasper in PYTHONPATH. Units mm."""
import unittest

import numpy as np

import KasperBody
import KasperChain
import KasperCloth
import KasperEyes
import KasperHead
import KasperStance
from KasperSpecsTest import _bounds, _clearance


def _nearest(link, skin):
    """Upper bound on the gap from one link to skin or fabric. Project
    the actual metal vertices to the surfaces and their edges."""
    p = link[:, None]
    best = np.inf
    inside = np.ones((len(p), len(skin)), bool)
    a, b, c = skin.transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    dot = KasperChain._dot
    for i, j in ((a, b), (b, c), (c, a)):
        e = j-i
        inside &= dot(np.cross(e, p-i), n) >= 0.
        fraction = np.clip(dot(p-i, e)/dot(e, e), 0., 1.)
        diff = p-i-fraction[:, :, None]*e
        best = min(best, dot(diff, diff).min())
    plane = dot(p-a, n)**2/dot(n, n)
    return np.sqrt(min(best, plane[inside].min(initial=np.inf)))


def _threaded(loops):
    """The next centreline must cross the disk exactly once per pair."""
    mids = loops.mean(1)
    edges = np.roll(loops, -1, axis=1)-loops
    axis = np.cross(loops-mids[:, None], edges).sum(1)
    line = np.roll(loops, -1, axis=0)
    dot = KasperChain._dot
    height = dot(line-mids[:, None], axis[:, None])
    end = np.roll(height, -1, 1)
    i, j = np.where((height > 0) != (end > 0))
    ratio = height[i, j]/(height[i, j]-end[i, j])
    hit = line[i, j] + ratio[:, None]*np.roll(edges, -1, 0)[i, j]
    inside = (dot(np.cross(edges[i], hit[:, None]-loops[i]), axis[i, None]) > 0.).all(1)
    return np.bincount(i[inside], minlength=len(loops))


class ChainTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = '../ppl/kasper_cine.json'
        pose = {'smileL': .16, 'smileR': .13}
        cls.head = KasperHead.portrait(KasperHead.decode(path, pose))
        shut = KasperHead.portrait(KasperHead.decode(path, dict(pose, blinkL=1., blinkR=1.)))
        cls.closed = KasperEyes.close_lids(cls.head, shut)
        cls.body = KasperCloth.refine(KasperStance.fit(KasperBody.decode(
            '../ppl/kasper.json', float(cls.head['cut'][0]))))
        cls.mesh = KasperChain.build(cls.head, cls.body)
        cls.vertices = cls.mesh['positions'].astype('f8')*1000
        cls.tri = cls.mesh['triangles']
        cls.faces = cls.vertices[cls.tri]
        cls.links = cls.vertices.reshape(-1, 14, 6, 3)
        cls.rings = cls.faces.reshape(len(cls.links), -1, 3, 3)

    def test_mesh(self):
        m = self.mesh
        self.assertLessEqual(len(self.tri), 20000)
        self.assertEqual(len(self.tri), 2*len(self.vertices))
        self.assertEqual(len(self.links) % 2, 0)
        self.assertTrue((m['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((m['weights'] == [255, 0, 0, 0]).all())
        self.assertTrue((np.abs(m['uv']) <= 1).all())
        np.testing.assert_allclose(np.linalg.norm(m['normals'], axis=1), 1., atol=1.e-6)
        a, b, c = self.faces.transpose(1, 0, 2)
        area = np.cross(b-a, c-a)
        self.assertGreater(np.linalg.norm(area, axis=1).min(), .35)
        align = KasperChain._dot(KasperChain._unit(area), m['normals'][self.tri].mean(1))
        self.assertGreater(align.min(), .8)
        edges = np.stack((self.tri, np.roll(self.tri, 1, 1)), axis=-1).reshape(-1, 2)
        forward = edges[:, 0]*len(self.vertices)+edges[:, 1]
        reverse = edges[:, 1]*len(self.vertices)+edges[:, 0]
        self.assertEqual(len(np.unique(forward)), len(forward))
        np.testing.assert_array_equal(np.sort(forward), np.sort(reverse))
        print(len(self.links), 'links', len(self.vertices), 'vertices', len(self.tri), 'triangles')

    def test_links(self):
        loops = self.links.mean(2)
        np.testing.assert_array_equal(_threaded(loops), np.ones(len(loops)))
        self.assertTrue(1474 < loops[0, :, 1].mean() < 1478)
        centre, radius = _bounds(self.rings.reshape(len(loops), -1, 3))
        close = (np.abs(centre[:, None]-centre) <= radius[:, None]+radius+.5).all(2)
        x, y = np.where(np.triu(close, k=1))
        gap = min(_clearance(self.rings[i], self.rings[j], .5) for i, j in zip(x, y))
        self.assertGreater(gap, .05)
        print('interlocked pairs', len(loops), 'all ring clearances >= %.5f' % gap)

    def test_support(self):
        def surface(part):
            return part['positions'][part['triangles']].astype('f8')*1000

        opened, closed, body = map(surface, [self.head, self.closed, self.body])
        for weight in (0., .5, 1.):
            skin = opened+(closed-opened)*weight
            gap = _clearance(self.faces, skin, .8)
            self.assertGreater(gap, .05)
            print('blink', weight, 'skin clearance >= %.5f' % gap)
        gap = _clearance(self.faces, body, .8)
        self.assertGreater(gap, .05)
        # Cap the distance as well. A detached chain could pass collision tests.
        outer = np.vstack((opened, body))
        lo, hi = outer.min(1), outer.max(1)
        dist = []
        for link in self.links.reshape(len(self.links), -1, 3):
            near = (lo <= link.max(0)+2.).all(1) & (hi >= link.min(0)-2.).all(1)
            self.assertTrue(near.any())
            dist.append(_nearest(link, outer[near]))
        print('body clearance >= %.5f' % gap, 'support upper bound, median %.5f max %.5f' %
              (np.median(dist), max(dist)))
        self.assertLess(max(dist), 1.5)


if __name__ == '__main__':
    unittest.main()
