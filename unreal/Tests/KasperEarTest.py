"""Check the original and relieved Kasper lobules in both P35H poses."""
import unittest
import numpy as np
import KasperBake
import KasperComplexion
import KasperContour
import KasperEar
import KasperEyes
import KasperHead
import KasperLids
import KasperSpecs
from KasperGroomTest import hits
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


def _original():
    # Reconstruct the stage immediately before ear relief, independently
    # of the order in which subsequent contact passes are registered.
    def face(**morphs):
        source = KasperHead.decode('../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13, **morphs))
        return KasperComplexion.layout(KasperContour.fit(KasperHead.portrait(source)))
    head = face()
    lid = KasperEyes.close_lids(head, face(blinkL=1., blinkR=1.))
    return KasperLids.fit(head), KasperLids.fit(lid)


def _mesh(layer):
    return layer['positions'][layer['triangles']].astype(float)*1000.


class EarTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.old = _original()
        for head in cls.old:
            for value in head.values():
                if isinstance(value, np.ndarray):
                    value.flags.writeable = False
        cls.new = [KasperEar.fit(h) for h in cls.old]

    def test_scope(self):
        for src, dst in zip(self.old, self.new):
            x, y, z = src['positions'].T*1000.
            fixed = (abs(x) < 64.) | (z < 32.) | (z > 78.) | (y < 1615.) | (y > 1653.)
            delta = np.linalg.norm(dst['positions']-src['positions'], axis=1)*1000.
            self.assertLess(delta.max(), 4.)
            self.assertTrue((delta[fixed] == 0.).all())
            ids = src['source_vertex']
            _, first, weld = np.unique(ids, return_index=True, return_inverse=True)
            for name, before in src.items():
                after = dst[name]
                if name not in ('positions', 'normals'):
                    self.assertIs(after, before)
                    continue
                self.assertEqual(after.shape, before.shape)
                self.assertEqual(after.dtype, before.dtype)
                self.assertTrue(np.isfinite(after).all())
                np.testing.assert_array_equal(after, after[first[weld.ravel()]])
            np.testing.assert_allclose(np.linalg.norm(dst['normals'], axis=1), 1., atol=2.e-7)
        for key in ('positions', 'normals'):
            # Closing the lids must not move the new lobes or vice versa.
            np.testing.assert_array_equal(self.old[0][key]-self.old[1][key],
                                          self.new[0][key]-self.new[1][key])

    def test_fold(self):
        for pose, (src, dst) in enumerate(zip(self.old, self.new)):
            f = src['triangles']
            changed = (src['positions'] != dst['positions']).any(1)[f].any(1)
            for head, expected in ((src, 248), (dst, 0)):
                # Include every possible neighbour of a changed triangle.
                tri = head['positions'][f]
                lo, hi = tri[changed].min((0, 1)), tri[changed].max((0, 1))
                near = ((tri.min(1) <= hi) & (tri.max(1) >= lo)).all(1)
                pairs = crossings(dict(positions=head['positions'], triangles=f[near]))
                self.assertEqual(len(pairs), expected)
                self.assertTrue(changed[near][pairs].any(1).all())
            a, b, c = _mesh(dst)[changed].transpose(1, 0, 2)
            area = np.cross(b-a, c-a)*.5
            size = np.linalg.norm(area, axis=1)
            alignment = ((area/size[:, None])[:, None]*dst['normals'][f[changed]]).sum(2)
            self.assertGreater(size.min(), .02)
            self.assertGreater(alignment.min(), .30)
            self.assertGreater(alignment.mean(1).min(), .64)
            print(f'Pose {pose}, 248 -> 0 ear crossings, {changed.sum()} faces, '
                  f'minimum area {size.min():.5f} mm², corner cosine {alignment.min():.3f}')

    def test_hair_and_frames(self):
        # The two endpoints have identical hair and ear positions by test_scope.
        src, dst = self.old[0], self.new[0]
        mask = (src['positions'] != dst['positions']).any(1)[dst['triangles']].any(1)
        frames = _mesh(KasperSpecs.build(dst))
        ear = _mesh(dst)[mask]
        bound = _clearance(ear, frames, 4.)
        self.assertGreater(bound, 2.)
        scalp = KasperBake.groom(dst, 'scalp')
        # Follicles are intentionally on the face. Test every free segment.
        self.assertFalse(hits(dst, scalp).any())
        gap = _clearance(_mesh(scalp), frames, .5)
        self.assertGreater(gap, .05)
        for layer in ('brow', 'beard'):
            self.assertGreater(_clearance(ear, _mesh(KasperBake.groom(dst, layer)), 4.), 3.)
        print(f'Frame clearance lower bounds, ear {bound:.4f} mm, scalp {gap:.4f} mm')


if __name__ == '__main__':
    unittest.main()
