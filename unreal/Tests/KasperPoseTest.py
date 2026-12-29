"""Regress the final fitted mesh separately from the source topology and animation controls."""
from pathlib import Path
import unittest
import numpy as np
import KasperBake
import KasperBody
import KasperCollarTest
import KasperEyes
import KasperGroom
import KasperGroomTest
import KasperHead
import KasperSpecs
import KasperSpecsTest
import KasperStanceTest


class PoseTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pose = {'smileL': .16, 'smileR': .13}
        path = Path('../ppl/kasper_cine.json')
        cls.head = KasperHead.portrait(KasperHead.decode(path, pose))
        blink = KasperHead.portrait(KasperHead.decode(path, dict(pose, blinkL=1., blinkR=1.)))
        cls.shut = KasperEyes.close_lids(cls.head, blink)

    def test_groom(self):
        for group in ('scalp', 'brow', 'beard'):
            KasperGroomTest.inspect(self.head, group, True, refine=group != 'brow')

    def test_fitted_eyes(self):
        glasses = KasperSpecs.build(self.head)
        tris = glasses['triangles']
        mesh = glasses['positions'][tris].astype('f8')*1000.
        lens = np.all(glasses['colors'][tris[:, 0]] == KasperSpecs._LENS, axis=1)
        globe = KasperEyes.build(self.head['eyes'])
        lashes, blink = KasperGroom.lash_pair(self.head, self.shut)
        for t in np.linspace(0., 1., 9):
            surface = (1.-t)*self.head['positions']+t*self.shut['positions']
            pose = dict(self.head, positions=surface)
            hair = dict(lashes, positions=(1.-t)*lashes['positions']+t*blink['positions'])
            if t in (0., .5, 1.):
                skin = surface[pose['triangles']]*1000.
                d = KasperSpecsTest._clearance(mesh[lens], skin, 6.)
                print('final blink', t, 'lens lower bound mm', d)
                self.assertGreater(d, 5.)
                self.assertGreater(KasperSpecsTest._clearance(mesh, skin, .9), .05)
            self.assertFalse(KasperGroomTest.hits(pose, hair).any())
            self.assertFalse(KasperGroomTest.hits(globe, hair).any())

    def test_final_clothes(self):
        body = KasperBody.decode('../ppl/kasper.json')
        fitted = KasperBake.fit_clothes(body, self.head)
        pairs = KasperStanceTest.crossings(fitted)
        print('Post-fit body crossings', len(pairs))
        self.assertEqual(len(pairs), 0)
        self.assertFalse(KasperCollarTest._contacts(self.head, fitted).any())
        p, x, shirt, throat, face = KasperCollarTest._surfaces(self.head, fitted)
        distance = KasperSpecsTest._clearance(x[face]*1000., p[shirt]*1000., 2.)
        print('Final collar clearance mm', distance)
        self.assertGreater(distance, .6)


if __name__ == '__main__':
    unittest.main()
