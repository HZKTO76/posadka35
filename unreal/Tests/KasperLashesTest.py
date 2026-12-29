"""From unreal/ run PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperLashesTest.py."""
from copy import deepcopy
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperJaw
import KasperLashes
import KasperMidface
import KasperNeckline


def _ribbons(layer):
    """Millimetres, indexed by guide, root/middle/tip, ribbon edge and axis."""
    return layer['positions'].astype(float).reshape(-1, 3, 2, 3)*1000.


class LashesTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        raw = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.melange = KasperAperture.fit(*(KasperJaw.fit(h, True) for h in raw))
        pair = KasperAperture.fit(*map(KasperJaw.fit, raw))
        cls.skin = tuple(KasperNeckline.throat(KasperMidface.fit(h)) for h in pair)
        cls.original = deepcopy(cls.skin)
        cls.layers = KasperLashes.pair(*cls.skin)
        cls.guide = cls.original[0]['hair']['lash']
        cls.ids = np.flatnonzero(cls.guide['length'] > 0.)
        cls.upper = cls.guide['tint'][cls.ids] > .6

    def test_repeatable_and_immutable(self):
        np.testing.assert_equal(KasperLashes.pair(*self.skin), self.layers)
        np.testing.assert_equal(self.skin, self.original)
        np.testing.assert_equal(KasperLashes.pair(*self.melange), self.layers)
        opened, closed = self.layers
        for key in opened:
            self.assertFalse(np.shares_memory(opened[key], closed[key]))
            if key not in ('positions', 'normals'):
                np.testing.assert_array_equal(opened[key], closed[key])

    def test_shared_attachment(self):
        # Solve one set of barycentric weights in six dimensions (open XYZ,
        # closed XYZ). This also fixes the attachment at every linear blend.
        # Derive the triangle directly from output geometry and the two skins.
        roots = np.concatenate([_ribbons(g)[:, 0].mean(1) for g in self.layers], axis=1)
        self.assertEqual(len(np.unique(roots, axis=0)), len(self.ids))
        vertices = np.concatenate([h['positions'].astype(float) for h in self.skin], axis=1)*1000.
        faces = vertices[self.skin[0]['triangles']]
        tolerance = .00015  # float32 rounding near the 1.66 m eyelid
        lo, hi = faces.min(1)-tolerance, faces.max(1)+tolerance
        near = (lo <= roots.max(0)).all(1) & (hi >= roots.min(0)).all(1)
        lo, hi, faces = lo[near], hi[near], faces[near]
        worst = 0.
        for guide, root in zip(self.ids, roots, strict=True):
            matches = []
            for tri in faces[((lo <= root) & (root <= hi)).all(1)]:
                uv = np.linalg.lstsq((tri[1:]-tri[0]).T, root-tri[0], rcond=None)[0]
                weights = np.r_[1.-uv.sum(), uv]
                error = abs(weights@tri-root).max()
                if weights.min() > 0. and error < tolerance:
                    matches.append(error)
            self.assertEqual(len(matches), 1, f'Guide {guide} has no unique attachment')
            worst = max(worst, matches[0])
        print('Shared lash roots', len(roots), 'peak axis error mm', round(worst, 8))

    def test_guide_proximity(self):
        # Reattachment can shift a root to an adjacent facet of the same lid.
        for skin, layer in zip(self.skin, self.layers, strict=True):
            faces = skin['triangles'][self.guide['triangle'][self.ids]]
            weights = self.guide['barycentric'][self.ids].astype(float)
            weights /= weights.sum(1, keepdims=True)
            src = np.einsum('ij,ijk->ik', weights, skin['positions'][faces])*1000.
            offset = _ribbons(layer)[:, 0].mean(1)-src
            self.assertTrue((abs(offset).max(0) < [1.4, 1.7, 2.5]).all())

    def test_topology_uv_and_weights(self):
        layer = self.layers[0]
        np.testing.assert_array_equal(layer['strand_ids'], self.ids)
        count = len(self.ids)
        uv = [[0., 0.], [1., 0.], [0., .5], [1., .5], [0., 1.], [1., 1.]]
        np.testing.assert_array_equal(layer['uv'], np.tile(uv, (count, 1)))
        faces = layer['triangles'].reshape(count, 4, 3)
        self.assertTrue(((faces >= 0) & (faces < 6*count)).all())
        self.assertTrue((faces//6 == np.arange(count)[:, None, None]).all())
        self.assertEqual(len(np.unique(faces)), 6*count)
        for key in ('weights', 'joints', 'colors'):
            self.assertEqual(layer[key].shape, (6*count, 4))
            self.assertEqual(layer[key].dtype, np.uint8)
        np.testing.assert_array_equal(layer['weights'].sum(1), 255)
        np.testing.assert_array_equal(layer['joints'][layer['weights'] > 0], 4)

    def test_width_length_and_taper(self):
        lengths, widths = [], []
        for layer in self.layers:
            p = _ribbons(layer)
            widths.append(np.linalg.norm(p[:, :, 1]-p[:, :, 0], axis=2))
            lengths.append(np.linalg.norm(np.diff(p.mean(2), axis=1), axis=2).sum(1))
        np.testing.assert_allclose(*widths, atol=.00015, rtol=0.)
        np.testing.assert_allclose(*lengths, atol=.00015, rtol=0.)
        width = widths[0]
        self.assertTrue((np.diff(width, axis=1) < 0.).all())
        np.testing.assert_allclose(width[:, 2]/width[:, 0], .18, atol=.002)
        ratio = lengths[0]/(self.guide['length'][self.ids]*1000.)
        for mask, low, high, short, long in ((self.upper, .040, .100, .54, .95),
                                             (~self.upper, .026, .066, .62, 1.09)):
            self.assertTrue(((width[mask, 0] > low) & (width[mask, 0] < high)).all())
            self.assertTrue(((ratio[mask] > short) & (ratio[mask] < long)).all())

    def test_spacing_and_corners(self):
        p = _ribbons(self.layers[0])
        roots = p[:, 0].mean(1)
        spacing = np.linalg.norm(roots[:, None]-roots, axis=2)
        np.fill_diagonal(spacing, np.inf)
        self.assertGreater(spacing.min(), .0748)
        width = np.linalg.norm(p[:, 0, 1]-p[:, 0, 0], axis=1)
        for mask in (self.upper, ~self.upper):
            corner = width[mask & (abs(roots[:, 0]) > 38.)]
            middle = width[mask & (abs(roots[:, 0]) < 34.)]
            self.assertLess(np.median(corner), .85*np.median(middle))

    def test_direction_and_curl(self):
        for shut, layer in enumerate(self.layers):
            mid = _ribbons(layer).mean(2)
            segments = np.diff(mid, axis=1)
            self.assertTrue((segments[:, :, 2] > 0.).all())
            slope = segments[:, :, 1]/segments[:, :, 2]
            curl = slope[:, 1]-slope[:, 0]
            self.assertTrue((curl[self.upper] > .2).all())
            self.assertTrue((curl[~self.upper] < -.1).all())
            delta = mid[:, 2]-mid[:, 0]
            up = (delta[:, 1] > 0.)
            np.testing.assert_array_equal(up, self.upper & (shut == 0))
            # At both outer corners the fan sweeps towards the temple.
            x = mid[:, 0, 0]
            self.assertTrue((delta[abs(x) > 34., 0]*x[abs(x) > 34.] > 0.).all())

    def test_normals(self):
        for layer in self.layers:
            tri, n = layer['triangles'], layer['normals'].astype(float)
            np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., atol=1.e-6)
            np.testing.assert_array_equal(n[::2], n[1::2])
            a, b, c = layer['positions'][tri].astype(float).transpose(1, 0, 2)*1000.
            face = np.cross(b-a, c-a)
            size = np.linalg.norm(face, axis=1)
            self.assertGreater(size.min()*.5, .001)
            dot = np.einsum('ij,ikj->ik', face/size[:, None], n[tri])
            self.assertGreater(dot.min(), .98)

    def test_invalid_inputs(self):
        opened, closed = self.skin
        with self.assertRaisesRegex(ValueError, 'eyelid surfaces'):
            KasperLashes.pair(opened, dict(closed, triangles=closed['triangles'][:, ::-1]))
        missing = deepcopy(closed)
        missing['hair']['lash']['length'][self.ids[0]] = 0.
        with self.assertRaisesRegex(ValueError, 'lash guides'):
            KasperLashes.pair(opened, missing)
        blocked = dict(opened['eyes'], front_z=opened['eyes']['front_z']+.05)
        with self.assertRaisesRegex(ValueError, 'No available lash attachment'):
            KasperLashes.pair(dict(opened, eyes=blocked), closed)


if __name__ == '__main__':
    unittest.main()
