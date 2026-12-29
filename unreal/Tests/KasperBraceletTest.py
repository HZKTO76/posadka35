"""Standing mirror portrait. Run in unreal/ with PYTHONPATH=Content/Python/Kasper."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperBracelet
import KasperGather
import KasperHang
import KasperHead
import KasperSkin
from KasperChainTest import _nearest
from KasperSeatProjection import project
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


class BraceletTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        raw = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = KasperHang.fit(KasperSkin.layout(KasperGather.fit(KasperBake.fit_clothes(raw, head, standing=True))))
        for value in cls.body.values():
            value.flags.writeable = False
        cls.mesh = KasperBracelet.build(cls.body)
        cls.p = cls.mesh['positions'].astype(float)*1000.
        cls.faces = cls.p[cls.mesh['triangles']]
        cls.beads = cls.p[:-640].reshape(32, 15, 18, 3)
        cls.cord = cls.p[-640:].reshape(64, 10, 3)

    def test_detail(self):
        m = self.mesh
        again = KasperBracelet.build(self.body)
        for key, values in m.items():
            self.assertTrue(np.isfinite(values).all())
            np.testing.assert_array_equal(again[key], values)
        raw, stats = KasperBake.pack('Teeth', m)
        self.assertEqual(stats, dict(vertices=9280, triangles=18560, blink=0))
        self.assertTrue((m['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((m['weights'] == [255, 0, 0, 0]).all())
        self.assertTrue((m['uv'] >= 0.).all())
        self.assertTrue((m['colors'][:, :3] <= 7).all())
        # Beads use polished stone on the outer face, with a matte cord.
        gloss = m['colors'][:-640, 3].reshape(32, 15, 18)[:, 7]
        self.assertTrue(((gloss > 38) & (gloss < 75)).all())
        self.assertTrue((m['colors'][-640:, 3] > 150).all())
        print('Bracelet packed bytes including section header', len(raw))

    def test_geometry(self):
        f, n = self.mesh['triangles'], self.mesh['normals']
        a, b, c = self.faces.transpose(1, 0, 2)
        cross = np.cross(b-a, c-a)
        size = np.linalg.norm(cross, axis=1)
        np.testing.assert_allclose(np.linalg.norm(n, axis=1), 1., rtol=0., atol=2.e-7)
        dot = np.einsum('ij,ikj->ik', cross/size[:, None], n[f])
        self.assertGreater(size.min()*.5, .04)
        self.assertGreater(dot.min(), .8)
        # Every bore, shoulder and connecting span is closed and oriented.
        i, j = f.ravel(), np.roll(f, 1, axis=1).ravel()
        forward, back = i*len(n)+j, j*len(n)+i
        self.assertEqual(len(np.unique(forward)), len(forward))
        np.testing.assert_array_equal(np.sort(forward), np.sort(back))
        self.assertEqual(len(crossings(self.mesh)), 0)
        print('Minimum triangle area mm², corner dot', size.min()*.5, dot.min())

    def test_thread(self):
        # Every stone has its own centre plane. The rubber centreline
        # must cross each disk once inside the bore, not just pass nearby.
        beads = self.beads
        centre = beads.mean((1, 2))
        normal = beads[:, -1].mean(1)-beads[:, 0].mean(1)
        line = self.cord.mean(1)
        distance = np.einsum('ijk,ik->ij', line-centre[:, None], normal)
        end = np.roll(distance, -1, axis=1)
        i, j = np.nonzero((distance > 0.) != (end > 0.))
        t = distance[i, j]/(distance[i, j]-end[i, j])
        hit = line[j]+t[:, None]*(np.roll(line, -1, axis=0)[j]-line[j])
        inside = np.linalg.norm(hit-centre[i], axis=1) < 1.3
        np.testing.assert_array_equal(np.bincount(i[inside], minlength=32), np.ones(32))
        gap = _clearance(self.faces[:-1280], self.faces[-1280:], .5, vertex_edges=True)
        self.assertGreater(gap, .12)
        # Disjoint bounding spheres protect all pairs, including the closure.
        radius = np.linalg.norm(beads-centre[:, None, None], axis=3).max((1, 2))
        self.assertTrue(((radius > 4.9) & (radius < 5.4)).all())
        i, j = np.triu_indices(32, 1)
        away = np.linalg.norm(centre[i]-centre[j], axis=1)-radius[i]-radius[j]
        self.assertGreater(away.min(), .08)
        print('Diameter mm, cord and stone gaps at least mm', 2.*radius.mean(), gap, away.min())

    def test_fit(self):
        v, f = self.body['positions'].astype(float)*1000., self.body['triangles']
        gap = _clearance(self.faces, v[f], 1., vertex_edges=True)
        self.assertGreater(gap, .1)
        # Include every articulated wrist triangle on this side, even at
        # the hand UV seam. Test contact on every bead independently.
        arm = (np.isin(self.body['joints'], (10, 11)) & (self.body['weights'] > 0)).any(1)
        wrist = v[f[(arm & (self.body['kind'] == 0))[f].all(1)]]
        low, high = wrist.min(1), wrist.max(1)
        distances = []
        for stone in self.beads.reshape(32, -1, 3):
            nearby = (low <= stone.max(0)+1.) & (high >= stone.min(0)-1.)
            self.assertTrue(nearby.all(1).any())
            distances.append(_nearest(stone, wrist[nearby.all(1)]))
        self.assertLess(max(distances), .45)
        # The torso camera of KasperRamenPreview sees the accessory on
        # the left of the image as in the mirror reference.
        camera = ((1.88, -.031, 1.56), (.112, .0, 1.236), 52, 830, 1010)
        xy = project(self.p, camera)
        self.assertTrue((self.p[:, 0] < -245.).all())
        self.assertTrue(((xy > [80., 730.]) & (xy < [250., 820.])).all())
        print('Body clearance and largest per-bead gap upper bound mm', gap, max(distances))


if __name__ == '__main__':
    unittest.main()
