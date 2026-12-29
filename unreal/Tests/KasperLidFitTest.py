"""Check the exported blink, including intervals between frame samples."""
from pathlib import Path
import unittest
from unittest.mock import patch

import numpy as np

import KasperBake
import KasperHead
import KasperLidFit
from KasperLidScan import decode, deltas, envelope, _min_cubic


class LidFitTest(unittest.TestCase):
    def test_minimum(self):
        # An inversion entirely between two 1/256 samples, a cubic with
        # two extrema, and constant and linear degeneracies.
        x = 24.5/256.
        a, b, c, d = np.array([[0., 1., -2*x, x*x-1.e-7], [1., -1.5, .48, 0.],
                               [0., 0., 0., .2], [0., 0., -.5, .4]]).T
        np.testing.assert_allclose(_min_cubic(a, b, c, d), [-1.e-7, -.064, .2, -.1], atol=1.e-12)

    def test_both_outfits(self):
        for grey in (False, True):
            with self.subTest(melange=grey):
                raw, report, _, _ = KasperBake.assemble(Path('../ppl'), False, melange=grey)
                face = decode(raw)['Face']
                stats = envelope(face)
                self.assertGreater(stats['min_signed_double_area_mm2'], 1.e-5)
                self.assertGreater(stats['min_tangent_projection'], .2599)
                self.assertEqual(stats['opposed_corners'], 0)
                self.assertEqual(report['Face']['triangles'], 35776)
                v, tri, _ = face
                self.assertEqual(len(v), 18326)
                dp, dn = deltas(face)
                for copy, src in enumerate((87, 6131, 9336, 15220), start=len(v)-4):
                    for k in (src, copy):
                        self.assertEqual(np.sum(tri == k), 4)
                    np.testing.assert_array_equal(v[copy], v[src])
                    np.testing.assert_array_equal(dp[copy], dp[src])
                    self.assertGreater(np.linalg.norm(dn[copy]-dn[src]), .1)
                self.assertGreater(np.linalg.norm(v['n']+.5*dn, axis=1).min(), .29)
                print('Grey' if grey else 'Red', stats)

    def test_reference(self):
        with patch.object(KasperLidFit, 'fit', side_effect=AssertionError):
            raw, _, _, _ = KasperBake.assemble(Path('../ppl'), True)
        self.assertEqual(len(decode(raw)['Face'][0]), 18322)

    def test_input_topology(self):
        # An inconsistent closed mesh must fail before generating any copies.
        head = KasperHead.decode('../ppl/kasper_cine.json')
        head['colors'] = np.zeros((len(head['positions']), 4), dtype='u1')
        closed = dict(head, triangles=head['triangles'][::-1])
        with self.assertRaisesRegex(ValueError, 'Inconsistent eyelid topology'):
            KasperBake.pack('Face', head, closed, fit_lids=True)

    def test_near_pole(self):
        n, t, _ = np.eye(3)
        for height in (-.8, 0., .1, .9):
            end = n*height+t*np.sqrt(1.-height**2)
            safe = KasperLidFit._limit(n, end, t)
            self.assertAlmostEqual(np.linalg.norm(safe), 1.)
            self.assertAlmostEqual(n@safe, height)
            arc = KasperLidFit._unit(n+np.linspace(0., 1., 1001)[:, None]*(safe-n))
            self.assertGreater(np.linalg.norm(np.cross(arc, t), axis=1).min(), .2599)
            if height == .9:
                np.testing.assert_array_equal(safe, end)


if __name__ == '__main__':
    unittest.main()
