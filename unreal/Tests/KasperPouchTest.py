"""Rear pouch, seams and metal pull on the fitted P35H, dimensions in mm."""
import unittest

import numpy as np
from PIL import Image

import KasperBake
import KasperBody
import KasperPouch
import KasperSkin
import KasperSling
import KasperWebbing
from KasperSpecsTest import _clearance
from KasperStanceTest import crossings


def _mesh(part):
    return part['positions'].astype(float)[part['triangles']]*1000.


class PouchTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head, _ = KasperBake.expressions('../ppl/kasper_cine.json')
        decoded = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = KasperSkin.layout(KasperBake.fit_clothes(decoded, head))
        cls.strap = KasperSling.build(cls.body)
        cls.shell, cls.slider = KasperPouch.build(cls.strap)

    def test_clearance(self):
        pad, tab = _mesh(self.shell), _mesh(self.slider)
        runner = self.slider['triangles'].min(1) < 50
        self.assertEqual(runner.sum(), 96)
        distances = [_clearance(a, b, 2.) for a, b in
                     [(pad, _mesh(self.body)), (pad, _mesh(self.strap)), (tab, pad),
                      (tab[runner], tab[~runner])]]
        print('Pouch to body, webbing, runner to shell, pull to runner mm >=', *distances)
        self.assertGreater(min(distances[:2]), .5)
        self.assertGreater(min(distances[2:]), .08)
        self.assertLess(np.linalg.norm(tab[runner].reshape(-1, 3)[:, None, :] -
                                      np.unique(tab[~runner].reshape(-1, 3), axis=0), axis=2).min(), 1.)
        # Both shells are in the intended order and behind the shoulder.
        self.assertLess(pad[:, :, 2].max(), -90.)
        self.assertGreater(pad[:, :, 1].min(), 1020.)
        self.assertLess(pad[:, :, 1].max(), 1400.)

    def test_closed_components(self):
        for m, euler in ((self.shell, 2), (self.slider, 2)):  # solid runner + toroidal pull
            _, weld = np.unique(m['positions'], axis=0, return_inverse=True)
            f = weld.ravel()[m['triangles']]
            edge = np.column_stack((f.ravel(), np.roll(f, -1, 1).ravel()))
            self.assertEqual(len(edge), len(np.unique(edge, axis=0)))
            np.testing.assert_array_equal(np.unique(edge, axis=0), np.unique(edge[:, ::-1], axis=0))
            self.assertEqual(len(np.unique(f))-len(edge)//2+len(f), euler)
            self.assertEqual(len(crossings(m)), 0)
            a, b, c = _mesh(m).transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            size = np.linalg.norm(n, axis=1)
            self.assertGreater(size.min(), .15)
            normal = m['normals'][m['triangles']].mean(1)
            self.assertGreater(((n/size[:, None])*normal).sum(1).min(), .68)
        self.assertTrue((self.slider['uv'][:, 0] == -1.).all())
        self.assertTrue((self.slider['joints'][:, 0] == 4).all())
        self.assertLess(len(self.slider['triangles'])+len(self.shell['triangles']), 11000)

    def test_atlas(self):
        size = KasperSkin.SIZE
        x0, y0, x1, y1 = KasperPouch.BOX
        uv = self.shell['uv']
        xy = uv*size
        self.assertTrue(((xy > (x0+8, y0+8)) & (xy < (x1-8, y1-8))).all())
        self.assertGreater((self.strap['uv'][:, 0]*size[0]).min(), x1+16)
        for kind in ('f4', 'f2'):
            a, b, c = uv.astype(kind).astype(float)[self.shell['triangles']].transpose(1, 0, 2)
            i, j = b-a, c-a
            det = i[:, 0]*j[:, 1]-i[:, 1]*j[:, 0]
            self.assertGreater(np.abs(det).min(), 1.e-8)
            self.assertTrue((det[:len(det)//2] > 0).all() and (det[len(det)//2:] < 0).all())
        source = KasperWebbing.finish(self.body, Image.new('RGB', size), Image.new('RGB', size))
        color, normal = KasperPouch.finish(self.body, *source)
        affected = np.zeros(size[::-1], bool)
        affected[y0:y1, x0:x1] = True
        for prev, new in zip(source, (color, normal)):
            np.testing.assert_array_equal(np.array(prev)[~affected], np.array(new)[~affected])
        slopes = np.array(normal)[affected]/127.5-1.
        np.testing.assert_allclose(np.linalg.norm(slopes, axis=1), 1., atol=.007)
        self.assertGreater(np.std(slopes[:, 1]), .04)
        with self.assertRaisesRegex(ValueError, 'Occupied'):
            KasperPouch.finish(self.shell, *source)


if __name__ == '__main__':
    unittest.main()
