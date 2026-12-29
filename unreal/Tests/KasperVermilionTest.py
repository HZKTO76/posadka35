"""Check lip colour, height derivatives and roughness in the shared bind frame."""
import unittest

import numpy as np

import KasperVermilion


class VermilionTest(unittest.TestCase):
    def chart(self, pitch):
        x, y = np.meshgrid(np.arange(-37., 37., pitch), np.arange(1640., 1583., -pitch))
        z = 162.+16.*np.exp(-.04*(y-1623.)**2)
        points = np.stack((x, y, z), axis=-1).astype('f4')
        values = [np.zeros_like(points) for _ in range(3)]
        KasperVermilion.apply(points, *values)
        return x, y, *values

    def test_material(self):
        x, y, color, normal, response = self.chart(.25)
        for a, b in zip((color, normal, response), self.chart(.25)[2:]):
            self.assertTrue(np.isfinite(a).all())
            np.testing.assert_array_equal(a, b)
            np.testing.assert_array_equal(a[(abs(x) >= 29.) | (y < 1590.) | (y > 1635.)], 0.)
        np.testing.assert_array_equal(response[:, :, 1:], 0.)
        np.testing.assert_array_equal(normal[:, :, 2], 0.)
        lower = (abs(x) < 12.) & (abs(y-1597.) < 1.5)
        upper = (abs(x) < 12.) & (abs(y-1605.) < 1.)
        self.assertGreater(color[lower, 0].mean(), color[upper, 0].mean()+4.)
        self.assertLess(response[lower, 0].mean(), response[upper, 0].mean()-4.)
        self.assertGreater(normal[lower, 0].std(), .01)
        self.assertLess(abs(normal).max(), .091)
        self.assertGreater(color[(abs(x) < 4.) & (abs(y-1623.) < 2.), 0].mean(), 3.)

    def test_coarse_and_empty(self):
        # Below the groove resolution keep the underlying material.
        _, _, rgb, normal, response = self.chart(.75)
        np.testing.assert_array_equal(normal, 0.)
        blank = np.zeros_like(normal)
        KasperVermilion.apply(blank, blank, blank, blank)
        self.assertTrue(rgb.any() and response.any())
        self.assertFalse(blank.any())


if __name__ == '__main__':
    unittest.main()
