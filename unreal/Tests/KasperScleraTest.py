"""From unreal/ run PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperScleraTest.py."""
import unittest

import numpy as np

import KasperExpression
import KasperEyes
import KasperHead
import KasperIris
import KasperSclera


class ScleraTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.info = KasperHead.decode('../ppl/kasper_cine.json')['eyes']
        layer = KasperExpression.tint(KasperEyes.build(cls.info), cls.info)
        cls.before = KasperIris.fit(layer, cls.info)
        cls.saved = {key: values.copy() for key, values in cls.before.items()}
        cls.after = KasperSclera.fit(cls.before, cls.info)

    def globes(self):
        for i, centre in enumerate(self.info['centers']):
            ids = np.flatnonzero(self.saved['joints'][:, 0] == 25+i)
            axis = self.saved['normals'][ids[0]]
            points = (self.saved['positions'][ids].astype(float)-centre)*1000.
            radius = np.linalg.norm(np.cross(points, axis), axis=1)
            x, y = points[:, :2].T
            yield (ids, radius, -np.sign(centre[0])*x, y,
                   self.saved['colors'][ids].astype(float), self.after['colors'][ids].astype(float))

    def test_only_sclera_bytes(self):
        again = KasperSclera.fit(self.before, self.info)
        self.assertEqual(self.saved.keys(), self.after.keys())
        self.assertEqual(self.after['colors'].dtype, np.uint8)
        self.assertFalse(np.shares_memory(self.after['colors'], self.before['colors']))
        for key, values in self.saved.items():
            np.testing.assert_array_equal(values, self.before[key])
            np.testing.assert_array_equal(self.after[key], again[key])
            if key != 'colors':
                np.testing.assert_array_equal(values, self.after[key])
        for _, r, _, _, old, new in self.globes():
            # Pupil, iris, mixed inner ring and hidden rear cap are untouched.
            fixed = (r < 6.23-1.e-4) | (r >= 14.)
            np.testing.assert_array_equal(old[fixed], new[fixed])
            print('Changed sclera vertices', np.count_nonzero((old != new).any(axis=1)))

    def test_limbal_transition(self):
        for _, r, _, y, old, new in self.globes():
            # Sample the exposed horizontal strip at the same physical rings.
            middle = abs(y+1.) < 1.6
            rings = [middle & (abs(r-mm) < .13) for mm in (6.06, 6.23, 6.60, 7.8)]
            strip = np.array([new[m].mean(0) for m in rings])
            self.assertTrue((np.diff(strip[:, :3], axis=0) > 0.).all())
            self.assertLess(np.linalg.norm(strip[1, :3]-strip[0, :3]),
                            np.linalg.norm(old[rings[1], :3].mean(0)-strip[0, :3]))
            self.assertTrue((np.diff(strip[:, 3]) >= 0.).all())
            self.assertTrue(70. < strip[-1, 0] < 85.)
            self.assertGreater(strip[-1, 2]/strip[-1, 0], .8)

    def test_lids_and_corners(self):
        for _, r, x, y, old, new in self.globes():
            corner = (r > 9.8) & (r < 12.)
            centre = corner & (y > -1.5) & (y < -.38)
            upper = corner & (y > .5) & (y < 1.6)
            lower = corner & (y > -2.9) & (y < -2.1)
            # Preserve a warm nasal corner without crushing the albedo there.
            nasal = centre & (x > 0.)
            temporal = centre & (x < 0.)
            rgb = new[nasal, :3].mean(0)
            red = new[:, 0]-new[:, 1]
            self.assertTrue((rgb > old[nasal, :3].mean(0)+10.).all())
            self.assertGreater(red[nasal].mean(), red[temporal].mean()+2.)
            self.assertTrue(1.2 < rgb[0]/rgb[1] < 1.5)
            self.assertLess(new[upper, :3].mean(), new[lower, :3].mean())
            self.assertLess(new[lower, :3].mean(), new[centre, :3].mean())
            print('Nasal RGB before/after', np.round([old[nasal, :3].mean(0), rgb], 1))

    def test_triangle_gradients(self):
        # Bound contrast across actual edges, including the polar seam.
        sclera = np.zeros(len(self.saved['positions']), dtype=bool)
        for ids, r, *_ in self.globes():
            sclera[ids] = r >= 6.23-1.e-4
        faces = self.saved['triangles']
        tri = faces[sclera[faces].all(axis=1)]
        old, new = (np.ptp(layer['colors'][tri].astype(int), axis=1)
                    for layer in (self.saved, self.after))
        self.assertLessEqual(new[:, :3].max(), 18)
        self.assertLess(new[:, 3].max(), 15)
        self.assertLess(new[:, 3].max(), old[:, 3].max())
        print('Peak triangle RGBA spans', old.max(0), '->', new.max(0))


if __name__ == '__main__':
    unittest.main()
