"""Kasper's draped jersey. Run from unreal/ with the project data restored."""
import unittest
import numpy as np
from PIL import Image

import KasperBody
import KasperCloth
import KasperRelax
import KasperShirt
import KasperStance
import KasperTrousers


class JerseyTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        body = KasperBody.decode('../ppl/kasper.json')
        body = KasperCloth.refine(KasperStance.fit(body))
        cls.source = KasperRelax.fit(KasperTrousers.fit(body))
        for field in cls.source.values():
            field.flags.writeable = False
        cls.body = KasperShirt.fit(cls.source)

    def test_openings_and_drape(self):
        src, dst = self.source, self.body
        old, new = (b['positions'] for b in (src, dst))
        shirt = KasperCloth._shirt(src)
        for key in src:
            if key not in ('positions', 'normals'):
                np.testing.assert_array_equal(src[key], dst[key])
        np.testing.assert_array_equal(old[~shirt], new[~shirt])
        _, start, weld = np.unique(old, axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(new[start[weld.ravel()]], new)
        x, y, z = old.T
        self.assertTrue(np.all(old[shirt & (abs(x) < .14) & (y > 1.41)] ==
                               new[shirt & (abs(x) < .14) & (y > 1.41)]))
        self.assertLess(np.linalg.norm(new-old, axis=1).max(), .06)
        self.assertGreater(new[shirt, 2].max()-z[shirt].max(), .02)
        print('Shirt projection in mm', z[shirt].max()*1000, '->', new[shirt, 2].max()*1000)

    def test_normals(self):
        old, new = (b['positions'].astype('f8')*1000. for b in (self.source, self.body))
        tri = self.body['triangles']
        tri = tri[np.any(old != new, axis=1)[tri].any(1)]
        def face(points):
            a, b, c = points[tri].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            size = np.linalg.norm(n, axis=1)
            return n/size[:, None], size
        before, area = face(old)
        after, changed = face(new)
        self.assertGreater((before*after).sum(1).min(), .5)
        self.assertGreater((changed/area).min(), .52)
        self.assertLess((changed/area).max(), 2.1)
        self.assertGreater((after*self.body['normals'][tri].mean(1)).sum(1).min(), .72)
        self.assertGreater(changed.min(), .8)

    def test_weave(self):
        maps = [Image.new('RGB', (2240, 1136), c) for c in ((193, 59, 44), (128, 128, 255))]
        color, normal = KasperShirt.finish(self.body, *maps)
        for original, edited in zip(maps, (color, normal)):
            changed = (np.asarray(edited) != np.asarray(original)).any(2)
            self.assertFalse(changed[578:].any() or changed[:, :423].any() or changed[:, 1760:].any())
            self.assertGreater(changed.sum(), 20000)
        v = np.asarray(normal)/127.5-1.
        self.assertGreater(v[:, :, 2].min(), .88)
        np.testing.assert_allclose(np.linalg.norm(v, axis=2), 1., atol=.007)

    def test_invalid_uv(self):
        tri = self.body['triangles']
        f = tri[KasperCloth._shirt(self.body)[tri[:, 0]]][:2]
        with self.assertRaises(ValueError):
            KasperCloth.chart_positions(self.body, f, (0, 0, 8, 8))
        bad = dict(self.body, uv=np.full_like(self.body['uv'], .5))
        with self.assertRaises(ValueError):
            KasperCloth.chart_positions(bad, f, (1100, 460, 1270, 592))


if __name__ == '__main__':
    unittest.main()
