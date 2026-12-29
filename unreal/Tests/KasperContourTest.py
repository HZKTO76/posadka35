"""Regression checks for the two Kasper face endpoints and the shared atlas."""
import unittest

import numpy as np
from PIL import Image

import KasperBake
import KasperComplexion
import KasperEyes
import KasperHead
from KasperStanceTest import crossings


def _sample(image, coords):
    c = np.asarray(image, dtype='f4')
    uv = coords*image.size-.5
    x, y = uv.astype(int).T
    u, v = (uv-uv.astype(int)).T[:, :, None]
    return ((1-v)*((1-u)*c[y, x]+u*c[y, x+1])+v*((1-u)*c[y+1, x]+u*c[y+1, x+1]))


def _normals(face):
    a, b, c = face['positions'][face['triangles']].astype(float).transpose(1, 0, 2)
    n = np.cross(b-a, c-a)
    area = np.linalg.norm(n, axis=1)
    return n/area[:, None], area


class ContourTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        path = '../ppl/kasper_cine.json'
        smile = dict(smileL=.16, smileR=.13)
        head = KasperHead.portrait(KasperHead.decode(path, smile))
        shut = KasperHead.portrait(KasperHead.decode(path, dict(smile, blinkL=1., blinkR=1.)))
        cls.before = head, KasperEyes.close_lids(head, shut)
        cls.contour = KasperBake._margins(KasperHead.decode(path, smile),
                                          KasperHead.decode(path, dict(smile, blinkL=1., blinkR=1.)))
        cls.after = KasperBake.expressions(path)

    def test_topology_and_contour(self):
        for src, dst in zip(self.before, self.after):
            for key in ('triangles', 'joints', 'weights', 'source_vertex', 'source_uv'):
                np.testing.assert_array_equal(src[key], dst[key])
        # Guard the original contour deformation before the contact pass.
        # The latter deliberately turns folded edges away from the old
        # direction. Its final winding is checked in KasperContactTest.
        for src, dst in zip(self.before, self.contour):
            n, a = _normals(src)
            m, b = _normals(dst)
            self.assertGreater((n*m).sum(1).min(), .35)
            self.assertGreater((b/a).min(), .39)
            self.assertLess((b/a).max(), 1.6)
            mm = (dst['positions']-src['positions'])*1000.
            self.assertTrue(6. < abs(mm[:, 0]).max() < 7.)
            self.assertTrue(16. < mm[:, 2].max() < 18.)

    def test_no_new_crossings(self):
        for src, dst in zip(self.before, self.after):
            old = set(map(tuple, crossings(src)))
            new = set(map(tuple, crossings(dst)))
            self.assertFalse(new-old, len(new-old))
            self.assertFalse(new, len(new))

    def test_mouth_chart(self):
        src, dst = self.before[0], self.after[0]
        uv = dst['uv']
        np.testing.assert_array_equal(uv, self.after[1]['uv'])
        mouth = dst['source_uv'][:, 1] > .86
        np.testing.assert_array_equal(uv[~mouth], src['uv'][~mouth])
        x, y = (uv*KasperComplexion.SIZE).T
        tile = (x > 590) & (x < 864) & (y > 3360) & (y < 4032)
        np.testing.assert_array_equal(mouth, tile)
        a, b, c = uv[dst['triangles']].transpose(1, 0, 2)
        det = (b[:, 0]-a[:, 0])*(c[:, 1]-a[:, 1])-(b[:, 1]-a[:, 1])*(c[:, 0]-a[:, 0])
        self.assertGreater(np.min(abs(det)), 1.e-12)

    def test_seam(self):
        head = self.after[0]
        uv, src = head['uv'], head['source_vertex']
        jaw = np.flatnonzero(uv[:, 1] < .80)
        neck = np.flatnonzero((uv[:, 1] > .82) & (uv[:, 0] > .42))
        ids, a, b = np.intersect1d(src[jaw], src[neck], return_indices=True)
        self.assertEqual(len(ids), 96)
        # Use a contrasting base to reveal even single unblended pixels.
        sheets = [Image.new('RGB', size, '#231b07') for size in
                  (KasperComplexion.SIZE, KasperComplexion.SIZE, (1024, 2048))]
        KasperComplexion.finish(head, sheets)
        for sheet in sheets:
            delta = _sample(sheet, uv[jaw[a]])-_sample(sheet, uv[neck[b]])
            self.assertLess(abs(delta).max(), .5)
