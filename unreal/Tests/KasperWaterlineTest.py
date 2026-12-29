"""Validate the fitted eyelid material on both real, unmodified P35H loops."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperJaw
import KasperSeal
import KasperWaterline
from KasperCloth import chart_positions
from KasperComplexion import SIZE


class WaterlineTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.head = KasperAperture.fit(*map(KasperJaw.fit, src))[0]
        ids = cls.head['source_vertex']
        q = ids[cls.head['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
        cls.loops = np.array(list(KasperSeal.strips(q)))
        cls.xyz = cls.head['positions'][np.unique(ids, return_index=True)[1]]*1000.

    BASE = ([210., 144., 122.], [.12, -.08, .99], [123., 252., 2.])

    def sample(self, points):
        xyz = points.copy()
        maps = [np.full_like(xyz, base) for base in self.BASE]
        KasperWaterline.apply(xyz, *maps, self.head)
        np.testing.assert_array_equal(xyz, points)
        return maps

    def test_contact(self):
        # The two arc endpoints and both lid margins must remain covered.
        p = self.xyz[self.loops[:, 7]]
        np.testing.assert_array_equal(p, KasperWaterline._margins(self.head))
        rgb, n, packed = self.sample(p)
        self.assertTrue((rgb <= [210., 144., 122.]).all())
        self.assertTrue((rgb[:, :, 1] < 134.).all())
        self.assertLess(abs(n[:, :, :2]).max(), .015)
        np.testing.assert_array_equal(n[:, :, 2], np.float32(.99))
        np.testing.assert_array_equal(packed[:, :, 0], 35.)
        np.testing.assert_array_equal(packed[:, :, 1], 163.)
        np.testing.assert_array_equal(packed[:, :, 2], 2.)

    def test_locality_and_falloff(self):
        # Follow the actual skin away from the middle of each eye opening.
        p = self.xyz[self.loops[:, :8, [14, -14]]].transpose(1, 0, 2, 3).reshape(8, 4, 3)
        rgb, normal, response = self.sample(p)
        self.assertTrue((np.diff(response[:, :, 0], axis=0) <= 0.).all())
        self.assertTrue((np.diff(rgb[:, :, 1], axis=0) <= 0.).all())
        self.assertTrue((np.diff(normal[:, :, 0], axis=0) <= 0.).all())
        self.assertTrue(((response[6, :, 0] > 35.) & (response[6, :, 0] < 123.)).all())
        # Include samples at the same XY on the back of the socket.
        far = np.stack([np.zeros_like(p[0]), p[0], p[7]-[0., 0., 4.]]).astype('f4')
        # No other skin patch, including the brow or lashes' surroundings,
        # may acquire the wet response merely because it is close in XY.
        outside = ~np.isin(np.arange(len(self.xyz)), self.loops)
        dry = np.vstack((far.reshape(-1, 3), self.xyz[outside]))[None]
        for chart, value in zip(self.sample(dry), self.BASE):
            np.testing.assert_array_equal(chart, np.full_like(dry, value))

    def test_response_chart(self):
        # Rasterise only the eyelid triangles. The response map uses half
        # resolution, so verify the core survives a 2x2 box filter.
        head = self.head
        for loop in self.loops:
            mask = np.isin(head['source_vertex'], loop[:13])
            tri = head['triangles']
            faces = tri[mask[tri].all(axis=1)]
            uv = head['uv'][faces]*SIZE
            lo = 2*np.floor(uv.min((0, 1))/2).astype(int)
            hi = 2*np.ceil(uv.max((0, 1))/2).astype(int)
            xyz = chart_positions(head, faces, np.r_[lo, hi], SIZE)*1000.
            response = self.sample(xyz)[2][:, :, 0]
            h, w = response.shape
            half = response.reshape(h//2, 2, w//2, 2).mean(axis=(1, 3))
            self.assertGreater((half < 65.).sum(), 100)
            self.assertLess((half < 65.).sum(), (half < 123.).sum())
            np.testing.assert_array_equal(response[xyz[:, :, 1] == 0.], 123.)


if __name__ == '__main__':
    unittest.main()
