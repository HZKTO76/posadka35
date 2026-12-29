"""Run from unreal/ with PYTHONPATH=Tests:Content/Python/Kasper."""
import unittest

import numpy as np

import KasperExpression
import KasperEyes
import KasperHead
import KasperIris


class IrisTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.info = KasperHead.decode('../ppl/kasper_cine.json')['eyes']
        eyes = KasperEyes.build(cls.info)
        cls.before = KasperExpression.tint(eyes, cls.info)
        cls.saved = {k: a.copy() for k, a in cls.before.items()}
        cls.after = KasperIris.fit(cls.before, cls.info)

    def globes(self):
        for i, centre in enumerate(self.info['centers']):
            m = self.after['joints'][:, 0] == 25+i
            d = (self.after['positions'][m].astype(float)-centre)*1000.
            axis = self.after['normals'][m][0]
            r = np.linalg.norm(np.cross(d, axis), axis=1)
            yield r, self.before['colors'][m].astype(float), self.after['colors'][m].astype(float)

    def test_only_vertex_colour_changes(self):
        again = KasperIris.fit(self.before, self.info)
        self.assertEqual(self.before.keys(), self.after.keys())
        self.assertEqual(self.after['colors'].dtype, np.uint8)
        self.assertFalse(np.shares_memory(self.before['colors'], self.after['colors']))
        for k in self.saved:
            np.testing.assert_array_equal(self.before[k], self.saved[k])
            np.testing.assert_array_equal(self.after[k], again[k])
            if k != 'colors':
                np.testing.assert_array_equal(self.after[k], self.saved[k])

    def test_pupil_and_rim(self):
        for r, old, new in self.globes():
            np.testing.assert_array_equal(new[r < 2.15, :3], 1.)
            collar = new[(r > 2.8) & (r < 3.6), :3].mean(0)
            body = new[(r > 3.8) & (r < 4.9), :3].mean(0)
            rim = new[(r > 5.4) & (r < 5.8), :3].mean(0)
            self.assertTrue((collar > body).all() and (body > rim).all())
            self.assertTrue(body[0] > body[1] > body[2])
            lift = new[:, 0]-old[:, 0]
            self.assertTrue(5. < lift[(r > 3.8) & (r < 4.9)].mean() < 10.)
            print('Collarette, stroma, limbus RGB bytes', np.round([collar, body, rim], 1))

    def test_individual_fibres(self):
        patterns = []
        for r, old, new in self.globes():
            circle = abs(r-3.94) < .01
            lift = new[circle, 0]-old[circle, 0]
            self.assertGreater(lift.std(), 1.)
            patterns.append(lift)
        self.assertLess(abs(np.corrcoef(*patterns)[0, 1]), .9)

    def test_no_fixed_glints(self):
        for r, _, new in self.globes():
            # Uniform wet cornea over both the aperture and the iris.
            self.assertEqual(np.ptp(new[r < 5.9, 3]), 0.)
            self.assertTrue(.09 < new[0, 3]/255. < .17)
            self.assertGreater(new[r > 8.5, 3].min(), new[0, 3])
            self.assertLess(new[r < 5.8, :3].max(), 55.)
            self.assertLess(new[r < 5.8, 2].max(), 12.)

    def test_nasal_flush(self):
        for i, (r, old, new) in enumerate(self.globes()):
            # Compare opposite ends of the same rings in the exposed strip.
            m = self.after['joints'][:, 0] == 25+i
            u, v = self.after['uv'][m].T-.5
            strip = (abs(v) < .04) & (r > 9.) & (r < 11.5)
            nasal = np.sign(self.info['centers'][i, 0])*u < 0.
            loss = (old[:, 1]-new[:, 1])/old[:, 1]
            self.assertGreater(loss[strip & nasal].mean(), loss[strip & ~nasal].mean()+.025)
            self.assertLess(loss[strip].max(), .18)


if __name__ == '__main__':
    unittest.main()
