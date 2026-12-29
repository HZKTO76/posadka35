"""Load the red P35H garment before fitting the neckline and moving its chain."""
import unittest

import numpy as np
from PIL import Image

import KasperAperture
import KasperBake
import KasperBody
import KasperCloth
import KasperJaw
import KasperMidface
import KasperSling
import KasperTension
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class TensionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        poses = KasperBake.expressions('../ppl/kasper_cine.json')
        head = KasperMidface.fit(KasperAperture.fit(*map(KasperJaw.fit, poses))[0])
        body = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.before = KasperBake.fit_clothes(body, head)
        for values in cls.before.values():
            values.flags.writeable = False
        cls.after = KasperTension.fit(cls.before)
        cls.p, cls.q = (m['positions'].astype(float)*1000. for m in (cls.before, cls.after))
        cls.faces = cls.before['triangles']
        cls.moved = (cls.p != cls.q).any(1)
        cls.patch = cls.faces[cls.moved[cls.faces].any(1)]

    def test_binding(self):
        for name in self.before:
            if name not in ('positions', 'normals'):
                np.testing.assert_array_equal(self.before[name], self.after[name])
        x, y, z = self.p.T
        side = (self.p-KasperSling.CENTRE)@KasperSling.ACROSS
        fixed = (~KasperCloth._shirt(self.before) | (y >= 1470.) | (y < 1328.) |
                 (z <= 66.) | (abs(x) > 289.) | (abs(side) <= 25.))
        np.testing.assert_array_equal(self.p[fixed], self.q[fixed])
        _, first, ids = np.unique(self.p, axis=0, return_index=True, return_inverse=True)
        np.testing.assert_array_equal(self.q, self.q[first[ids.ravel()]])
        # Raised and recessed sections must remain on both sides of the
        # strap as well as on the unloaded shoulder.
        dz = self.q[:, 2]-z
        for region in ((side < -30.) & (x > -115.), x < -115., side > 30.):
            self.assertGreater((dz[region] > 1.25).sum(), 80)
            self.assertGreater((dz[region] < -1.25).sum(), 25)
        shift = np.linalg.norm(self.p-self.q, axis=1)
        print('Shoulder vertices, triangles, max mm', self.moved.sum(), len(self.patch), shift.max())
        self.assertLess(shift.max(), 5.5)

    def test_normals(self):
        def faces(points):
            a, b, c = points[self.patch].transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            size = np.linalg.norm(n, axis=1)
            return n/size[:, None], size

        n, before = faces(self.p)
        m, after = faces(self.q)
        self.assertGreater((n*m).sum(1).min(), .84)
        self.assertGreater((after/before).min(), .85)
        self.assertLess((after/before).max(), 1.32)
        corners = self.after['normals'][self.patch]
        self.assertGreater((m[:, None]*corners).sum(2).min(), .88)
        np.testing.assert_allclose(np.linalg.norm(corners, axis=2), 1., atol=2.e-7)

    def test_contacts(self):
        self.assertEqual(len(crossings(self.after)), 0)
        other = self.faces[~KasperCloth._shirt(self.after)[self.faces[:, 0]]]
        self.assertGreater(_clearance(self.q[other], self.q[self.patch], 6.), 5.)
        old = KasperSling.build(self.before)
        new = KasperSling.build(self.after)
        drift = np.linalg.norm(old['positions']-new['positions'], axis=1)*1000.
        strip = new['positions'].astype(float)[new['triangles']]*1000.
        gap = _clearance(strip, self.q[self.faces], 1.5)
        local = _clearance(strip, self.q[self.patch], 2.)
        print('Sling drift and clearance, whole shirt and folds, mm', drift.max(), gap, local)
        self.assertLess(drift.max(), .05)
        self.assertGreater(gap, .75)
        self.assertGreater(local, 1.)

    def test_maps(self):
        blank = [Image.new('RGB', (2240, 1136), c) for c in ((199, 76, 44), (128, 128, 255))]
        color, normal = KasperTension.finish(self.after, *blank)
        panels = self.faces[KasperCloth._shirt(self.after)[self.faces[:, 0]]][:85616]
        xyz = KasperCloth.chart_positions(self.after, panels, (418, 0, 1767, 583))*1000.
        for old, new in zip(blank, (color, normal)):
            changed = (np.asarray(old) != np.asarray(new)).any(2)
            self.assertGreater(changed.sum(), 6500)
            self.assertFalse(changed[583:].any() or changed[:, :418].any() or changed[:, 1767:].any())
            self.assertFalse(changed[270:293, 460:1350].any())
            x, y, z = xyz[changed[:583, 418:1767]].T
            from KasperCollar import _neckline
            from scipy.spatial import cKDTree
            ring = _neckline(dict(self.after, triangles=panels))
            distance = cKDTree(self.q[ring]).query(xyz[changed[:583, 418:1767]])[0]
            folds = (y < 1470.) & (y > 1328.) & (z > 66.) & (abs(x) < 289.)
            self.assertTrue((folds | (distance < 42.)).all())
            self.assertGreater((distance < 21.).sum(), 900)
        vectors = np.asarray(normal)/127.5-1.
        self.assertGreater(vectors[:, :, 2].min(), .94)
        np.testing.assert_allclose(np.linalg.norm(vectors, axis=2), 1., atol=.007)


if __name__ == '__main__':
    unittest.main()
