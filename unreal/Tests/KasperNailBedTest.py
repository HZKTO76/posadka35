"""Run from unreal/ with PYTHONPATH=Content/Python/Kasper and NumPy/Pillow."""
import unittest

import numpy as np

import KasperNailBed as nails
import KasperSkin
import KasperSkinTest
from KasperContourTest import _sample


class NailBed(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        KasperSkinTest.SkinTest.setUpClass()
        cls.body = KasperSkinTest.SkinTest.after
        cls.uv = cls.body['uv']*KasperSkin.SIZE
        cls.hands = KasperSkin._arm(cls.body) & (cls.uv[:, 0] < 410.)
        for data in cls.body.values():
            data.flags.writeable = False
        cls.old = KasperSkinTest.SkinTest.baked
        cls.src = tuple(m.copy() for m in cls.old)
        cls.new = nails.finish(cls.body, *cls.old)

    def test_scope_and_repeatability(self):
        again = nails.finish(self.body, *self.old)
        allowed = np.zeros(KasperSkin.SIZE[::-1], dtype=bool)
        for _, hand, _, rect, _ in KasperSkin.CHARTS:
            if hand:
                x0, y0, x1, y1 = rect
                allowed[y0:y1, x0:x1] = True
        for src, old, new, repeat in zip(self.src, self.old, self.new, again):
            self.assertEqual((new.mode, new.size), ('RGB', KasperSkin.SIZE))
            self.assertEqual(src.tobytes(), old.tobytes())
            self.assertEqual(new.tobytes(), repeat.tobytes())
            changed = np.any(np.asarray(src) != np.asarray(new), axis=2)
            self.assertFalse(changed[~allowed].any())
            print('Changed texels', changed.sum())
            self.assertTrue(2200 < changed.sum() < 3900)

    def test_every_cut_unchanged(self):
        tri = self.body['triangles']
        f = tri[self.hands[tri].all(1)]
        edges = np.vstack([f[:, [i, (i+1) % 3]] for i in range(3)])
        edges, counts = np.unique(np.sort(edges, axis=1), return_counts=True, axis=0)
        a, b = self.body['uv'][edges[counts == 1]].transpose(1, 0, 2)
        self.assertEqual(len(a), 658)
        t = np.linspace(0., 1., 65)
        uv = (a[:, None]+(b-a)[:, None]*t[:, None]).reshape(-1, 2)
        print('Cut edges / bilinear samples per map', len(a), len(uv))
        for old, new in zip(self.old, self.new):
            np.testing.assert_array_equal(_sample(old, uv), _sample(new, uv))
            # All separate arm and wrist islands must stay byte-identical.
            other = self.body['uv'][~self.hands]
            np.testing.assert_array_equal(_sample(old, other), _sample(new, other))

    def test_ten_plates(self):
        self.assertEqual(len(nails._BEDS), 10)
        centres = []
        for digit in range(10):
            centre, basis, _, radius, joint = nails._frame(self.uv, digit)
            centres.append(centre)
            # Distal crease, cuticle, lunula, central bed and free edge.
            x = np.linspace(-.25, .25, 9)
            y = np.array([-joint/radius[1], -1., -.65, 0., .77])
            xy = np.stack(np.broadcast_arrays(x[None, :], y[:, None]), 2)
            uv = (xy*radius@basis.T+centre).reshape(-1, 2)/KasperSkin.SIZE
            old = _sample(self.old[0], uv).reshape(len(y), len(x), 3)
            new = _sample(self.new[0], uv).reshape(len(y), len(x), 3)
            crease, cuticle, moon, plate, tip = new[:, :, 1].mean(1)
            self.assertLess(crease, old[0, :, 1].mean()-5.)
            self.assertLess(cuticle, plate-15.)
            self.assertGreater(tip, plate+8.)
            if digit % 5 == 0:
                self.assertGreater(moon, plate+10.)
        self.assertEqual(len(np.unique(centres, axis=0)), 10)

    def test_tangent_normals(self):
        n = np.asarray(self.new[1])
        live = np.any(n != np.asarray(self.old[1]), axis=2)
        vectors = n[live]/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(vectors, axis=1), 1., atol=.006)
        self.assertGreater(vectors[:, 2].min(), .95)
        # Opposite slopes at the two sides of each plate. Tangent Y runs
        # against the direction of image rows, even on the mirrored digits.
        for digit in range(10):
            centre, basis, _, radius, _ = nails._frame(self.uv, digit)
            y = np.linspace(-.3, .3, 7)[:, None]
            xy = np.stack(np.broadcast_arrays([-.62, .62], y), 2)
            uv = (xy*radius@basis.T+centre).reshape(-1, 2)/KasperSkin.SIZE
            normals = _sample(self.new[1], uv).reshape(-1, 2, 3)/127.5-1.
            a, b = normals.mean(0)[:, :2]@(basis[:, 0]*[1., -1.])
            self.assertLess(a, -.01)
            self.assertGreater(b, .01)

    def test_guard(self):
        with self.assertRaisesRegex(ValueError, 'atlas'):
            nails.finish(self.body, self.old[0], self.old[1].convert('L'))
        uv = self.body['uv'].copy()
        uv[846] = uv[845]
        with self.assertRaises(ValueError):
            nails.finish(dict(self.body, uv=uv), *self.old)
        uv = self.body['uv'].copy()
        uv[np.flatnonzero(self.body['kind'] == 1)[0]] = uv[845]
        with self.assertRaisesRegex(ValueError, 'Foreign chart'):
            nails.finish(dict(self.body, uv=uv), *self.old)


if __name__ == '__main__':
    unittest.main()
