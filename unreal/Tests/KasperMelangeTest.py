"""Run from unreal/ with PYTHONPATH=Content/Python/Kasper and NumPy/Pillow."""
import unittest
import numpy as np
from PIL import Image

import KasperBake
import KasperBody
import KasperCloth
import KasperDrape
import KasperGather
import KasperHead
import KasperMelange as fabric
import KasperShirt
import KasperSkin
import KasperTrousers
from KasperContourTest import _sample


class Melange(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = body = KasperSkin.layout(KasperGather.fit(KasperBake.fit_clothes(body, head)))
        cls.shirt = KasperCloth._shirt(body)
        maps = []
        for key in ('c', 'n'):
            with Image.open('../ppl/kasper'+key+'.webp') as src:
                maps.append(src.convert('RGB'))
        cloth = KasperTrousers.twill(body, *KasperCloth.jersey(*maps))
        cls.old = KasperDrape.finish(body, *KasperShirt.finish(body, *cloth))
        cls.new = fabric.finish(body, *cls.old)
        cls.final = KasperSkin.finish(body, *cls.new)
        cls.xyz = fabric._charts(body)[1]

    def test_scope(self):
        self.assertEqual(int(self.shirt.sum()), 50932)
        other = self.body['uv'][~self.shirt]
        x0, y0, x1, y1 = fabric._BOX
        for old, new, final in zip(self.old, self.new, self.final):
            self.assertEqual((new.size, new.mode), (KasperSkin.SIZE, 'RGB'))
            before, after = np.asarray(old), np.asarray(new)
            changed = np.any(before != after, axis=2)
            self.assertFalse(changed[:, :x0].any() or changed[:, x1:].any() or changed[y1:].any())
            np.testing.assert_array_equal(_sample(old, other), _sample(new, other))
            np.testing.assert_array_equal(np.asarray(final)[y0:y1, x0:x1], after[y0:y1, x0:x1])
        tri = self.body['triangles']
        uv = self.body['uv'].copy()
        uv[tri[~self.shirt[tri[:, 0]]][0]] = [.3, .2]
        with self.assertRaisesRegex(ValueError, 'Foreign chart'):
            fabric.finish(dict(self.body, uv=uv), *self.old)

    def test_bindings(self):
        # The rolled crew neck and all hem returns share part of the main
        # chart. Check both sides of the cuts, not just coloured texel centres.
        tri = self.body['triangles']
        f = tri[self.shirt[tri[:, 0]]]
        for name, group in (('panels', f[:85616]), ('neck', f[85616:89456]),
                            ('turns', f[89456:])):
            uv = self.body['uv'][np.unique(group)]
            rgb = _sample(self.final[0], uv)
            print(name, len(rgb), 'max channel range', round(np.ptp(rgb, axis=1).max(), 2))
            self.assertLess(np.ptp(rgb, axis=1).max(), 12.)
            self.assertTrue(155. < rgb.mean() < 175.)
        sides = fabric._edges(self.body)
        self.assertEqual(len(sides), 2004)
        t = np.linspace(0., 1., 25)[:, None]
        samples = sides[:, :, :1]+t*(sides[:, :, 1:]-sides[:, :, :1])
        values = _sample(self.final[0], (samples/fabric.SIZE).reshape(-1, 2))
        a, b = values.reshape(-1, 2, len(t), 3).transpose(1, 0, 2, 3)
        diff = abs(a-b)
        print('Bilinear seam RGB error mean, max', round(diff.mean(), 3), round(diff.max(), 3))
        self.assertLess(diff.mean(), .35)
        self.assertLess(diff.max(), 6.)

    def test_grain(self):
        x0, y0, x1, y1 = fabric._BOX
        color, n = [np.asarray(m)[y0:y1, x0:x1].astype(float) for m in self.final]
        x, y, z = np.moveaxis(self.xyz, 2, 0)
        rgb = color[y > 0.]
        print('Heather sRGB mean', rgb.mean(0).round(2), 'std', rgb.std(0).round(2))
        np.testing.assert_allclose(rgb.mean(0), [167., 165., 164.], atol=2.)
        self.assertTrue(np.all((rgb.std(0) > 7.) & (rgb.std(0) < 15.)))
        n = n[y > 0.]/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=.007)
        # Preserve the authored underarm turn. The steepest texel on
        # the original relief has a tangent-space Z of about 0.757.
        base = np.asarray(self.old[1])[y0:y1, x0:x1][y > 0., 2]
        self.assertGreaterEqual(n[:, 2].min(), (base.min()-1.)/127.5-1.)
        self.assertGreater(np.percentile(n[:, 2], .1), .85)
        # Horizontal slubs should vary more slowly along each course than
        # across the next course. Check the front panel of the actual tee.
        chest = (abs(x) < 156.) & (y > 990.) & (y < 1300.) & (z > 150.)
        self.assertGreater(chest.sum(), 10000)
        delta = []
        for axis in (0, 1):
            mask = chest & np.roll(chest, 1, axis)
            delta.append(np.abs(color-np.roll(color, 1, axis))[mask].mean())
        print('Neighbouring texel difference V, U', np.round(delta, 3))
        self.assertGreater(delta[0], 1.25*delta[1])


if __name__ == '__main__':
    unittest.main()
