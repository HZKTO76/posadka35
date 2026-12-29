"""Check the lip corner shading on each P35H outfit at both blink extrema."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperJaw
import KasperLip
import KasperMidface


class LipShadeTest(unittest.TestCase):
    def test_corner_normals(self):
        source = KasperBake.expressions('../ppl/kasper_cine.json')
        for grey in (True, False):
            jaw = [KasperJaw.fit(h, grey) for h in source]
            for pose in KasperAperture.fit(*jaw):
                head = pose if grey else KasperMidface.fit(pose)
                head['normals'].flags.writeable = False
                fixed = KasperLip.shade(head)
                for key in head:
                    if key != 'normals':
                        self.assertIs(head[key], fixed[key])
                np.testing.assert_array_equal(fixed['normals'], KasperLip.shade(fixed)['normals'])
                tri = head['triangles']
                a, b, c = head['positions'][tri].astype(float).transpose(1, 0, 2)
                face = KasperLip._unit(np.cross(b-a, c-a))
                x, y, z = a.T
                mouth = (abs(y-1.604) < .012) & (abs(x) < .04) & (z > .135)
                old, new = [np.sum(face[:, None]*m['normals'][tri], axis=2) for m in (head, fixed)]
                np.testing.assert_array_equal(new[~mouth], old[~mouth])
                self.assertEqual((old[mouth] <= 0.).sum(), 25)
                self.assertGreater(new[mouth].min(), 0.)
                self.assertGreater(new.mean(1).min(), .07)
                self.assertEqual(np.count_nonzero((head['normals'] != fixed['normals']).any(1)), 11)


if __name__ == '__main__':
    unittest.main()
