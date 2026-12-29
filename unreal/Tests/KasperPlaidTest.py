"""Run from unreal/ with PYTHONPATH=Content/Python/Kasper and NumPy/Pillow."""
import unittest

import numpy as np
from PIL import Image

import KasperBake
import KasperBody
import KasperCloth
import KasperGather
import KasperHead
import KasperPlaid as plaid
import KasperSkin
import KasperTrousers
from KasperContourTest import _sample


class Plaid(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = body = KasperSkin.layout(KasperGather.fit(KasperBake.fit_clothes(body, head)))
        cls.pants = (body['kind'] == 1) & (body['uv'][:, 1] >= .515)
        tri = body['triangles']
        faces = tri[cls.pants[tri[:, 0]]]
        cls.seams = plaid._seams(body, faces)
        cls.xyz = KasperCloth.chart_positions(body, faces, plaid._BOX)*1000.
        cls.live = cls.xyz[:, :, 1] > 0.
        maps = []
        for key in ('c', 'n'):
            with Image.open('../ppl/kasper'+key+'.webp') as src:
                maps.append(src.convert('RGB'))
        cloth = KasperTrousers.twill(body, *KasperCloth.jersey(*maps))
        cls.old = KasperSkin.finish(body, *cloth)
        cls.new = plaid.finish(body, *cls.old)

    def test_scope_and_repeatability(self):
        self.assertEqual(self.pants.sum(), 3668)
        x0, y0, x1, y1 = plaid._BOX
        other = self.body['uv'][~self.pants]
        again = plaid.finish(self.body, *self.old)
        for src, dst, repeat in zip(self.old, self.new, again):
            self.assertEqual((dst.size, dst.mode), (KasperSkin.SIZE, 'RGB'))
            np.testing.assert_array_equal(np.asarray(dst), np.asarray(repeat))
            changed = np.any(np.asarray(src) != np.asarray(dst), axis=2)
            self.assertGreater(changed[y0:y1, x0:x1][self.live].mean(), .9)
            changed[y0:y1, x0:x1] = False
            self.assertFalse(changed.any())
            np.testing.assert_array_equal(_sample(src, other), _sample(dst, other))

    def test_foreign_chart(self):
        tri = self.body['triangles']
        uv = self.body['uv'].copy()
        uv[tri[self.body['kind'][tri[:, 0]] != 1][0]] = [.48, .63]
        with self.assertRaisesRegex(ValueError, 'Foreign chart'):
            plaid.finish(dict(self.body, uv=uv), *self.old)
        with self.assertRaisesRegex(ValueError, 'atlas'):
            plaid.finish(self.body, self.old[0], self.old[1].crop(plaid._BOX))

    def test_stitched_cut(self):
        self.assertEqual(len(self.seams), 122)
        # Sample more densely than the actual seam fit.
        t = np.linspace(0., 1., 83)[:, None]
        pts = self.seams[:, :, :1]+t*(self.seams[:, :, 1:]-self.seams[:, :, :1])
        rgb = _sample(self.new[0], (pts/KasperSkin.SIZE).reshape(-1, 2))
        a, b = rgb.reshape(-1, 2, len(t), 3).transpose(1, 0, 2, 3)
        diff = abs(a-b)
        print('Bilinear seam RGB mean, max', round(diff.mean(), 3), round(diff.max(), 3))
        self.assertLess(diff.mean(), .5)
        self.assertLess(diff.max(), 6.)

    def test_front_pitch_and_colour(self):
        x, y, z = self.xyz[self.live].T
        row, col = np.nonzero(self.live)
        s, t = plaid._grain(self.seams, col, row, self.xyz[self.live])
        thigh = (z > 80.) & (y > 550.) & (y < 840.) & (abs(x) > 46.) & (abs(x) < 189.)
        for axis, cycles in enumerate((t, s)):
            phase = np.zeros(self.live.shape)
            phase[self.live] = cycles
            span = np.linalg.norm(np.gradient(self.xyz, axis=axis), axis=2)
            pitch = span/np.maximum(.001, abs(np.gradient(phase, axis=axis)))
            mm = [np.median(pitch[self.live][thigh & (side*x > 0.)]) for side in (-1, 1)]
            print('VU'[axis], 'front pitch per leg, mm', np.round(mm, 2))
            self.assertTrue(all(70. < p < 90. for p in mm))
            self.assertLess(abs(mm[0]-mm[1]), 5.)
        rgb = np.asarray(self.new[0].crop(plaid._BOX))[self.live].astype(float)
        u, v = abs((s+.5) % 1.-.5), abs((t+.5) % 1.-.5)
        light = rgb[(abs(u-.32) < .05) & (abs(v-.32) < .05)].mean(0)
        dark = rgb[(u < .09) & (v < .09)].mean(0)
        stripe = rgb[(abs(u-.44) < .02) & (abs(v-.32) < .05)].mean(0)
        self.assertTrue(np.all(light-dark > 100.))
        self.assertTrue(light[0] > light[1] > light[2])
        self.assertGreater(stripe[0]-stripe[1], 20.)

    def test_relief(self):
        normals = np.asarray(self.new[1].crop(plaid._BOX))[self.live]/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=.007)
        self.assertGreater(normals[:, 2].min(), .75)


if __name__ == '__main__':
    unittest.main()
