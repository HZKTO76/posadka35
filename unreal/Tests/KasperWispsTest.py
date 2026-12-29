"""Checks on the shorter temples and fine arcs of Kasper's grey-shirt cut. Units mm."""
import unittest

import numpy as np

import KasperBake
import KasperGroom
import KasperSpecs
import KasperTrim
import KasperWisps
from KasperGroomTest import hits
from KasperPartTest import _mesh
from KasperSpecsTest import _clearance
from KasperSweepTest import _exposure, _samples


def _groups(layer):
    """Recover complete guides, checking the shared edge at every span."""
    n = len(layer['strand_ids'])
    all_faces = layer['triangles']
    first = all_faces[:6*n].reshape(n, 6, 3)
    long = (first >= 8*n).any((1, 2))
    extra = all_faces[6*n:].reshape(long.sum(), -1, 3)
    for ids, faces in ((np.flatnonzero(~long), first[~long]),
                       (np.flatnonzero(long), np.concatenate((first[long], extra), axis=1))):
        starts = faces[:, ::2, 0]
        ends = faces[:, ::2, 2]
        np.testing.assert_array_equal(starts[:, 0], 8*ids)
        np.testing.assert_array_equal(ends[:, -1], 8*ids+6)
        np.testing.assert_array_equal(ends[:, :-1], starts[:, 1:])
        np.testing.assert_array_equal(faces[:, ::2, 1], starts+1)
        np.testing.assert_array_equal(faces[:, 1::2], np.stack((starts+1, ends+1, ends), axis=2))
        index = np.column_stack((starts, ends[:, -1]))[:, :, None]+[0, 1]
        yield index, dict(layer, triangles=faces.reshape(-1, 3), strand_ids=layer['strand_ids'][ids])


def _turn(path):
    t = KasperGroom._unit(np.diff(path, axis=1))
    cosine = np.sum(t[:, :-1]*t[:, 1:], axis=2)
    return np.degrees(np.arccos(cosine.clip(-1., 1.))).max()


class WispsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.lid = KasperBake.expressions('../ppl/kasper_cine.json')
        raw = KasperBake.groom(cls.head, 'scalp')
        cls.old = KasperTrim.fit(cls.head, 'scalp', raw)
        for value in cls.old.values():
            value.flags.writeable = False
        cls.new = KasperWisps.fit(cls.head, cls.old)
        cls.short, cls.long = _groups(cls.new)
        cls.original = cls.old['positions'].astype(float).reshape(-1, 4, 2, 3)*1000.

    def test_budget_and_anchors(self):
        old, new = self.old, self.new
        repeat = KasperWisps.fit(self.head, old)
        for key, src in old.items():
            self.assertEqual(src.dtype, new[key].dtype)
            self.assertTrue(np.isfinite(new[key]).all())
            np.testing.assert_array_equal(repeat[key], new[key])
            if key in ('strand_ids', 'triangles'):
                continue
            roots = np.arange(len(src)).reshape(-1, 8)[:, :2]
            np.testing.assert_array_equal(new[key][roots], src[roots])
        np.testing.assert_array_equal(new['strand_ids'], old['strand_ids'])
        self.assertEqual(self.long[0].shape, (160, 10, 2))
        ids = np.concatenate([g[0].ravel() for g in (self.short, self.long)])
        np.testing.assert_array_equal(np.sort(ids), np.arange(len(new['positions'])))
        self.assertTrue((new['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((new['weights'] == [255, 0, 0, 0]).all())
        _, packed = KasperBake.pack('Hair', new)
        self.assertEqual(packed['vertices']-len(old['positions']), 1920)
        self.assertEqual(packed['triangles']-len(old['triangles']), 1920)

    def test_faces_and_taper(self):
        mesh = self.new
        a, b, c = _mesh(mesh).transpose(1, 0, 2)
        face = np.cross(b-a, c-a)
        size = np.linalg.norm(face, axis=1)
        self.assertGreater(size.min()*.5, .001)
        normal = mesh['normals']
        np.testing.assert_allclose(np.linalg.norm(normal, axis=1), 1., atol=2.e-7)
        facing = np.einsum('ij,ikj->ik', face/size[:, None], normal[mesh['triangles']])
        self.assertGreater(facing.min(), .08)
        for idx, _ in (self.short, self.long):
            edge = np.diff(mesh['positions'][idx].astype(float), axis=2)
            width = np.linalg.norm(edge, axis=3)
            self.assertTrue((np.diff(width, axis=1) < 0.).all())
            self.assertTrue((width > 0.).all())
            self.assertTrue((np.diff(mesh['uv'][idx, 1], axis=1) > 0.).all())

    def test_temples(self):
        mask = KasperGroom.scalp_mask(self.head)
        tinted = KasperWisps.shade(self.head, mask)
        self.assertTrue((tinted <= mask).all())
        self.assertGreater((tinted < mask).sum(), 100)
        y = self.head['positions'][:, 1]
        np.testing.assert_array_equal(tinted[y < 1.642], mask[y < 1.642])
        _, first, weld = np.unique(self.head['source_vertex'], return_index=True, return_inverse=True)
        np.testing.assert_array_equal(tinted, tinted[first[weld.ravel()]])
        a = self.original.mean(2)
        b = self.new['positions'][:a.shape[0]*8].reshape(self.original.shape).astype(float).mean(2)*1000.
        x, y, z = a[:, 0].T
        for side in (-1, 1):
            temple = (side*x > 48.) & (y > 1688.) & (y < 1712.) & (z > 55.)
            self.assertGreater(temple.sum(), 200)
            old, new = [np.median(np.linalg.norm(np.diff(m[temple], axis=1), axis=2).sum(1))
                        for m in (a, b)]
            print(f'Temple X{side:+d} length {old:.3f} -> {new:.3f} mm')
            self.assertTrue(.7*old < new < .87*old)

    def test_arcs(self):
        old = self.original.mean(2)
        tips = [self.new['positions'][idx].astype(float).mean(2)*1000. for idx, _ in (self.short, self.long)]
        peaks = np.concatenate([p[:, :, 1].max(1) for p in tips])
        high = np.count_nonzero(peaks > 1790.)
        previous = np.count_nonzero(old[:, :, 1].max(1) > 1790.)
        rough, smooth = _turn(tips[1][:, ::3]), _turn(tips[1])
        self.assertTrue(previous+15 < high < 60)
        self.assertTrue(1802. < peaks.max() < 1814.)
        self.assertLess(smooth, min(20., rough*.5))
        print(f'Above 1790 mm {previous} -> {high}. Top {peaks.max():.3f} mm. '
              f'Arc peak turn {rough:.2f} -> {smooth:.2f} degrees')
        eye = np.array([51., 1700., 820.])
        exposure = _exposure(_samples(self.head, eye), eye, self.new)
        self.assertTrue(.3 < exposure < .50)
        print(f'Crown sample exposure {exposure:.2%}')

    def test_clearance(self):
        for _, group in (self.short, self.long):
            for skin in (self.head, self.lid):
                self.assertEqual(hits(skin, group).sum(), 0)
        gap = _clearance(_mesh(self.new), _mesh(KasperSpecs.build(self.head)), 1.)
        print(f'Spectacle clearance >= {gap:.5f} mm')
        self.assertGreater(gap, .05)


if __name__ == '__main__':
    unittest.main()
