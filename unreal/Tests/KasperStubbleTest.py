"""Measure the free ends and embedded roots on the posed P35H cheeks, in mm."""
import unittest

import numpy as np

import KasperBake
import KasperStubble
from KasperSpecsTest import _clearance


class StubbleTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.shut = KasperBake.expressions('../ppl/kasper_cine.json')
        cls.hairs = KasperStubble.build(cls.head)
        cls.xyz = cls.hairs['positions'][cls.hairs['triangles']].astype(float)*1000.

    def test_roots(self):
        data = self.hairs
        self.assertTrue(1900 <= len(self.xyz) <= 2190)
        repeat = KasperStubble.build(self.head)
        for key, value in data.items():
            np.testing.assert_array_equal(value, repeat[key])
        np.testing.assert_array_equal(data['weights'][:, 0], 255)
        np.testing.assert_array_equal(data['joints'][:, 0], 4)
        bary = data['barycentric']
        self.assertTrue((bary >= 0).all())
        np.testing.assert_allclose(bary.sum(1), 1.)
        faces = self.head['triangles'][data['surface']]
        tri = self.head['positions'][faces].astype(float)*1000.
        root = np.sum(tri*bary[:, :, None], axis=1)
        n = np.cross(tri[:, 1]-tri[:, 0], tri[:, 2]-tri[:, 0])
        n /= np.linalg.norm(n, axis=1, keepdims=True)
        np.testing.assert_allclose(self.xyz[:, :2].mean(1), root-.035*n, rtol=0, atol=.00015)
        self.assertGreater(np.min(((self.xyz[:, 2]-root)*n).sum(1)), .12)
        a, b, c = self.xyz.transpose(1, 0, 2)
        self.assertTrue(((np.cross(b-a, c-a)*n).sum(1) > .01).all())

    def test_free_ends(self):
        free = self.xyz.copy()
        path = free[:, 2:]-free[:, :2]
        length = np.linalg.norm(path, axis=2, keepdims=True)
        self.assertGreater(length.min(), .4)
        self.assertLess(length.max(), 1.81)
        free[:, :2] += path*(.15/length)
        for face in (self.head, self.shut):
            skin = face['positions'][face['triangles']].astype(float)*1000.
            self.assertGreater(_clearance(free, skin, .25), .012)
