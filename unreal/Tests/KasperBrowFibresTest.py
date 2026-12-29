"""Regression checks on Kasper's rigid brow ribbons, in mm."""
import unittest
import numpy as np
import KasperAperture
import KasperBake
import KasperBrow
import KasperBrowFibres
import KasperEyes
import KasperGroom
import KasperJaw
import KasperSpecs
from KasperBrowTest import _area, _mesh
from KasperSpecsTest import _clearance


class BrowFibresTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pair = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.head, cls.closed = KasperAperture.fit(*map(KasperJaw.fit, pair))
        cls.old = KasperBrow.fit(cls.head, KasperGroom.build(cls.head, 'brow', refine=True))
        for value in cls.old.values():
            value.flags.writeable = False
        cls.new = KasperBrowFibres.fit(cls.head, cls.old)

    def test_roots_and_normals(self):
        repeated = KasperBrowFibres.fit(self.head, self.old)
        for key, src in self.old.items():
            dst = self.new[key]
            self.assertEqual(src.shape, dst.shape)
            self.assertEqual(src.dtype, dst.dtype)
            self.assertTrue(np.isfinite(dst).all())
            np.testing.assert_array_equal(dst, repeated[key])
            if key in ('positions', 'colors', 'normals'):
                src = src.reshape(-1, 6, src.shape[1])[:, :2]
                dst = dst.reshape(-1, 6, dst.shape[1])[:, :2]
            np.testing.assert_array_equal(src, dst)
        n = self.new['normals']
        np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=2.e-7)
        face = _area(_mesh(self.new))
        area = np.linalg.norm(face, axis=1)
        self.assertGreater(area.min(), .003)
        facing = ((face/area[:, None])[:, None]*n[self.new['triangles']]).sum(2)
        self.assertGreater(facing.min(), .50)
        old = np.linalg.norm(_area(_mesh(self.old)), axis=1)
        print(f'Brow area {old.sum():.2f} -> {area.sum():.2f} mm², '
              f'min face {area.min():.5f} mm², min dot {facing.min():.3f}')
        self.assertTrue(.88 < area.sum()/old.sum() < .96)

    def test_arch_and_feathering(self):
        a, b = [m['positions'].reshape(-1, 3, 2, 3).astype(float)*1000.
                for m in (self.old, self.new)]
        x = a[:, 0, :, 0].mean(1)
        rise = (b[:, 2, :, 1]-a[:, 2, :, 1]).mean(1)
        inner = rise[abs(x) < 18.]
        peaks = [rise[(s*x > 32.) & (s*x < 39.)].mean() for s in (-1., 1.)]
        print(f'Medial tip rise {inner.mean():.3f} mm, '
              f'crest shifts {peaks[0]:.3f} / {peaks[1]:.3f} mm')
        self.assertTrue(.70 < inner.mean() < 1.10)
        self.assertTrue(.18 < abs(peaks[1]-peaks[0]) < .55)
        widths = [np.linalg.norm(p[:, :, 0]-p[:, :, 1], axis=2) for p in (a, b)]
        self.assertTrue((np.diff(widths[1], axis=1) < 0.).all())
        self.assertGreater((widths[1][:, 1]/widths[0][:, 1])[abs(x) < 36.].std(), .09)
        np.testing.assert_array_equal(self.old['colors'][:, 3], self.new['colors'][:, 3])
        old, new = [m['colors'].reshape(-1, 6, 4)[:, -1, :3] for m in (self.old, self.new)]
        self.assertTrue((new[:, 0] > new[:, 1]).all() and (new[:, 1] > new[:, 2]).all())
        gain = np.median(new/old, axis=0)
        self.assertTrue(((gain > 1.15) & (gain < 1.45)).all())

    def test_free_section(self):
        # The roots sit in skin. Test both distal triangles per ribbon
        # against the face and all four against the lashes and frames.
        strips = _mesh(self.new)
        free = strips.reshape(-1, 4, 3, 3)[:, 2:].reshape(-1, 3, 3)
        face, closed = map(_mesh, (self.head, self.closed))
        lashes, down = map(_mesh, KasperGroom.lash_pair(self.head, self.closed))
        gap = []
        for t in np.linspace(0., 1., 9):
            gap.append((_clearance(free, (1.-t)*face+t*closed, .4),
                        _clearance(strips, (1.-t)*lashes+t*down, .4, vertex_edges=True)))
        skin, lash = np.min(gap, axis=0)
        globe = _clearance(strips, _mesh(KasperEyes.build(self.head['eyes'])), 3.)
        frame = _clearance(strips, _mesh(KasperSpecs.build(self.head)), 3.)
        print(f'9 phases lower bounds mm, skin {skin:.4f}, lash {lash:.4f}, '
              f'globe {globe:.4f}, frame {frame:.4f}')
        self.assertGreater(skin, .15)
        self.assertGreater(lash, .20)
        self.assertGreater(globe, 2.)
        self.assertGreater(frame, 2.)


if __name__ == '__main__':
    unittest.main()
