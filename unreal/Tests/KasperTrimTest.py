"""Grey shirt grooming on the real Kasper mesh, in mm, from unreal/."""
import unittest

import numpy as np

import KasperBake
import KasperSpecs
import KasperTrim
from KasperGroomTest import hits
from KasperPartTest import _mesh
from KasperSpecsTest import _clearance
from KasperSweepTest import _exposure, _samples


def _strips(layer):
    return layer['positions'].astype(float).reshape(len(layer['strand_ids']), -1, 2, 3)*1000.


def _length(layer):
    path = _strips(layer).mean(2)
    return np.linalg.norm(np.diff(path, axis=1), axis=2).sum(1)


class TrimTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.closed = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.base = {g: KasperBake.groom(cls.head, g) for g in ('scalp', 'beard')}
        for layer in cls.base.values():
            for value in layer.values():
                value.flags.writeable = False
        cls.trim = {g: KasperTrim.fit(cls.head, g, layer) for g, layer in cls.base.items()}

    def test_roots_and_layout(self):
        for group, base in self.base.items():
            fresh = self.trim[group]
            repeat = KasperTrim.fit(self.head, group, base)
            n = len(base['strand_ids'])
            for key, src in base.items():
                dst = fresh[key]
                self.assertEqual(src.dtype, dst.dtype)
                self.assertEqual(src.shape, dst.shape)
                self.assertTrue(np.isfinite(dst).all())
                np.testing.assert_array_equal(repeat[key], dst)
                if key in ('positions', 'normals', 'colors'):
                    a, b = (v.reshape(n, -1, 2, v.shape[1]) for v in (src, dst))
                    np.testing.assert_array_equal(a[:, 0], b[:, 0])
                else:
                    np.testing.assert_array_equal(src, dst)
        with self.assertRaises(ValueError):
            KasperTrim.fit(self.head, 'brow', self.base['beard'])

    def test_faces(self):
        for layer in self.trim.values():
            n = layer['normals']
            np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=2.e-7)
            a, b, c = _mesh(layer).transpose(1, 0, 2)
            face = np.cross(b-a, c-a)
            size = np.linalg.norm(face, axis=1)
            self.assertGreater(size.min()*.5, 2.e-5)
            dot = np.einsum('ij,ikj->ik', face/size[:, None], n[layer['triangles']])
            self.assertGreater(dot.min(), .08)
            width = np.linalg.norm(np.diff(_strips(layer), axis=2), axis=3)
            self.assertTrue((np.diff(width, axis=1) < 0.).all())

    def test_shaved(self):
        base, fresh = self.base['beard'], self.trim['beard']
        x, y, z = _strips(base)[:, 0].mean(1).T
        moustache = (y > 1585.) & ((abs(x) > 20.) | (y > 1597.))
        chin = (y < 1560.) & (abs(x) < 25.)
        before, after = _length(base), _length(fresh)
        self.assertGreater(after.min(), .25)
        self.assertLess(after.max(), 1.2)
        self.assertLess(after[moustache].max(), .95)
        tips = fresh['colors'].reshape(len(x), -1, 4)[:, -1]
        self.assertGreater(tips[moustache, 0].mean(), tips[chin, 0].mean())
        for label, zone in [('chin', chin), ('moustache', moustache)]:
            old, new = np.median(before[zone]), np.median(after[zone])
            print(label, f'median length {old:.2f} -> {new:.2f} mm')
            self.assertLess(new, old*.10)

    def test_temples_and_crown(self):
        base, fresh = self.base['scalp'], self.trim['scalp']
        x, y, z = _strips(base)[:, 0].mean(1).T
        crown = (y > 1750.) & (z > 35.)
        before, after = _length(base), _length(fresh)
        for side in (1., -1.):
            temple = (side*x > 0.) & (y > 1670.) & (y < 1712.) & (z > 55.)
            old, new = np.median(before[temple]), np.median(after[temple])
            print(f'Temple {side:+.0f}, median length {old:.2f} -> {new:.2f} mm')
            self.assertTrue(4. < new < .6*old)
        self.assertTrue(23. < np.median(after[crown]) < 33.)
        old, new = [np.linalg.norm(np.diff(_strips(m)[crown, -1], axis=1), axis=2)
                    for m in (base, fresh)]
        # Thin selected flyaways without opening up another bald patch.
        self.assertTrue(.01 < np.mean(new < old*.65) < .10)
        eye = np.array([51., 1700., 820.])
        exposure = _exposure(_samples(self.head, eye), eye, fresh)
        print(f'Projected crown sample exposure {exposure:.1%}')
        self.assertLess(exposure, .50)

    def test_contacts(self):
        frame = _mesh(KasperSpecs.build(self.head))
        for group, hair in self.trim.items():
            # The first segment is embedded at the root. Test each free
            # triangle against skin, and all triangles against the frame.
            for pose in (self.head, self.closed):
                self.assertEqual(hits(pose, hair).sum(), 0)
            gap = _clearance(_mesh(hair), frame, 1.)
            print(group, f'frame clearance >= {gap:.4f} mm')
            self.assertGreater(gap, .05)


if __name__ == '__main__':
    unittest.main()
