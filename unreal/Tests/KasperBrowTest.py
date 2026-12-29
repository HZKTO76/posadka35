"""Evaluate the rigid brows through P35H blink interpolation. Units in mm."""
import unittest
import numpy as np
import KasperBake
import KasperBrow
import KasperEyes
import KasperGroom
import KasperSpecs
from KasperSpecsTest import _clearance


def _mesh(model):
    return model['positions'][model['triangles']].astype(float)*1000.


def _area(mesh):
    a, b, c = mesh.transpose(1, 0, 2)
    return np.cross(b-a, c-a)*.5


class BrowTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.closed = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.old = KasperGroom.build(cls.head, 'brow', refine=True)
        for value in cls.old.values():
            value.flags.writeable = False
        cls.new = KasperBrow.fit(cls.head, cls.old)

    def test_roots(self):
        repeated = KasperBrow.fit(self.head, self.old)
        for name, src in self.old.items():
            dst = self.new[name]
            self.assertEqual(src.shape, dst.shape)
            self.assertEqual(src.dtype, dst.dtype)
            self.assertTrue(np.isfinite(dst).all())
            np.testing.assert_array_equal(dst, repeated[name])
            if name in ('positions', 'normals', 'colors'):
                np.testing.assert_array_equal(src.reshape(-1, 6, src.shape[1])[:, :2],
                                              dst.reshape(-1, 6, dst.shape[1])[:, :2])
            else:
                np.testing.assert_array_equal(src, dst)
        n = self.new['normals']
        np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=2.e-7)
        area = _area(_mesh(self.new))
        length = np.linalg.norm(area, axis=1)
        self.assertGreater(length.min(), .003)
        facing = ((area/length[:, None])[:, None]*n[self.new['triangles']]).sum(2)
        self.assertGreater(facing.min(), .50)
        strips = self.new['positions'].reshape(-1, 3, 2, 3)
        width = np.linalg.norm(strips[:, :, 1]-strips[:, :, 0], axis=2)
        self.assertTrue((np.diff(width, axis=1) < 0.).all())

    def test_taper_and_tone(self):
        def area(model):
            a = np.linalg.norm(_area(_mesh(model)), axis=1)
            return a.reshape(-1, 4).sum(1)
        old, new = area(self.old), area(self.new)
        x = abs(self.old['positions'].reshape(-1, 6, 3)[:, :2, 0].mean(1))*1000.
        tail = x > 41.
        centre = (x > 16.) & (x < 31.)
        fine = new[tail].sum()/old[tail].sum()
        core = new[centre].sum()/old[centre].sum()
        print(f'Brow area {old.sum():.2f} -> {new.sum():.2f} mm², '
              f'core retained {core:.1%}, tail {fine:.1%}')
        self.assertTrue(.64 < fine < .78)
        self.assertTrue(.86 < core < .95)
        np.testing.assert_array_equal(self.old['colors'][:, 3], self.new['colors'][:, 3])
        a, b = [m['colors'].reshape(-1, 6, 4)[:, -1, :3] for m in (self.old, self.new)]
        self.assertTrue((b[:, 0] > b[:, 1]).all() and (b[:, 1] > b[:, 2]).all())
        ratio = np.median(b, axis=0)/np.median(a, axis=0)
        self.assertTrue(((ratio > 1.1) & (ratio < 1.3)).all())

    def test_vertex_edge(self):
        # The upper triangle's nearest vertex projects onto the middle
        # of the lower triangle's long edge. Gap = hypot(.18, .24).
        lower = np.array([[[-2., 0., 0.], [2., 0., 0.], [0., -1., 0.]]])
        upper = np.array([[[0., .18, .24], [-1., 1., .24], [1., 1., .24]]])
        for a, b in ((lower, upper), (upper, lower)):
            self.assertAlmostEqual(_clearance(a, b, .4, vertex_edges=True), .30)
        upper[0, 0] = [0., -.4, -.05]
        self.assertLessEqual(_clearance(lower, upper, .4, vertex_edges=True), 0.)

    def test_blink_clearance(self):
        # The first section of each strip includes its embedded follicle.
        # Check the complete free section against the interpolated face,
        # and the entire ribbon against lashes, eyeballs and spectacles.
        strips = _mesh(self.new)
        free = strips.reshape(-1, 4, 3, 3)[:, 2:].reshape(-1, 3, 3)
        face, closed = map(_mesh, (self.head, self.closed))
        lashes, down = map(_mesh, KasperGroom.lash_pair(self.head, self.closed))
        gap = []
        for t in np.linspace(0., 1., 9):
            skin = (1.-t)*face+t*closed
            lash = (1.-t)*lashes+t*down
            gap.append((_clearance(free, skin, .4), _clearance(strips, lash, .4, vertex_edges=True)))
        skin, lash = np.min(gap, axis=0)
        globe = _clearance(strips, _mesh(KasperEyes.build(self.head['eyes'])), 3.)
        frame = _clearance(strips, _mesh(KasperSpecs.build(self.head)), 3.)
        print(f'9 phases lower bounds mm, skin {skin:.4f}, lashes {lash:.4f}, '
              f'eyes {globe:.4f}, frame {frame:.4f}')
        self.assertGreater(skin, .15)
        self.assertGreater(lash, .20)
        self.assertGreater(globe, 2.)
        self.assertGreater(frame, 2.)


if __name__ == '__main__':
    unittest.main()
