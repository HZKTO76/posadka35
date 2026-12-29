"""Check the final sleeve and waist turns. Run from unreal/, units in mm."""
import unittest

import numpy as np
from PIL import Image

import KasperBody
import KasperCloth
import KasperCollar
import KasperHands
import KasperHead
import KasperHem
import KasperRelax
import KasperShirt
import KasperShoes
import KasperStance
import KasperTrousers
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class HemTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperHead.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', {'smileL': .16, 'smileR': .13}))
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        body = KasperCloth.refine(KasperStance.fit(body))
        body = KasperShoes.fit(KasperTrousers.fit(body))
        body = KasperShirt.fit(KasperHands.fit(KasperRelax.fit(body)))
        cls.source = KasperCollar.fit(head, body)
        for values in cls.source.values():
            values.flags.writeable = False
        cls.fitted = KasperHem.fit(cls.source)
        p, q = cls.source['positions'], cls.fitted['positions']
        moved = np.r_[(p != q[:len(p)]).any(1), np.ones(len(q)-len(p), bool)]
        cls.changed = moved[cls.fitted['triangles']].any(1)

    def test_scope(self):
        old, new = self.source, self.fitted
        p = old['positions']
        self.assertLessEqual(len(new['triangles'])-len(old['triangles']), 8000)
        self.assertTrue(KasperCloth._shirt(new)[len(p):].all())
        fixed = ~KasperCloth._shirt(old) | (p[:, 1] > 1.32)
        for name, src in old.items():
            dst = new[name]
            self.assertEqual(src.dtype, dst.dtype)
            self.assertTrue(np.isfinite(dst).all())
            if name not in ('positions', 'normals'):
                np.testing.assert_array_equal(src, dst[:len(src)])
            else:
                np.testing.assert_array_equal(src[fixed], dst[:len(src)][fixed])
        self.assertTrue((new['weights'].sum(1) == 255).all())
        np.testing.assert_allclose(np.linalg.norm(new['normals'], axis=1), 1., atol=2.e-7)
        # Original UV splits must remain welded along the raised cuffs.
        _, idx, weld = np.unique(p, axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(new['positions'][:len(p)], new['positions'][idx[weld.ravel()]])

    def test_topology(self):
        body = self.fitted
        f = body['triangles']
        p = body['positions'].astype('f8')*1000.
        # Exactly three boundaries below the collar, all on the inner return.
        openings = KasperHem._openings(body)
        self.assertEqual(sorted(map(len, openings)), [152, 156, 288])
        self.assertGreaterEqual(np.concatenate(openings).min(), len(self.source['positions']))
        ids = KasperCloth._weld(p, body['kind'])[f[KasperCloth._shirt(body)[f[:, 0]]]]
        e = np.column_stack((ids.ravel(), np.roll(ids, -1, axis=1).ravel()))
        self.assertEqual(len(e), len(np.unique(e, axis=0)))
        a, b, c = p[f[self.changed]].transpose(1, 0, 2)
        area = np.cross(b-a, c-a)
        length = np.linalg.norm(area, axis=1)
        normal = body['normals'][f[self.changed]].mean(1)
        cosine = (area*normal).sum(1)/length
        print('Hem min area mm2', length.min()*.5, 'normal alignment', cosine.min())
        self.assertGreater(length.min()*.5, .15)
        self.assertGreater(cosine.min(), .60)

    def test_contacts(self):
        body = self.fitted
        p, f = body['positions'].astype('f8')*1000., body['triangles']
        shirt = KasperCloth._shirt(body)[f[:, 0]]
        regions = (('negative X', p[f, 0].max(1) < -230., .65),
                   ('positive X', p[f, 0].min(1) > 230., .65),
                   ('waist', p[f, 1].max(1) < 1000., 2.))
        total = 0
        for label, zone, minimum in regions:
            affected = f[zone & self.changed]
            total += len(affected)
            lo, hi = p[affected].min((0, 1)), p[affected].max((0, 1))
            nearby = ((p[f].min(1) <= hi) & (p[f].max(1) >= lo)).all(1)
            pairs = crossings(dict(positions=body['positions'], triangles=f[nearby]))
            self.assertFalse(self.changed[nearby][pairs].any())
            gap = _clearance(p[affected], p[f[~shirt]], 8.)
            print('Hem', label, len(affected), 'faces, lower bound mm', gap)
            self.assertGreater(gap, minimum)
        self.assertEqual(total, self.changed.sum())

    def test_atlas(self):
        body = self.fitted
        f = body['triangles'][len(self.source['triangles']):]
        a, b, c = body['uv'][f].transpose(1, 0, 2)
        u, v = b-a, c-a
        self.assertGreater((u[:, 0]*v[:, 1]-u[:, 1]*v[:, 0]).min(), 1.e-9)
        images = [Image.new('RGB', (2240, 1136), c) for c in ((34, 37, 40), (128, 128, 255))]
        for src, dst in zip(images, KasperTrousers.twill(body, *images)):
            changed = (np.asarray(src) != np.asarray(dst)).any(2)
            self.assertFalse(changed[:583].any())
            self.assertGreater(changed.sum(), 140000)


if __name__ == '__main__':
    unittest.main()
