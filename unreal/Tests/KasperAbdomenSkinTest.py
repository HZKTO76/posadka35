"""Kasper Ramen raised-hem skin. Run from unreal/ with PYTHONPATH=Content/Python/Kasper."""
import unittest
import numpy as np
from PIL import Image

import KasperAbdomenSkin as skin
import KasperSkin
import KasperSkinTest


class AbdomenSkin(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        KasperSkinTest.SkinTest.setUpClass()
        cls.body = KasperSkinTest.SkinTest.after
        cls.maps = KasperSkinTest.SkinTest.baked
        cls.src = tuple(m.copy() for m in cls.maps)
        cls.result = skin.extend(*cls.maps)
        cls.rgb, cls.n = [np.array(m.crop((16, 1152, 2224, 1632)), dtype='f4') for m in cls.result]
        # Independent inverse of the raised-hem mesh's UV mapping.
        cls.x = 315.*(np.pi*((np.arange(2208)[None, :]+16.5)-1120.)/1104.+.0127)
        cls.y = 1190.-(np.arange(480)[:, None]+.5)*375./480.-1004.5

    def test_atlas_and_repeatability(self):
        again = skin.extend(*self.maps)
        for old, src, new, same in zip(self.src, self.maps, self.result, again):
            self.assertEqual((new.size, new.mode), ((2240, 1648), 'RGB'))
            self.assertEqual(src.tobytes(), old.tobytes())
            self.assertEqual(new.crop((0, 0, 2240, 1136)).tobytes(), old.tobytes())
            self.assertEqual(new.tobytes(), same.tobytes())

    def test_padding_and_rear_cut(self):
        for m in self.result:
            data = np.array(m)[1136:]
            self.assertTrue(np.all(data[:16] == data[16]))
            self.assertTrue(np.all(data[-16:] == data[-17]))
            np.testing.assert_array_equal(data[:, :16], data[:, -32:-16])
            np.testing.assert_array_equal(data[:, -16:], data[:, 16:32])
            # The two UV cuts have identical bilinear support through LOD 4.
            for scale in (1, 2, 4, 8, 16):
                w = data.shape[1]//scale
                mips = data.reshape(-1, scale, w, scale, 3).mean((1, 3))
                i = 16//scale
                np.testing.assert_array_equal(mips[:, i-1:i+1], mips[:, -i-1:w-i+1])
            live = data[16:-16, 16:-16].astype('f4')
            edge = np.abs(live[:, 0]-live[:, -1]).mean()
            interior = np.abs(np.diff(live, axis=1)).mean()
            print(m.mode, 'rear cut / adjacent mean', np.round([edge, interior], 3))
            self.assertLess(edge, 1.25*interior)

    def test_forearm_tone(self):
        uv = self.body['uv']*KasperSkin.SIZE
        arm = KasperSkin._arm(self.body) & (uv[:, 0] > 410.)
        i, j = uv[arm].astype(int).T
        reference = np.median(np.asarray(self.src[0])[j, i], axis=0)
        front = self.rgb[(abs(self.x) < 270.) & (abs(self.y) < 108.)]
        tone = front.mean(0)
        print('Arm median / abdomen mean sRGB', reference, tone.round(2))
        self.assertTrue(np.all(abs(tone-reference) < 12.))
        self.assertTrue(np.all((front.std(0) > 2.) & (front.std(0) < 8.)))

    def test_pigment_and_navel(self):
        x, y = self.x, self.y
        shade = self.rgb[:, :, 0]
        centre = self.rgb[(abs(x) < 7.) & (abs(y) < 3.)].mean(0)
        rim = self.rgb[(abs(x) > 21.) & (abs(x) < 37.) & (abs(y) < 8.)].mean(0)
        self.assertTrue(np.all(centre+12. < rim))
        self.assertGreater(centre[0]-centre[1], rim[0]-rim[1]+6.)
        # Filtered terminal hairs are concentrated below the navel. Sparse
        # marks on either side should still be visible near the lower edge.
        track = (y < -18.) & (y > -108.)
        middle = shade[track & (abs(x) < 30.)]
        sides = shade[track & (abs(x) > 100.) & (abs(x) < 200.)]
        self.assertGreater((middle < 196.).mean(), .04)
        self.assertLess((sides < 196.).mean(), .01)
        for u, v in ((-194., 22.), (241., -29.)):
            self.assertLess(shade[(abs(x-u) < 3.) & (abs(y-v) < 3.)].min(), 194.)

    def test_normal_orientation_and_relief(self):
        n = self.n/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(n, axis=2), 1., atol=.005)
        self.assertGreater(n[:, :, 2].min(), .98)
        # The horizontal flank creases vary more in V than in U.
        flank = n[(abs(self.x) > 285.) & (abs(self.x) < 375.) & (abs(self.y) < 110.)]
        self.assertGreater(flank[:, 1].std(), 1.7*flank[:, 0].std())
        # A height ramp going right and down must tilt towards -U, +V.
        y, x = np.mgrid[:16, :12]
        normal = skin._normal(.07*x+.05*y)[1:-1, 1:-1]
        self.assertTrue((normal[:, :, 0] < 127.).all())
        self.assertTrue((normal[:, :, 1] > 128.).all())

    def test_reject_wrong_inputs(self):
        color, normal = self.maps
        for pair in ((color, Image.new('L', normal.size)), (self.result[0], normal)):
            with self.assertRaisesRegex(ValueError, 'atlas'):
                skin.extend(*pair)


if __name__ == '__main__':
    unittest.main()
