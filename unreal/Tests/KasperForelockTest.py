"""Check the fitted red-shirt scalp and the refined fringe ribbons. Distances in mm."""
import unittest

import numpy as np

import KasperAperture
import KasperBake
import KasperForelock
import KasperGroom
import KasperJaw
import KasperSpecs
from KasperGroomTest import hits
from KasperPartTest import _mesh, _strips
from KasperSpecsTest import _clearance
from KasperSweepTest import _exposure, _samples
from KasperWispsTest import _groups, _turn


class ForelockTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        pair = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.head, cls.closed = KasperAperture.fit(*map(KasperJaw.fit, pair))
        cls.old = KasperBake.groom(cls.head, 'scalp')
        for array in cls.old.values():
            array.flags.writeable = False
        cls.new = KasperForelock.fit(cls.head, cls.old)
        cls.short, cls.long = _groups(cls.new)

    def test_anchors_and_budget(self):
        old, new = self.old, self.new
        again = KasperForelock.fit(self.head, old)
        for key in new:
            self.assertEqual(old[key].dtype, new[key].dtype)
            np.testing.assert_array_equal(again[key], new[key])
            self.assertTrue(np.isfinite(new[key]).all())
            if key in ('triangles', 'strand_ids'):
                continue
            roots = np.arange(len(old[key])).reshape(-1, 8)[:, :2]
            np.testing.assert_array_equal(old[key][roots], new[key][roots])
        np.testing.assert_array_equal(new['strand_ids'], old['strand_ids'])
        self.assertEqual(self.long[0].shape, (288, 10, 2))
        used = np.concatenate([idx.ravel() for idx, _ in (self.short, self.long)])
        np.testing.assert_array_equal(np.sort(used), np.arange(len(new['positions'])))
        self.assertTrue((new['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((new['weights'] == [255, 0, 0, 0]).all())
        _, packed = KasperBake.pack('Hair', new)
        self.assertEqual(packed['vertices']-len(old['positions']), 3456)
        self.assertEqual(packed['triangles']-len(old['triangles']), 3456)

    def test_side_part(self):
        p = _strips(self.old)
        q = self.new['positions'][:len(self.old['positions'])].astype(float).reshape(p.shape)*1000.
        x, y, z = p[:, 0].mean(1).T
        np.testing.assert_array_equal(p[y < 1705.], q[y < 1705.])
        front = (y > 1718.) & (z > 110.) & (abs(x) < 35.)
        seam = KasperForelock._part(x, z)
        for s in (-1, 1):
            side = (s*seam > 4.) & (y > 1720.) & (z > 100.) & (abs(x) < 45.)
            dx = np.median((q-p)[side, -1, :, 0])
            self.assertGreater(side.sum(), 60)
            self.assertTrue(2.5 < dx*s < 6.5)
            print(f'Part X{s:+d} median tip offset {dx:.2f} mm')
        heights, margins, widths = [], [], []
        for hair in (p, q):
            tip = hair[:, -1]
            heights.append(tip.mean(1)[:, 1].max())
            margins.append(np.percentile(tip[front].mean(1)[:, 1], 5))
            widths.append(np.median(np.linalg.norm(tip[front, 1]-tip[front, 0], axis=1)))
        self.assertTrue(3. < heights[0]-heights[1] < 6.)
        self.assertTrue(7. < margins[0]-margins[1] < 12.)
        self.assertTrue(.60 < widths[1]/widths[0] < .78)
        print('Top tip, front p05 Y and median tip width mm', np.round([heights, margins, widths], 4))

    def test_loose_locks(self):
        # Count tips below the hairline in four 6 mm strips across the brow.
        counts = []
        for layer in (self.old, self.new):
            p = layer['positions'][:len(self.old['positions'])].reshape(-1, 4, 2, 3)
            x, y, z = p[:, -1].astype(float).mean(1).T*1000.
            loose = (y < 1704.) & (z > 152.)
            counts.append(np.array([np.count_nonzero(loose & (abs(x-center) < 3.))
                                    for center in (-18.5, 3.5, 16.5, 36.5)]))
        self.assertTrue((counts[1] > counts[0]+2).all())
        self.assertTrue((counts[1] < 30).all())
        print(f'Low fringe tips in four locks {counts[0]} -> {counts[1]}')

    def test_curvature_and_surface(self):
        mesh = self.new
        a, b, c = _mesh(mesh).transpose(1, 0, 2)
        cross = np.cross(b-a, c-a)
        area = np.linalg.norm(cross, axis=1)
        self.assertGreater(area.min()*.5, .001)
        np.testing.assert_allclose(np.linalg.norm(mesh['normals'], axis=1), 1., atol=2.e-7)
        dot = np.einsum('ij,ikj->ik', cross/area[:, None], mesh['normals'][mesh['triangles']])
        self.assertGreater(dot.min(), .08)
        for idx, _ in (self.short, self.long):
            path = mesh['positions'][idx].astype(float)*1000.
            width = np.linalg.norm(path[:, :, 1]-path[:, :, 0], axis=2)
            self.assertTrue((np.diff(width, axis=1) < 0.).all() and (width > 0.).all())
            self.assertTrue((np.diff(mesh['uv'][idx, 1], axis=1) > 0.).all())
            degrees = _turn(path.mean(2))
            self.assertLess(degrees, 28.)
            if idx.shape[1] == 10:
                coarse = _turn(path[:, ::3].mean(2))
                self.assertLess(degrees, .60*coarse)
                print(f'Refined strands, maximum turn {coarse:.2f} -> {degrees:.2f} degrees')

    def test_coverage_and_contacts(self):
        original = KasperGroom.scalp_mask(self.head)
        shade = KasperForelock.shade(self.head, original)
        self.assertTrue(((0. <= shade) & (shade <= 1.)).all())
        self.assertGreater((shade > original).sum(), 100)
        self.assertGreater((shade < original).sum(), 100)
        _, first, weld = np.unique(self.head['source_vertex'], return_index=True, return_inverse=True)
        np.testing.assert_array_equal(shade, shade[first[weld.ravel()]])
        low = self.head['positions'][:, 1] < 1.69
        np.testing.assert_array_equal(shade[low], original[low])
        for camera in np.array([[51., 1700., 820.], [4., 1637., 1186.]]):
            samples = _samples(self.head, camera)
            old, new = [_exposure(samples, camera, h) for h in (self.old, self.new)]
            self.assertGreater(len(samples), 2000)
            self.assertTrue(.3 < new < old-.005)
            print(f'Scalp exposed to camera ({len(samples)} rays) {old:.2%} -> {new:.2%}')
        for _, group in (self.short, self.long):
            for head in (self.head, self.closed):
                self.assertEqual(hits(head, group).sum(), 0)
        gap = _clearance(_mesh(self.new), _mesh(KasperSpecs.build(self.head)), 1.)
        self.assertGreater(gap, .05)
        print(f'Free segments clear, frame clearance >= {gap:.4f} mm')


if __name__ == '__main__':
    unittest.main()
