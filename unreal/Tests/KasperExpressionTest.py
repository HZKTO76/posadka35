"""Resting expression and moving cornea checks. Run from unreal/."""
import unittest
from unittest.mock import patch

import numpy as np

import KasperBake
import KasperExpression
import KasperEyes
import KasperGroom
from KasperLidsTest import _opening


class ExpressionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = '../ppl/kasper_cine.json'
        with patch.object(KasperExpression, 'fit', lambda h, closed: h):
            cls.before = KasperBake.expressions(source)
        cls.after = KasperBake.expressions(source)
        cls.info = cls.after[0]['eyes']
        cls.original = KasperEyes.build(cls.info)
        cls.eyes = KasperExpression.tint(cls.original, cls.info)

    def test_eyelid_motion(self):
        for old, new in zip(self.before, self.after):
            for field in ('triangles', 'uv', 'source_uv', 'joints', 'weights', 'source_vertex'):
                np.testing.assert_array_equal(old[field], new[field])
            offsets = 1000.*(old['positions'][:, None]-self.info['centers'])
            x, y, z = offsets.transpose(2, 0, 1)
            # Check lid and glabella separately. The latter is further
            # from the eye centre, high above and medial to the socket.
            medial = x*np.sign(self.info['centers'][:, 0])
            lids = (abs(x) < 12.) & (abs(y) < 12.) & (z > -4.) & (z < 32.)
            brows = ((medial > -24.) & (medial < 9.) & (y > 4.) & (y < 26.)
                     & (z > 6.) & (z < 32.))
            moved = np.linalg.norm(new['positions']-old['positions'], axis=1)*1000.
            self.assertLess(moved.max(), 1.65)
            self.assertGreater(moved.max(), 1.)
            self.assertFalse(np.any((moved > 0.) & ~(lids | brows).any(1)))
            self.assertFalse(np.any((new['ao'] != old['ao']) & ~lids.any(1)))
            bridge = abs(old['positions'][:, 0]) < .002
            self.assertTrue(bridge.any())
            np.testing.assert_array_equal(moved[bridge], 0.)
            self.assertLessEqual((new['ao'] > old['ao']).sum(), 0)
            _, first, ids = np.unique(old['source_vertex'], return_index=True, return_inverse=True)
            for key in ('positions', 'normals'):
                np.testing.assert_array_equal(new[key], new[key][first[ids.ravel()]])

    def test_opening(self):
        for i in range(2):
            a = _opening(self.before[0], self.original, i)
            b = _opening(self.after[0], self.eyes, i)
            self.assertTrue(.75 < b[2]/a[2] < .92)
            self.assertTrue(5.4 <= b[3] <= 6.1)
            self.assertLess(b[0], .2)
            self.assertLess(b[1], a[1])
            print('Resting globe', i, 'offset X/Y, sclera area, height',
                  np.round(a, 3), '->', np.round(b, 3))

    def test_material(self):
        for name in self.original:
            if name != 'colors':
                np.testing.assert_array_equal(self.original[name], self.eyes[name])
        for i, c in enumerate(self.info['centers']):
            mask = self.eyes['joints'][:, 0] == i+25
            r = np.linalg.norm(self.eyes['positions'][mask, :2]-c[:2], axis=1)*1000.
            old = self.original['colors'][mask]
            fresh = self.eyes['colors'][mask]
            np.testing.assert_array_equal(fresh[0, :3], [1, 1, 1])
            iris = fresh[(r > 3.) & (r < 4.8), :3]
            self.assertGreater(iris[:, 0].std(), 1.)
            self.assertGreater(iris[:, 0].mean(), iris[:, 1].mean())
            self.assertLess(iris.mean(), old[(r > 3.) & (r < 4.8), :3].mean())
            self.assertGreater(fresh[r > 10., 3].min(), fresh[0, 3])

    def test_rotating_cornea(self):
        # A single plane separates each WHOLE strip from a bounding
        # sphere of the rotating cap. Convex blends of both end poses
        # also stay on the outside, irrespective of blink speed.
        lash = KasperGroom.lash_pair(*self.after)
        poses = np.stack([m['positions'].astype(float).reshape(-1, 6, 3) for m in lash], 1)*1000.
        roots = poses[:, :, :2].mean(2)
        c = self.info['centers'].astype(float)*1000.
        centres = (roots[:, 0, 0] < 0.).astype(int)
        nearest = roots-c[centres, None]
        a, b = nearest[:, 0], nearest[:, 1]-nearest[:, 0]
        t = np.clip(-(a*b).sum(1)/np.maximum(1.e-9, (b*b).sum(1)), 0., 1.)
        n = a+b*t[:, None]
        n /= np.linalg.norm(n, axis=1, keepdims=True)
        clearance = []
        for eye in (0, 1):
            v = self.eyes['positions'][self.eyes['joints'][:, 0] == eye+25].astype(float)*1000.
            size = np.linalg.norm(v-c[eye], axis=1).max()
            use = centres == eye
            projection = np.einsum('ijkl,il->ijk', poses[use]-c[eye], n[use])
            clearance.append(float(projection.min()-size))
        self.assertGreater(min(clearance), .08)
        print('Lashes including roots, lower bounds mm', clearance)

    def test_attachment(self):
        with patch.object(KasperExpression, 'seat', lambda a, b: (a, b)):
            old = KasperBake.expressions('../ppl/kasper_cine.json')
        fitted = KasperExpression.seat(*old)
        for side, (a, b) in enumerate(zip(old, self.after)):
            def anchors(h):
                g = h['hair']['lash']
                corners = h['triangles'][g['triangle']]
                weights = g['barycentric'].astype(float)
                np.testing.assert_allclose(weights.sum(1), 1., rtol=0., atol=2.e-7)
                self.assertTrue((weights >= 0.).all())
                return np.einsum('ij,ijk->ik', weights, h['positions'][corners])*1000.
            for field in ('triangle', 'barycentric'):
                np.testing.assert_array_equal(b['hair']['lash'][field], fitted[side]['hair']['lash'][field])
                np.testing.assert_array_equal(b['hair']['lash'][field], self.after[0]['hair']['lash'][field])
            movement = np.linalg.norm(anchors(b)-anchors(a), axis=1)
            print('Lash roots, pose', side, 'moved and max mm', (movement > .001).sum(), movement.max())
            self.assertEqual(len(movement), 680)
            self.assertLess(movement.max(), 2.4)
            self.assertLess((movement > .001).sum(), 500)


if __name__ == '__main__':
    unittest.main()
