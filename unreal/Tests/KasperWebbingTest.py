"""Kasper's body atlas, woven detail and UV seam. Run from unreal/."""
import unittest

import numpy as np
from PIL import Image

import KasperSkin
import KasperWebbing as web
import KasperWristTest
from KasperContourTest import _sample


class Webbing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        KasperWristTest.WristTest.setUpClass()
        cls.body = KasperSkin.layout(KasperWristTest.WristTest.after)
        cls.source = []
        for suffix in ('c', 'n'):
            with Image.open('../ppl/kasper'+suffix+'.webp') as src:
                cls.source.append(src.convert('RGB').resize(KasperSkin.SIZE))
        cls.atlas = web.finish(cls.body, *cls.source)

    def test_free_space_and_repeatability(self):
        x0, y0, x1, y1 = web._BOX
        tri = self.body['uv'][self.body['triangles']]*KasperSkin.SIZE
        sep = np.maximum(tri.min(1)-(x1, y1), (x0, y0)-tri.max(1)).max(1)
        print('Webbing gutter to nearest triangle box px', round(sep.min(), 4))
        self.assertGreaterEqual(sep.min(), 8.)
        outside = np.ones(KasperSkin.SIZE[::-1], bool)
        outside[y0:y1, x0:x1] = False
        again = web.finish(self.body, *self.source)
        for src, dst, check in zip(self.source, self.atlas, again):
            self.assertEqual(dst.size, src.size)
            np.testing.assert_array_equal(np.asarray(dst)[outside], np.asarray(src)[outside])
            np.testing.assert_array_equal(np.asarray(dst), np.asarray(check))

    def test_stitches_and_weave(self):
        u, v = web._ORIGIN
        w, h = web._PIXELS
        rgb, n = [np.asarray(sheet)[v:v+h, u:u+w].astype(float) for sheet in self.atlas]
        n = n/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(n, axis=2), 1., atol=.007)
        self.assertGreater(n[:, :, 2].min(), .85)
        self.assertTrue((n[:, :, :2].std((0, 1)) > .065).all())
        np.testing.assert_allclose(rgb.mean((0, 1)), [44., 40., 47.], atol=1.)
        self.assertTrue(2. < rgb[:, :, 0].std() < 5.)

        def dominant(region):
            values = region[:, :, 0].mean(0)
            return np.argmax(abs(np.fft.rfft(values-values.mean())))

        self.assertEqual(dominant(rgb[25:-25]), 160)
        for side in (rgb, rgb[::-1]):
            self.assertEqual(dominant(side[:6]), 192)
            self.assertEqual(dominant(side[8:10]), 48)
            self.assertGreater(side[8:10].mean(), side[25:-25].mean()+2.)
        print('Webbing mean sRGB', rgb.mean((0, 1)).round(2),
              'normal XY RMS', np.sqrt((n[:, :, :2]**2).mean((0, 1))).round(4))

    def test_wrap(self):
        self.assertEqual((web.PERIOD_MM, web.WIDTH_MM), (168., 42.))
        width = np.linspace(0., 1., 181)
        a, b = [web.uv(np.full_like(width, t), width) for t in (0., 1.)]
        self.assertEqual(a.shape, (len(width), 2))
        np.testing.assert_allclose((b[0]-a[0])*KasperSkin.SIZE, [420., 0.], atol=.0002)
        np.testing.assert_allclose((a[-1]-a[0])*KasperSkin.SIZE, [0., 105.], atol=.0002)
        # Both full and reduced precision UV streams must keep the same
        # interpolated colour and normal at the seam through the first mips.
        worst = 0.
        for atlas in self.atlas:
            for level in (1, 2, 4):
                size = tuple(k//level for k in atlas.size)
                sheet = atlas if level == 1 else atlas.resize(size, Image.Resampling.BOX)
                for dtype in ('f2', 'f4'):
                    x, y = (_sample(sheet, uv.astype(dtype).astype(float)) for uv in (a, b))
                    worst = max(worst, np.abs(x-y).max())
        print('Webbing seam max bilinear byte difference', round(worst, 6))
        self.assertLess(worst, .01)

    def test_guards(self):
        for a, b in [([-.2], [0.]), ([0.], [1.1]), ([0.], [np.nan]), ([0.], [])]:
            with self.assertRaises(ValueError):
                web.uv(a, b)
        for xy in ((1900, 512), (1770, 512)):
            coords = self.body['uv'].copy()
            coords[self.body['triangles'][0]] = np.asarray(xy)/KasperSkin.SIZE
            with self.assertRaisesRegex(ValueError, 'overlaps'):
                web.finish(dict(self.body, uv=coords), *self.source)


if __name__ == '__main__':
    unittest.main()
