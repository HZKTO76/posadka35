"""From unreal/ run PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperHeadTest.py.

The P35H control is read for static topology, atlas and skin bindings only.
No positions, normals, expressions or colours are copied from other actors.
"""
from base64 import b64encode
import gzip
import json
from pathlib import Path
import struct
import unittest

import numpy as np

import KasperHead as head


SOURCE = Path('../ppl/kasper_cine.json')
RIG = Path('Content/PosadkaData/runtime/hero.rig')


def _uv_area(uv, triangles):
    tex = uv[triangles].astype('f8')
    return np.abs(np.linalg.det(tex[:, 1:]-tex[:, :1]))


class Head(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.face = head.decode(SOURCE)

    def test_reference_layout(self):
        with RIG.open('rb') as f:
            self.assertEqual(struct.unpack('<4sII', f.read(12)), (b'P35H', 2, 7))
            f.seek(24, 1)
            n, i, k = struct.unpack('<III', f.read(12))
            f.seek(n*60+i*4+k*28, 1)
            n, i, _ = struct.unpack('<III', f.read(12))
            self.assertEqual((n, i), (18322, 107328))
            # Only compare the fields shared by both characters.
            fmt = np.dtype(dict(names=['uv', 'joints', 'weights'],
                                formats=[('<f4', 2), ('u1', 4), ('u1', 4)],
                                offsets=[40, 52, 56], itemsize=60))
            ref = np.memmap(RIG, mode='r', dtype=fmt, offset=f.tell(), shape=(n,))
            for name in fmt.names:
                np.testing.assert_array_equal(self.face[name], ref[name], err_msg=name)
            f.seek(n*60, 1)
            np.testing.assert_array_equal(self.face['triangles'],
                                          np.fromfile(f, '<i4', i).reshape(-1, 3))
        print('Exact match of common P35H indices, atlas UV, joints and weights')

    def test_geometry(self):
        out = self.face
        p, tri, normal = out['positions'], out['triangles'], out['normals']
        self.assertEqual((p.shape, tri.shape), ((18322, 3), (35776, 3)))
        np.testing.assert_array_equal(np.unique(tri), np.arange(len(p)))
        np.testing.assert_array_equal(np.unique(out['source_vertex']), np.arange(17931))
        np.testing.assert_array_equal(out['weights'].sum(1), np.full(len(p), 255))
        self.assertLess(abs(np.linalg.norm(normal, axis=1)-1.).max(), 2.e-7)
        np.testing.assert_allclose(p.max(0), [.2121325, 1.7745137, .18227625], atol=1.e-6)
        _, first, back = np.unique(out['source_vertex'], return_index=True, return_inverse=True)
        for field in ('positions', 'normals', 'joints', 'weights', 'ao'):
            np.testing.assert_array_equal(out[field], out[field][first[back]])
        a, b, c = p[tri].astype('f8').transpose(1, 0, 2)
        area = np.cross(b-a, c-a)
        tiny = np.linalg.norm(area, axis=1).min()*5.e5
        self.assertGreater(tiny, .003)
        opposite = (area*normal[tri].mean(1)).sum(1) < 0
        # Track existing limitations explicitly, even when layout matches.
        self.assertEqual(opposite.sum(), 29)
        clamp = _uv_area(out['uv'], tri) <= 1.e-13
        self.assertEqual(clamp.sum(), 3140)
        self.assertTrue(np.all(out['uv'][tri[clamp], 1] == np.float32(.8115)))
        self.assertGreater(_uv_area(out['source_uv'], tri).min(), 3.e-9)
        print('Kasper face, minimum triangle mm²', round(tiny, 6),
              'opposing mean normals', opposite.sum(), 'clamped UV', clamp.sum(),
              'singular source UV', 0)

    def test_morphs(self):
        out = self.face
        self.assertEqual(len(out['morphs']), 42)
        empty = {k for k, (ids, _) in out['morphs'].items() if not len(ids)}
        self.assertEqual(empty, {'wideL', 'wideR'})
        blink = head.decode(SOURCE, {'blinkL': 1., 'blinkR': 1.})
        for name in ('joints', 'weights', 'triangles', 'uv', 'source_vertex'):
            np.testing.assert_array_equal(blink[name], out[name])
        offset = np.linalg.norm(blink['positions']-out['positions'], axis=1)
        self.assertAlmostEqual(offset.max(), .009093, places=6)
        self.assertEqual(np.count_nonzero(offset > 1.e-6), 6297)
        self.assertTrue(np.allclose(np.linalg.norm(blink['normals'], axis=1), 1.))

    def test_hair_and_eyes(self):
        out = self.face
        np.testing.assert_allclose(out['eyes']['radii'], [.014772, .014966], atol=1.e-8)
        self.assertEqual(out['eyes']['iris'], '#5a4a35')
        for name, count in [('scalp', 41095), ('brow', 2500), ('lash', 680), ('beard', 11000)]:
            data = out['hair'][name]
            tri = out['triangles'][data['triangle']]
            w = data['barycentric']
            self.assertEqual(len(tri), count)
            self.assertTrue(np.allclose(w.sum(axis=1), 1.) and (w >= 0.).all())
            self.assertTrue(np.allclose(np.linalg.norm(data['direction'], axis=1), 1.))
            roots = (out['positions'][tri]*w[:, :, None]).sum(axis=1)
            self.assertGreater(roots[:, 1].min(), 1.54)
            self.assertLess(roots[:, 1].max(), 1.78)
        for name, count in [('teeth', 7120), ('tongue', 448)]:
            self.assertEqual(len(out['solids'][name]['triangles']), count)

    def test_boundary(self):
        plane = np.array([[0., 0., 0.], [1., 0., 0.], [1., 1., 0.], [0., 1., 0.]])
        grid, quads = head._subdivide(np.array([[0, 1, 2, 3]]), plane)
        self.assertEqual(quads.shape, (4, 4))
        np.testing.assert_allclose(grid[[0, 4, 8]], [[.125, .125, 0], [.5, 0, 0], [.5, .5, 0]])

    def test_envelope(self):
        for blob in (b'', gzip.compress(b'[]')[:-1], gzip.compress(b'[]')+b'junk',
                     gzip.compress(b' '*(head._RAW+1))):
            with self.assertRaises(ValueError):
                head._unpack(json.dumps(b64encode(blob).decode()))
        with self.assertRaises(ValueError):
            head._unpack(b' '*(head._PACKED+1))

    def test_malformed(self):
        rows = head._unpack(SOURCE.read_bytes())
        for name, idx, field, bad in [
                ('v2 short-hair', 0, 'n', 50000),
                ('UV seam count', 0, 'uvn', 18321),
                ('face index', 4, 0, 4494),
                ('joint', 8, 0, 25),
                ('weight sum', 9, 0, 254),
                ('UV index', 12, 0, -1),
                ('occlusion', 13, 0, 256),
                ('control vertex', 14, 0, 4494),
                ('mouth index', 103, 0, -1),
                ('hair triangle', 110, 0, 35776),
                ('hair extrapolation', 111, 0, 250)]:
            original = rows[idx][field]
            rows[idx][field] = bad
            try:
                with self.subTest(name=name), self.assertRaisesRegex(ValueError, name):
                    head._decode(rows, {})
            finally:
                rows[idx][field] = original
        with self.assertRaisesRegex(ValueError, 'expression'):
            head._decode(rows, {'blinkL': float('nan')})
        with self.assertRaisesRegex(ValueError, 'section count'):
            head._decode(rows[:-1], {})
        with self.assertRaisesRegex(ValueError, 'edge winding'):
            head._subdivide(np.array([[0, 1, 2, 3], [0, 1, 2, 3]]), np.zeros((4, 3)))


if __name__ == '__main__':
    unittest.main()
