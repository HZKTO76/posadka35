"""Regression checks on the final grey jersey, flexed body and serialized posture."""
from pathlib import Path
import struct
import unittest
import zlib

import numpy as np

import KasperBake as bake
from KasperCloth import _shirt
from KasperGather import fit as gather
import KasperSeat as seat
from KasperSeatProjection import project, envelope
from KasperSeatScan import _crossings


class Seated(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        src = Path('../ppl')
        head = bake.portrait(bake.KasperHead.decode(src/'kasper_cine.json', dict(smileL=.16, smileR=.13)))
        fitted = bake.fit_clothes(bake.KasperBody.decode(src/'kasper.json', float(head['cut'][0])), head)
        b = cls.base = bake.KasperSkin.layout(gather(fitted))
        b['colors'] = np.zeros((len(b['positions']), 4), 'u1')
        for item in b.values():
            item.flags.writeable = False
        cls.pose = seat.fit(b)

    def test_integrity(self):
        b, q = self.base, self.pose
        for key in set(q)-{'positions', 'normals'}:
            np.testing.assert_array_equal(q[key], b[key])
        for key in ('positions', 'normals'):
            self.assertTrue(np.isfinite(q[key]).all())
            np.testing.assert_array_equal(q[key], seat.fit(b)[key])
        _, first, welded = np.unique(b['positions'], axis=0, return_index=True, return_inverse=True)
        p = q['positions']
        np.testing.assert_array_equal(p, p[first[welded.ravel()]])
        neck = (b['kind'] == 0) & (b['positions'][:, 1] > 1.4)
        self.assertGreater(neck.sum(), 10)
        for name in ('positions', 'normals'):
            np.testing.assert_array_equal(b[name][neck], q[name][neck])

    def test_triangles(self):
        q = self.pose
        f = q['triangles']
        a, b, c = q['positions'][f].astype(float).transpose(1, 0, 2)
        area = np.cross(b-a, c-a)
        self.assertGreater(np.linalg.norm(area, axis=1).min(), 1.e-8)
        self.assertGreater(np.einsum('ijk,ik->ij', q['normals'][f], area).min(), 0.)
        np.testing.assert_allclose(np.linalg.norm(q['normals'], axis=1), 1., atol=3.e-7)
        self.assertEqual(len(_crossings(q['positions'].astype(float)*1000., f)), 0)

    def test_pose_file(self):
        raw = seat.encode(self.base, self.pose, bake.pack)
        packet = bake.pack('Body', self.base)[0]
        count = len(self.base['positions'])
        self.assertEqual(len(raw), 20+40*count)
        self.assertEqual(struct.unpack_from('<4sIIII', raw), (b'P35S', 1, count,
                         zlib.adler32(packet[12:]), zlib.adler32(raw[20:])))
        entries = np.frombuffer(raw, '<f4', offset=20).reshape(-1, 10)
        np.testing.assert_array_equal(entries[:, :3], self.pose['positions'])
        np.testing.assert_array_equal(entries[:, 3:6], self.pose['normals'])
        self.assertLess(abs((entries[:, 3:6]*entries[:, 6:9]).sum(1)).max(), 1.e-5)
        self.assertTrue((abs(entries[:, 9]) == 1).all())
        bad = dict(self.pose, uv=self.pose['uv'][::-1])
        with self.assertRaisesRegex(ValueError, 'uv'):
            seat.encode(self.base, bad, bake.pack)

    def test_load_on_jersey(self):
        b = self.base
        p = b['positions'].astype(float)*1000.
        x, y, z = p.T
        q = seat.compress(b)['positions'].astype(float)*1000.
        delta = q-p
        np.testing.assert_array_equal(delta[~_shirt(b)], 0.)
        np.testing.assert_array_equal(delta[y > 1465.], 0.)
        front = _shirt(b) & (z > 200.) & (abs(x) < 120.)
        up = (y > 1200.) & (y < 1330.) & front
        self.assertGreater(np.median(delta[up, 1]), 15.)
        self.assertTrue(25. < np.median(delta[up, 2]) < 42.)
        self.assertGreater(len(delta[up]), 100)
        self.assertLess(np.linalg.norm(delta, axis=1).max(), 60.)

    def test_shoulder(self):
        # Fixed low camera from KasperSeatedPreview.room. Protect the
        # collar contour independently of the upper arm in the side view.
        room = ((.966, .365, 1.442), (.11, .034, 1.45), 40, 702, 936)
        flat = project(self.pose['positions'].astype(float)*1000., room)
        tri = self.pose['triangles']
        top = [envelope(flat, tri, col)[0][0] for col in range(470, 531, 2)]
        self.assertLess(max(top)-top[0], 12.)
        for col in (.85, .90, .95):
            bands = envelope(flat, tri, col*702.)
            self.assertTrue(.32 < bands[0][0]/936. < .40)
            self.assertGreater(bands[0][1], 936.)

    def test_projection(self):
        sensor = ([1., 0., 0.], [0., 0., 0.], 36, 800, 1000)
        p = np.array([[0., 0., 0.], [100., 200., 0.], [-100., 200., 0.]])
        screen = project(p, sensor)
        np.testing.assert_allclose(screen, [[400., 500.], [500., 300.], [300., 300.]])
        np.testing.assert_allclose(envelope(screen, np.array([[0, 1, 2]]), 450.), [[300., 400.]])


if __name__ == '__main__':
    unittest.main()
