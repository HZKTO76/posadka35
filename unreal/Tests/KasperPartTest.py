"""P35H scalp after fitting the portrait, with free-segment and frame checks."""
import unittest
import numpy as np
import KasperBake
import KasperGroom
import KasperHead
import KasperPart
import KasperSpecs
from KasperGroomTest import hits
from KasperSpecsTest import _clearance


def _mesh(model):
    return model['positions'][model['triangles']].astype(float)*1000.


def _strips(model):
    return model['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.


class PartTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = KasperHead.decode('../ppl/kasper_cine.json', {'smileL': .16, 'smileR': .13})
        cls.head = KasperBake.portrait(source)
        cls.before = KasperGroom.build(cls.head, 'scalp', refine=True)
        for v in cls.before.values():
            v.flags.writeable = False
        cls.after = KasperPart.fit(cls.head, cls.before)

    def test_roots_and_ribbons(self):
        result = self.after
        repeat = KasperPart.fit(self.head, self.before)
        for key, src in self.before.items():
            dst = result[key]
            self.assertEqual(src.dtype, dst.dtype)
            self.assertEqual(src.shape, dst.shape)
            self.assertTrue(np.isfinite(dst).all())
            np.testing.assert_array_equal(dst, repeat[key])
            if key in ('positions', 'normals', 'colors'):
                # Both edges at every root must remain unchanged.
                np.testing.assert_array_equal(src.reshape(-1, 8, src.shape[1])[:, :2],
                                              dst.reshape(-1, 8, dst.shape[1])[:, :2])
            else:
                np.testing.assert_array_equal(dst, src)
        normals = result['normals']
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=2.e-7)
        a, b, c = _mesh(result).transpose(1, 0, 2)
        cross = np.cross(b-a, c-a)
        size = np.linalg.norm(cross, axis=1)
        self.assertGreater(size.min()*.5, .001)
        face = cross/size[:, None]
        facing = (normals[result['triangles']]*face[:, None]).sum(2)
        self.assertGreater(facing.min(), .08)
        widths = np.linalg.norm(np.diff(_strips(result), axis=2), axis=3)
        self.assertTrue((np.diff(widths, axis=1) < 0.).all())

    def test_near_ears(self):
        # Check the sideburn silhouettes in 5 mm bands on both sides.
        p, q = [_strips(m).reshape(-1, 3) for m in (self.before, self.after)]
        change = []
        for side in (-1, 1):
            for low in range(1640, 1690, 5):
                def outer(vertices):
                    h = vertices[:, 1]
                    band = vertices[(h >= low) & (h < low+5.), 0]
                    return (side*band).max(initial=0.)
                change.append(abs(outer(p)-outer(q)))
        print(f'Maximum temple contour change {max(change):.3f} mm')
        self.assertLess(max(change), .15)

    def test_wave_and_colour(self):
        old, new = self.before, self.after
        p, q = [_strips(m).mean(2) for m in (old, new)]
        top = [m[:, -1, 1].max() for m in (p, q)]
        self.assertTrue(1.5 < top[0]-top[1] < 4.)
        front = (p[:, 0, 1] > 1718.) & (p[:, 0, 2] > 95.)
        self.assertGreater(front.sum(), 900)
        def curvature(mid):
            segment = np.diff(mid[front], axis=1)
            tangent = segment/np.linalg.norm(segment, axis=2, keepdims=True)
            cosine = (tangent[:, 0]*tangent[:, -1]).sum(1)
            return np.percentile(np.degrees(np.arccos(np.clip(cosine, -1., 1.))), 95)
        first, last = curvature(p), curvature(q)
        self.assertTrue(first+9. < last < 38.)
        print(f'Highest tip {top[0]:.2f} -> {top[1]:.2f} mm, '
              f'front guide bend p95 {first:.1f} -> {last:.1f} deg')
        rgba = new['colors'].reshape(-1, 4, 2, 4)
        r, g, b, rough = rgba[:, :, 0].transpose(2, 0, 1)
        self.assertTrue(((r >= g) & (g >= b) & (b > 0)).all())
        self.assertTrue(r.max() < 52 and rough.min() > 160 and rough.max() < 223)
        tip = rgba[p[:, 0, 1] > 1710., -1, 0]
        self.assertGreater(np.ptp(tip[:, 0]), 20)
        print('Median upper tip RGBA', np.median(tip, axis=0))

    def test_clearance(self):
        self.assertEqual(int(hits(self.head, self.after).sum()), 0)
        frame = _mesh(KasperSpecs.build(self.head))
        gap = _clearance(_mesh(self.after), frame, 1.)
        self.assertGreater(gap, .05)
        print(f'Free hair / face cuts 0, all segments / frame lower bound {gap:.4f} mm')


if __name__ == '__main__':
    unittest.main()
