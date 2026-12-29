"""Kasper moustache, soul patch and goatee on the final posed face. Units mm."""
import unittest

import numpy as np

import KasperBake
import KasperBeard
import KasperWhisker
import KasperGroom
import KasperHead
from KasperGroomTest import hits


def _strips(g):
    return g['positions'].astype('f8').reshape(-1, 3, 2, 3)*1000.


def _section(q, height):
    # Horizontal slice of each centreline, projected along the front axis.
    a, b = q[:, :-1], q[:, 1:]
    mask = (a[:, :, 1] > height) & (b[:, :, 1] <= height)
    u, v = a[mask], b[mask]
    t = (height-u[:, 1])/(v[:, 1]-u[:, 1])
    return u[:, 0]+t*(v[:, 0]-u[:, 0])


class BeardTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        decoded = KasperHead.decode('../ppl/kasper_cine.json', {'smileL': .16, 'smileR': .13})
        cls.head = KasperBake.portrait(decoded)
        cls.before = KasperGroom.build(cls.head, 'beard', refine=True)
        for arr in cls.before.values():
            arr.flags.writeable = False
        cls.after = KasperBake.groom(cls.head, 'beard')

    def test_guides(self):
        g = self.after
        repeat = KasperWhisker.fit(self.head, KasperBeard.fit(self.head, self.before))
        for key, old in self.before.items():
            self.assertEqual(g[key].shape, old.shape)
            self.assertEqual(g[key].dtype, old.dtype)
            self.assertTrue(np.isfinite(g[key]).all())
            np.testing.assert_array_equal(g[key], repeat[key])
            if key not in ('positions', 'normals', 'colors'):
                np.testing.assert_array_equal(g[key], old)
        ids = g['strand_ids']
        guide = self.head['hair']['beard']
        corners = self.head['triangles'][guide['triangle'][ids]]
        skin = self.head['positions'][corners].astype('f8')*1000.
        weights = guide['barycentric'][ids].astype('f8')
        roots = np.einsum('ij,ijk->ik', weights/weights.sum(1, keepdims=True), skin)
        p = _strips(g)
        error = np.linalg.norm(p[:, 0].mean(1)-roots, axis=1)
        print('Beard guides', len(ids), 'max root error mm', error.max())
        self.assertLess(error.max(), .0002)
        # The strip has to grow out of the face before it can curl.
        a, b, c = skin.transpose(1, 0, 2)
        outward = np.cross(b-a, c-a)
        self.assertTrue(np.all(((p[:, 1]-roots[:, None])*outward[:, None]).sum(2) > 0.))

    def test_surface(self):
        g = self.after
        p = _strips(g)
        width = np.linalg.norm(p[:, :, 1]-p[:, :, 0], axis=-1)
        self.assertTrue(np.all(np.diff(width, axis=1) < 0))
        tri = g['triangles']
        a, b, c = p.reshape(-1, 3)[tri].transpose(1, 0, 2)
        normal = np.cross(b-a, c-a)
        length = np.linalg.norm(normal, axis=1)
        self.assertGreater(length.min(), 2.e-5)
        np.testing.assert_allclose(np.linalg.norm(g['normals'], axis=1), 1., atol=2.e-7)
        facing = ((normal/length[:, None])[:, None]*g['normals'][tri]).sum(2)
        print('Min beard triangle area mm2', length.min()/2., 'normal alignment', facing.min())
        self.assertGreater(facing.min(), 0.)

    def test_contact(self):
        # hits() normally skips the rooted segment. Duplicate the first pair
        # for the skip and trim only the embedded 0.2 mm on both edges.
        g = self.after
        p = _strips(g)
        start = p[:, 1]-p[:, 0]
        p[:, 0] += start*np.minimum(.95, .20/np.linalg.norm(start, axis=2))[:, :, None]
        f = g['triangles'].reshape(-1, 4, 3)
        test = dict(g, positions=p.reshape(-1, 3)*.001,
                    triangles=np.concatenate((f[:, :2], f), axis=1).reshape(-1, 3))
        count = hits(self.head, test)
        print('Beard / face intersections past the root', count.sum())
        self.assertFalse(count.any())

    def test_outline(self):
        old, new = (_strips(g).mean(2) for g in (self.before, self.after))
        x, y, _ = old[:, 0].T
        lengths = [np.linalg.norm(np.diff(q, axis=1), axis=2).sum(1) for q in (old, new)]
        for name, select, ratio in (
                ('moustache', (y > 1604.) & (abs(x) < 27.), 1.10),
                ('goatee', (y < 1559.) & (abs(x) < 13.), 1.40)):
            a, b = (l[select] for l in lengths)
            print(name, 'median mm', np.median(a), '->', np.median(b))
            self.assertGreater(np.median(b), ratio*np.median(a))
            self.assertGreater(b.std(), a.std())
        self.assertLess(new[:, -1, 1].min(), old[:, -1, 1].min()-4.)
        under = (abs(x) < 24.) & (y < 1556.)
        # Broaden the outline without keeping the thick, downlit band
        # formed by roots projecting over each other in the neck fold.
        widths = [np.linalg.norm(np.diff(_strips(g)[under, 0], axis=1), axis=2).mean()
                  for g in (self.before, self.after)]
        self.assertLess(widths[1], .8*widths[0])
        print('Mean underside root width mm', *widths)

    def test_spread(self):
        old, new = (_strips(g).mean(2) for g in (self.before, self.after))
        baseline = np.ptp(self.head['eyes']['centers'][:, 0])*1000.
        # Trim isolated flyaways. The span should stay broad near the tips.
        for h in (1536., 1540., 1544.):
            section = _section(new, h)
            span = np.ptp(np.percentile(section, [1, 99]))
            print('At', h, 'mm, 98% span mm', round(span, 3), 'eye spacing mm', baseline)
            self.assertGreater(span, 1.15*baseline)
            self.assertLess(span, 1.65*baseline)
        centre = [np.sum(abs(_section(q, 1605.)) < 4.) for q in (old, new)]
        print('Moustache centre crossings at 1605 mm', *centre)
        self.assertGreater(centre[1], centre[0]+20)


if __name__ == '__main__':
    unittest.main()
