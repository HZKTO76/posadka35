"""From unreal/: PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperBodyTest.py."""
import json
from pathlib import Path
import struct
import unittest

import numpy as np

import KasperBody as body

SOURCE = Path('../ppl')
RIG = Path('Content/PosadkaData/runtime/hero.rig')


class TestBody(unittest.TestCase):
    def test_hero_control(self):
        actual = body.decode(SOURCE/'hero.json', 1.462)
        with RIG.open('rb') as f:
            self.assertEqual(struct.unpack('<4sII', f.read(12)), (b'P35H', 2, 7))
            f.seek(24, 1)
            n, i, m = struct.unpack('<III', f.read(12))
            self.assertEqual((n, i, m), (15519, 78561, 0))
            raw = f.read(n*60)
            indices = np.fromfile(f, '<i4', i).reshape(-1, 3)
        fields = np.frombuffer(raw, '<f4').reshape(-1, 15)
        packed = np.frombuffer(raw, 'u1').reshape(-1, 60)
        target = dict(positions=fields[:, :3], normals=fields[:, 3:6],
                      uv=fields[:, 10:12], joints=packed[:, 52:56],
                      weights=packed[:, 56:60], triangles=indices)
        for name, data in target.items():
            self.assertEqual(actual[name].dtype, data.dtype)
            np.testing.assert_array_equal(actual[name], data, err_msg=name)
        roughness = np.array([128, 230, 102, 133, 13, 143, 242], dtype='u1')
        np.testing.assert_array_equal(roughness[actual['kind']], packed[:, 48])
        print('hero.rig exact match for XYZ, normals, UV, joints, weights, roughness and indices')

    def test_kasper(self):
        a = body.decode(SOURCE/'kasper.json')
        self.assertEqual(a['positions'].shape, (9188, 3))
        self.assertEqual(a['triangles'].shape, (16189, 3))
        np.testing.assert_array_equal(np.unique(a['triangles']), np.arange(9188))
        np.testing.assert_array_equal(np.bincount(a['kind']), [3631, 3978, 1579])
        np.testing.assert_array_equal(np.unique(a['joints']), np.arange(25))
        self.assertTrue((a['weights'].sum(axis=1) == 255).all())
        self.assertLess(np.max(np.abs(np.linalg.norm(a['normals'], axis=1)-1)), 2.e-7)
        for arr in a.values():
            self.assertTrue(arr.flags.c_contiguous)
        t = a['positions'][a['triangles']].astype('f8')
        area = np.linalg.norm(np.cross(t[:, 1]-t[:, 0], t[:, 2]-t[:, 0]), axis=1)*5.e5
        self.assertGreater(area.min(), 0)
        print('kasper LOD0 body', len(a['positions']), 'vertices,', len(t),
              'faces, smallest triangle', round(area.min(), 5), 'mm²')

    def test_damage(self):
        data = json.loads((SOURCE/'kasper.json').read_bytes())
        for index, pos, bad, message in [
            (0, 'ps', 0, 'quantization'), (0, 'n', 65537, 'vertex count'),
            (1, 3, 7.5, 'coordinate deltas'), (6, 0, 25, 'joint'),
            (10, 0, -1, 'weight'), (13, 0, 7, 'surface kind'),
            (14, 0, 1, 'weld references'), (14, 1, 1, 'weld crosses'),
            (18, 0, -1, 'triangle index'), (19, 0, -1, 'triangle index'),
            (20, 0, -1, 'triangle index')]:
            with self.subTest(reason=message, field=index):
                old = data[index][pos]
                data[index][pos] = bad
                try:
                    with self.assertRaisesRegex(ValueError, message):
                        body._body(data, 1.4729)
                finally:
                    data[index][pos] = old
        with self.assertRaisesRegex(ValueError, 'full LOD'):
            body._body(data[:-1], 1.4729)
        with self.assertRaisesRegex(ValueError, 'neck cut'):
            body._body(data, float('nan'))
        data[10][0], data[11][0] = 255, 1
        with self.assertRaisesRegex(ValueError, 'weight sum'):
            body._body(data, 1.4729)


if __name__ == '__main__':
    unittest.main()
