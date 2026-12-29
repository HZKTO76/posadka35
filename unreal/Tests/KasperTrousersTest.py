"""Check the two trouser charts, the unwrapped inner seam and belt clearance."""
import unittest
import numpy as np
from PIL import Image

from KasperBody import decode
from KasperCloth import _shirt, _weld, refine
from KasperSpecsTest import _clearance
from KasperStance import fit as stance
from KasperStanceTest import crossings
import KasperTrousers


class Trousers(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.before = refine(stance(decode('../ppl/kasper.json')))
        for arr in cls.before.values():
            arr.flags.writeable = False
        cls.after = KasperTrousers.fit(cls.before)
        cls.loops = cls.before['triangles']
        cls.pants = (cls.before['kind'] == 1) & ~_shirt(cls.before)

    def test_scope(self):
        a, b = self.before, self.after
        for k in a:
            self.assertEqual(a[k].dtype, b[k].dtype)
            if k not in ('positions', 'normals'):
                np.testing.assert_array_equal(a[k], b[k])
        active = self.pants & (a['positions'][:, 1] > .27) & (a['positions'][:, 1] < 1.)
        np.testing.assert_array_equal(a['positions'][~active], b['positions'][~active])
        # Both sides of every UV split must agree after spreading the legs.
        _, first, ids = np.unique(a['positions'], axis=0, return_inverse=True, return_index=True)
        np.testing.assert_array_equal(b['positions'][first[ids.ravel()]], b['positions'])
        np.testing.assert_allclose(np.linalg.norm(b['normals'], axis=1), 1., atol=2.e-7)

    def test_surface(self):
        b = self.after
        p = b['positions'].astype('f8')*1000.
        f = self.loops[self.pants[self.loops[:, 0]]]
        a, c, d = p[f].transpose(1, 0, 2)
        area = np.cross(c-a, d-a)
        self.assertGreater(np.linalg.norm(area, axis=1).min(), 1.)
        n = area/np.linalg.norm(area, axis=1, keepdims=True)
        self.assertTrue(((area*b['normals'][f].mean(axis=1)).sum(1) > 0).all())
        # Test dihedral angles after unwinding the original overlap. Normals
        # inside the old fold cannot serve as a reliable outside direction.
        f = _weld(p, b['kind'])[f]
        edges = np.sort(np.stack((f, np.roll(f, 1, axis=1)), axis=2).reshape(-1, 2), axis=1)
        order = np.lexsort(edges.T)
        same = (np.diff(edges[order], axis=0) == 0).all(axis=1)
        cosine = (n[order[:-1][same]//3]*n[order[1:][same]//3]).sum(1)
        self.assertGreater(cosine.min(), 0.)
        print('Trousers min adjacent cosine', cosine.min())

    def test_fit(self):
        shirt = _shirt(self.before)[self.loops[:, 0]]
        for body, expected in ((self.before, (230, 556)), (self.after, (0, 0))):
            p = body['positions']
            mask = ((body['kind'][self.loops[:, 0]] == 1)
                    & (p[self.loops, 1].min(1) < 1.06) & (p[self.loops, 1].max(1) > .16))
            pairs = crossings(dict(positions=p, triangles=self.loops[mask]))
            kinds = shirt[mask][pairs].sum(1)
            self.assertEqual((int((kinds == 0).sum()), int((kinds == 1).sum())), expected)
            print('Inseam and belt pairs', expected)
        p = self.after['positions'].astype('f8')*1000.
        hem = p[self.loops[shirt]]
        legs = p[self.loops[self.pants[self.loops[:, 0]]]]
        bound = _clearance(legs[legs[:, :, 1].max(1) > 840.], hem[hem[:, :, 1].min(1) < 1040.], 8.)
        print('Lower bound at belt / mm', bound)
        self.assertGreater(bound, 3.)

    def test_fabric(self):
        images = [Image.new('RGB', (2240, 1136), c) for c in ((34, 37, 40), (128, 128, 255))]
        result = KasperTrousers.twill(self.after, *images)
        for a, b in zip(images, result):
            changed = (np.asarray(a) != np.asarray(b)).any(2)
            self.assertGreater(changed.sum(), 140000)
            self.assertFalse(changed[:583].any())
            self.assertFalse(changed[:, :932].any())
            self.assertFalse(changed[:, 1628:].any())


if __name__ == '__main__':
    unittest.main()
