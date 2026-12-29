"""Continuity across the arm/hand split in the actual P35H UV charts."""
import unittest
import numpy as np
from PIL import Image

import KasperSkin as skin
import KasperWristTest


def _seam(mesh, color, hand):
    p = mesh['positions']
    mask = skin._arm(mesh)
    _, weld = np.unique(p, axis=0, return_inverse=True)
    weld = weld.ravel()
    ids = np.intersect1d(weld[mask & hand], weld[mask & ~hand])
    rgb = np.asarray(color).astype(float)
    def sample(uv):
        xy = uv*color.size-.5
        i, j = xy.astype(int).T
        u, v = (xy-xy.astype(int)).T[:, :, None]
        return ((1-v)*((1-u)*rgb[j, i]+u*rgb[j, i+1])
                +v*((1-u)*rgb[j+1, i]+u*rgb[j+1, i+1]))
    return np.array([np.ptp(sample(mesh['uv'][weld == k]), axis=0).max() for k in ids])


class SkinTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        KasperWristTest.WristTest.setUpClass()
        cls.before = KasperWristTest.WristTest.after
        cls.after = skin.layout(cls.before)
        cls.maps = []
        for key in ('c', 'n'):
            with Image.open('../ppl/kasper'+key+'.webp') as src:
                cls.maps.append(src.convert('RGB').resize(skin.SIZE))
        cls.baked = skin.finish(cls.after, *cls.maps)

    def test_seam(self):
        old = _seam(self.before, self.maps[0], self.before['uv'][:, 0] > .65)
        new = _seam(self.after, self.baked[0], self.after['uv'][:, 0] < .185)
        self.assertEqual((len(old), len(new)), (40, 40))
        print('Wrist RGB max per point, mean / worst', old.mean(), old.max(), '->', new.mean(), new.max())
        self.assertLess(new.mean(), .15*old.mean())
        self.assertLess(new.max(), 4.)

    def test_atlas(self):
        arm = skin._arm(self.before)
        for key, value in self.before.items():
            if key != 'uv':
                np.testing.assert_array_equal(value, self.after[key])
        old, new = (m['uv']*skin.SIZE for m in (self.before, self.after))
        np.testing.assert_array_equal(old[~arm], new[~arm])
        coverage = np.zeros(skin.SIZE[::-1], bool)
        for sign, hand, origin, rect, scale in skin.CHARTS:
            left, top, right, bottom = rect
            patch = coverage[top:bottom, left:right]
            self.assertFalse(patch.any())
            patch[:] = True
            ids = arm & (sign*self.after['positions'][:, 0] > 0) & ((old[:, 0] > 1500) == hand)
            np.testing.assert_allclose(new[ids], (old[ids]-origin)*scale+(left, top)+skin.PAD,
                                       rtol=0, atol=.0001)
        for src, dst in zip(self.maps, self.baked):
            np.testing.assert_array_equal(np.asarray(src)[~coverage], np.asarray(dst)[~coverage])
            self.assertEqual(src.size, dst.size)
        self.assertGreater(np.sum(np.any(np.asarray(self.maps[0]) != np.asarray(self.baked[0]), axis=2)), 300000)

    def test_overlap_guard(self):
        uv = self.before['uv'].copy()
        uv[np.flatnonzero(~skin._arm(self.before))[0]] = [.05, .16]
        with self.assertRaises(ValueError):
            skin.layout(dict(self.before, uv=uv))


if __name__ == '__main__':
    unittest.main()
