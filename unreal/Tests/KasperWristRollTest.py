"""Regression for the hanging pose, independent of camera and rendering."""
import unittest

import numpy as np

import KasperBake
import KasperDigitGap
import KasperGather
import KasperHang
from KasperNailBed import _BEDS


def proportions(rest, p):
    """Stretch of every chord of each nail rim relative to the unposed hand."""
    metrics = []
    for boundary, _, _ in _BEDS:
        ids = np.asarray(boundary)
        a, b = np.triu_indices(len(ids), 1)
        lengths = [np.linalg.norm(x[ids[a]]-x[ids[b]], axis=1) for x in (rest, p)]
        scale = lengths[1]/lengths[0]
        metrics.append(dict(min_ratio=float(scale.min()), max_ratio=float(scale.max()),
                            span_mm=float(lengths[1].max())))
    return metrics


def span(p):
    # Span from index nail to little nail, projected on the frontal plane.
    centres = [p[list(ids)].mean(0) for ids, _, _ in _BEDS]
    return [float(abs(centres[i+1][0]-centres[i+4][0])) for i in (0, 5)]


class WristRoll(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperBake.KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        raw = KasperBake.KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.rest = raw['positions'].astype(float)*1000.
        b = KasperBake.fit_clothes(raw, head, standing=True)
        cls.body = KasperBake.KasperSkin.layout(KasperGather.fit(b))
        cls.body['colors'] = np.zeros((len(cls.body['positions']), 4), 'u1')
        cls.p = KasperHang.fit(cls.body)['positions'].astype(float)*1000.

    def test_rigid_rims(self):
        for i, plate in enumerate(proportions(self.rest, self.p)):
            with self.subTest(nail=i):
                self.assertGreater(plate['min_ratio'], .95)
                self.assertLess(plate['max_ratio'], 1.11)

    def test_visible_finger_fan(self):
        right, left = span(self.p)
        self.assertTrue(55. < right < 79.)
        self.assertTrue(40. < left < right)

    def test_adjacent_digits(self):
        gaps = KasperDigitGap.measure(self.p, self.body['triangles'])
        for hand in gaps.values():
            self.assertGreater(min(hand.values()), 1.4)
            self.assertTrue(6. < hand['thumb_index_mm'] < 13.)

    def test_gap_edges(self):
        a = np.array([[[0., 0., 0.], [2., 0., 0.], [0., 2., 0.]]])
        for offset, expected in [([0., 0., 2.], 2.), ([4., 0., 0.], 2.), ([.5, .5, 0.], 0.)]:
            self.assertAlmostEqual(KasperDigitGap._distance(a, a+offset), expected)
        b = np.array([[[.1, .1, -1.], [.1, .1, 1.], [0., 0., 1.]]])
        self.assertEqual(KasperDigitGap._distance(a, b), 0.)


if __name__ == '__main__':
    unittest.main()
