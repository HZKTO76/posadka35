"""Repeat the link, wire and clearance checks on the red collar and throat."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperBody
import KasperCurb
import KasperCurbTest
import KasperJaw
import KasperMidface
import KasperNeckline
import KasperSkin
import KasperTension


class NeckChainTest(KasperCurbTest.CurbTest):
    @classmethod
    def setUpClass(cls):
        source = KasperBake.expressions('../ppl/kasper_cine.json')
        poses = KasperAperture.fit(*map(KasperJaw.fit, source))
        head, lid = map(KasperMidface.fit, poses)
        base = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        shirt = KasperTension.fit(KasperBake.fit_clothes(base, head))
        cls.body = KasperSkin.layout(KasperNeckline.collar(shirt))
        cls.head, cls.lid = map(KasperNeckline.throat, (head, lid))
        cls.mesh = KasperCurb.build(cls.head, cls.body, scooped=True)
        cls.links = cls.mesh['positions'].astype(float).reshape(112, 14, 6, 3)*1000.
        cls.faces = KasperCurbTest._surface(cls.mesh)

    def test_tuck(self):
        # The low point follows the strap side, not the centre of the neck.
        centres = self.links.mean((1, 2))
        x, y, _ = centres[centres[:, 1].argmin()]
        self.assertTrue(30. < x < 60. and 1455. < y < 1466.)
        self.assertTrue(4. < centres[0, 1]-y < 11.)
        front = centres[:, 2] > 42.
        cotton = self.body['kind'][self.body['triangles'][:, 0]] == 1
        covered = KasperCurbTest._hidden(centres, KasperCurbTest._surface(self.body)[cotton])
        self.assertTrue(covered[0])
        self.assertTrue(18 <= np.sum(front & covered) <= 26)
        self.assertEqual(np.count_nonzero(covered != np.roll(covered, 1)), 2)
        print('Lowest link X/Y mm', round(x, 3), round(y, 3), 'front centres covered',
              np.sum(front & covered), '/', front.sum())


if __name__ == '__main__':
    unittest.main()
