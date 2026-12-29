"""Check Kasper's actual P35H inputs including both sides of the blink."""
import unittest

import numpy as np

import KasperBake
import KasperEyes
import KasperGroom
import KasperSeal
from KasperEyesTest import front, rotated
from KasperGroomTest import hits
from KasperStanceTest import crossings


def winding(triangles, positions, normals):
    a, b, c = positions[triangles].astype(float).transpose(1, 0, 2)
    area = np.cross(b-a, c-a)
    size = np.linalg.norm(area, axis=1)
    cosine = ((area/size[:, None])*normals[triangles].mean(1)).sum(1)
    return float(size.min()*5.e5), float(cosine.min()), int((cosine < 0).sum())


class ContactTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.open, cls.closed = KasperBake.expressions('../ppl/kasper_cine.json')

    def test_seal(self):
        opened, closed = self.open, self.closed
        idx = closed['source_vertex']
        q = idx[closed['triangles'].reshape(-1, 6)[:, [0, 1, 2, 5]]]
        first = np.unique(idx, return_index=True)[1]
        for grid in KasperSeal.strips(q):
            top = first[grid[7, 1:28]]
            bottom = first[grid[7, -np.arange(1, 28)]]
            np.testing.assert_array_equal(closed['positions'][top], closed['positions'][bottom])
            self.assertGreater(np.min(opened['positions'][top, 1]-opened['positions'][bottom, 1]), 0.)
        for name in ('triangles', 'uv', 'source_vertex', 'weights', 'joints'):
            np.testing.assert_array_equal(opened[name], closed[name])
        eyes = KasperEyes.build(self.open['eyes'])
        for centre in closed['eyes']['centers']:
            for yaw in (-35., 0., 35.):
                for pitch in (-15., 0., 15.):
                    def depth(mesh):
                        s, c = np.sin(np.radians(pitch)), np.cos(np.radians(pitch))
                        turn = np.array([[1., 0., 0.], [0., c, -s], [0., s, c]])
                        xyz = rotated(mesh, centre, yaw)['positions']
                        pose = dict(mesh, positions=(xyz-centre)@turn+centre)
                        return front(pose, centre, .125)[2]
                    self.assertFalse((depth(eyes) > depth(closed)).any(), (centre, yaw, pitch))

    def test_blink(self):
        # Examine the full head in the endpoint poses and the entire orbital
        # region between them. Interpolate normals as in PosadkaRig::Skin.
        head, shut = self.open, self.closed
        tri = head['triangles']
        x, y, z = head['positions'].T
        mask = (abs(x) < .06) & (abs(y-1.66) < .024) & (z > .105)
        region = tri[mask[tri].any(1)]
        for t in np.linspace(0., 1., 17, dtype='f4'):
            p, n = [head[key]+t*(shut[key]-head[key]) for key in ('positions', 'normals')]
            n /= np.linalg.norm(n, axis=1, keepdims=True)
            area, dot, _ = winding(tri, p, n)
            self.assertGreater(area, .004, t)
            self.assertGreater(dot, .045, t)
            patch = tri if t in (0., 1.) else region
            self.assertEqual(len(crossings(dict(positions=p, triangles=patch))), 0, t)

    def test_eyelashes(self):
        opened, closed = self.open, self.closed
        hairs, shut = KasperGroom.lash_pair(opened, closed)
        guide = opened['hair']['lash']
        base = opened['triangles'][guide['triangle']]
        eyes = KasperEyes.build(opened['eyes'])
        for t in np.linspace(0., 1., 9, dtype='f4'):
            p = opened['positions']+t*(closed['positions']-opened['positions'])
            v, n = [hairs[k]+t*(shut[k]-hairs[k]) for k in ('positions', 'normals')]
            a, b, c = v[hairs['triangles']].astype(float).transpose(1, 0, 2)
            self.assertTrue(((np.cross(b-a, c-a)[:, None]*n[hairs['triangles']]).sum(2) > 0.).all())
            ref = np.einsum('ij,ijk->ik', guide['barycentric'].astype(float), p[base])
            roots = v.reshape(-1, 3, 2, 3)[:, 0].astype(float).mean(1)
            self.assertLess(np.linalg.norm(roots-ref, axis=1).max(), 5.e-7)
            ribbons = dict(hairs, positions=v)
            for mesh in (dict(opened, positions=p), eyes):
                self.assertFalse(hits(mesh, ribbons).any(), t)
