"""Drape and cuff checks on the project mesh, from unreal/."""
import unittest

import numpy as np
from PIL import Image

import KasperBake
import KasperBody
import KasperCloth
import KasperCollar
import KasperDrape
import KasperHands
import KasperHem
import KasperRelax
import KasperShirt
import KasperShoes
import KasperStance
import KasperTrousers
import KasperWrist
from KasperStanceTest import crossings
from KasperSpecsTest import _clearance


class DrapeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.expressions('../ppl/kasper_cine.json')[0]
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        body = KasperCloth.refine(KasperStance.fit(body))
        body = KasperShoes.fit(KasperTrousers.fit(body))
        cls.old = KasperShirt.fit(KasperHands.fit(KasperRelax.fit(body)))
        for value in cls.old.values():
            value.flags.writeable = False
        cls.new = KasperDrape.fit(cls.old)
        cls.final = KasperWrist.fit(KasperHem.fit(KasperCollar.fit(head, cls.new)))

    def test_extent(self):
        p, q = self.old['positions'], self.new['positions']
        changed = (p != q).any(1)
        locked = ~KasperCloth._shirt(self.old) | (p[:, 1] >= 1.4) | (p[:, 1] < 1.2)
        for key in self.old:
            if key in ('positions', 'normals'):
                np.testing.assert_array_equal(self.old[key][locked], self.new[key][locked])
            else:
                np.testing.assert_array_equal(self.old[key], self.new[key])
        _, start, weld = np.unique(p, axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(q[start[weld.ravel()]], q)
        shift = np.linalg.norm(q-p, axis=1)*1000.
        print('Affected vertices', changed.sum(), 'max mm', shift.max())
        for side in [-1, 1]:
            for lo, hi in [(.05, .22), (.28, .37)]:
                ids = (side*p[:, 0] > lo) & (side*p[:, 0] < hi)
                self.assertGreater((shift[ids] > 1.).sum(), 50)
        self.assertLess(shift.max(), 4.)

    def test_surface(self):
        p, q = [b['positions'].astype('f8')*1000. for b in (self.old, self.new)]
        f = self.old['triangles']
        f = f[(p != q).any(1)[f].any(1)]
        def directions(v):
            a, b, c = v[f].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            size = np.linalg.norm(n, axis=1)
            return n/size[:, None], size
        n, orig = directions(p)
        m, area = directions(q)
        alignment = (m*self.new['normals'][f].mean(1)).sum(1)
        print('Area ratio', (area/orig).min(), (area/orig).max(),
              'cosines', (n*m).sum(1).min(), alignment.min())
        self.assertGreater((n*m).sum(1).min(), .90)
        self.assertGreater((area/orig).min(), .75)
        self.assertLess((area/orig).max(), 1.3)
        self.assertGreater(alignment.min(), .78)

    def test_contacts(self):
        body = self.final
        p = self.old['positions']
        changed = np.zeros(len(body['positions']), bool)
        changed[:len(p)] = (p != self.new['positions']).any(1)
        tri = body['triangles']
        xyz = body['positions'][tri]
        moved = xyz[changed[tri].any(1)]
        near = ((xyz.max(1) >= moved.min((0, 1))) & (xyz.min(1) <= moved.max((0, 1)))).all(1)
        self.assertEqual(len(crossings(dict(body, triangles=tri[near]))), 0)
        other = xyz[~KasperCloth._shirt(body)[tri[:, 0]]]
        gap = _clearance(moved.astype('f8')*1000., other.astype('f8')*1000., 8.)
        print('Moved', len(moved), 'triangles, clearance mm at least', gap)
        self.assertGreater(gap, .65)


    def test_finish(self):
        maps = [Image.new('RGB', (2240, 1136), c) for c in ((193, 59, 44), (128, 128, 255))]
        color, normal = KasperDrape.finish(self.final, *maps)
        tri = self.final['triangles']
        panels = tri[KasperCloth._shirt(self.final)[tri[:, 0]]][:85616]
        xyz = KasperCloth.chart_positions(self.final, panels, (418, 0, 1767, 583))*1000.
        for original, edited in zip(maps, (color, normal)):
            changed = (np.asarray(edited) != np.asarray(original)).any(2)
            self.assertFalse(changed[583:].any() or changed[:, :418].any() or changed[:, 1767:].any())
            self.assertFalse(changed[272:283, 468:1348].any())
            x, y, z = xyz[changed[:583, 418:1767]].T
            self.assertTrue((y < 1400).all() and (y > 1100).all())
            print('Detail texels', len(x), 'left, right, chest',
                  (x < -263).sum(), (x > 263).sum(), (abs(x) < 220).sum())
            self.assertGreater((x < -263).sum(), 1000)
            self.assertGreater((x > 263).sum(), 1000)
            self.assertGreater((abs(x) < 220).sum(), 1000)
        v = np.asarray(normal, dtype='f4')/127.5-1.
        self.assertGreater(v[:, :, 2].min(), .88)
        np.testing.assert_allclose(np.linalg.norm(v, axis=2), 1., atol=.007)


if __name__ == '__main__':
    unittest.main()
