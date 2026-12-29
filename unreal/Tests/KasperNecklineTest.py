"""Clearance and surface checks on the scooped red tee with its actual body and head."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperBody
import KasperJaw
import KasperMidface
import KasperNeckline
import KasperSkin
import KasperSling
import KasperStubble
import KasperTension
from KasperContoursScan import _cut, _front, _normals, _turn
from KasperCurbTest import _surface
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class NecklineTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        poses = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.head, lid = map(KasperMidface.fit, KasperAperture.fit(*map(KasperJaw.fit, poses)))
        source = KasperBody.decode('../ppl/kasper.json', float(cls.head['cut'][0]))
        cls.cloth = KasperTension.fit(KasperBake.fit_clothes(source, cls.head))
        for mesh in (cls.head, lid, cls.cloth):
            for value in mesh.values():
                if isinstance(value, np.ndarray):
                    value.flags.writeable = False
        cls.open, cls.shut = map(KasperNeckline.throat, (cls.head, lid))
        cls.body = KasperNeckline.collar(cls.cloth)

    def test_seams(self):
        self.assertIs(self.body['cloth_positions'], self.cloth['positions'])
        for old, new in ((self.head, self.open), (self.cloth, self.body)):
            for channel in ('uv', 'triangles', 'joints', 'weights'):
                np.testing.assert_array_equal(old[channel], new[channel])
            p, q = [m['positions'] for m in (old, new)]
            _, first, ids = np.unique(p, axis=0, return_index=True, return_inverse=True)
            np.testing.assert_array_equal(q, q[first[ids.ravel()]])
            fixed = (p[:, 1] >= 1.546) | (p[:, 1] < 1.345) | (p[:, 2] <= .026)
            np.testing.assert_array_equal(q[fixed], p[fixed])
            tri = new['triangles']
            changed = (q != p).any(1)[tri].any(1)
            n, area = _normals(q.astype(float)*1000., tri[changed])
            self.assertGreater(area.min(), .01)
            dot = (n[:, None]*new['normals'][tri[changed]]).sum(2)
            self.assertGreater(dot.min(), .14)
            self.assertEqual(len(crossings(new)), 0)
            print('Moved triangles, min area mm² and corner dot', changed.sum(), area.min(), dot.min())

    def test_fold(self):
        face = _surface(self.open)
        y = np.arange(1460., 1551.)
        lo, hi = face[:, :, 1].min(1), face[:, :, 1].max(1)
        for x in (-60., -25., 0., 25., 60.):
            z = np.array([_front(_cut(face[(lo <= h) & (hi > h)], h), x) for h in y])
            bend = _turn(y, z, 6)
            self.assertLess(bend['degrees'], 76.)
            if x == 0.:
                self.assertGreater(bend['degrees'], 46.)
                self.assertGreater(z[y == 1486.].item()-z[y == 1498.].item(), 4.)
            print('Sagittal section X mm', x, bend)

    def test_contact(self):
        skin = _surface(self.open)
        zone = self.open['positions'][:, 1] < 1.60
        for key in ('positions', 'normals'):
            np.testing.assert_array_equal(self.open[key][zone], self.shut[key][zone])
        shirt = KasperSkin.layout(self.body)
        cotton, sling = _surface(shirt), _surface(KasperSling.build(shirt))
        gap = _clearance(skin, cotton, 1., vertex_edges=True)
        tension = _clearance(sling, cotton, 1.5, vertex_edges=True)
        self.assertGreater(gap, .5)
        self.assertGreater(tension, .75)
        self.assertGreater(_clearance(sling, skin, 5.), 3.)
        hairs = KasperStubble.build(self.open, bind=self.head)
        original = KasperStubble.build(self.head)
        for attr in ('surface', 'barycentric', 'colors'):
            np.testing.assert_array_equal(original[attr], hairs[attr])
        fixed = original['positions'][:, 1] > 1.56
        np.testing.assert_array_equal(original['positions'][fixed], hairs['positions'][fixed])
        tips = _surface(hairs)
        growth = tips[:, 2:]-tips[:, :2]
        tips[:, :2] += .15*growth/np.linalg.norm(growth, axis=2, keepdims=True)
        stubble = _clearance(tips, skin, .25, vertex_edges=True)
        self.assertGreater(stubble, .012)
        print('Skin to cotton, sling to cotton, stubble to skin (mm)', gap, tension, stubble)


if __name__ == '__main__':
    unittest.main()
