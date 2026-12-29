"""Crown geometry and scalp coverage, millimetres in P35H space. Run from unreal/."""
import unittest

import numpy as np
from scipy.spatial import cKDTree

import KasperBake
import KasperGroom
import KasperPart
import KasperSpecs
import KasperSweep
from KasperGroomTest import hits, pierce
from KasperPartTest import _mesh, _strips
from KasperSpecsTest import _clearance


def _samples(head, eye):
    # Fifteen interior points per triangle in the thin region between the
    # part and the crown. Select by scalp geometry, independent of the hair.
    skin = _mesh(head)
    a, b, c = skin.transpose(1, 0, 2)
    n = KasperGroom._unit(np.cross(b-a, c-a))
    centre = skin.mean(1)
    x, y, z = centre.T
    visible = (n*(eye-centre)).sum(1) > 80.
    top = skin[visible & (abs(x) < 34.) & (y > 1720.) & (z > 66.)]
    bary = np.array([[i+1./3, j+1./3, 5.-i-j-2./3]
                     for i in range(5) for j in range(5-i)])/5.
    samples = np.einsum('ij,njk->nik', bary, top).reshape(-1, 3)
    return samples[samples[:, 1] > 1744.]


def _exposure(samples, eye, hair):
    # Query projected bounds, then intersect each finite eye-to-skin
    # segment with the candidate ribbon triangles in full 3D.
    tri = _mesh(hair)
    tri = tri[tri[:, :, 1].max(1) > eye[1]]
    def project(xyz):
        d = xyz-eye
        return d[..., :2]/d[..., 2:]
    q = project(tri)
    lo, hi = q.min(1), q.max(1)
    tree = cKDTree(project(samples))
    groups = tree.query_ball_point(.5*(lo+hi), .5*(hi-lo).max(1), p=np.inf)
    r = np.repeat(np.arange(len(groups)), list(map(len, groups)))
    i = np.concatenate(groups).astype(int)
    # pierce accepts three finite segments per query. The first two
    # traverse our ray in opposite directions and the last has zero length.
    ray = np.stack((samples[i], np.broadcast_to(eye, (len(i), 3)), samples[i]), axis=1)
    blocked = pierce(ray, tri[r])
    return 1.-len(np.unique(i[blocked]))/len(samples)


class SweepTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.blink = KasperBake.expressions('../ppl/kasper_cine.json')
        groom = KasperGroom.build(cls.head, 'scalp', refine=True)
        cls.old = KasperPart.fit(cls.head, groom)
        for values in cls.old.values():
            values.flags.writeable = False
        cls.new = KasperSweep.fit(cls.head, cls.old)

    def test_anchors_and_budget(self):
        repeat = KasperSweep.fit(self.head, self.old)
        root = _strips(self.old)[:, 0].mean(1)
        for name, src in self.old.items():
            dst = self.new[name]
            self.assertEqual(dst.dtype, src.dtype)
            self.assertEqual(dst.shape, src.shape)
            self.assertTrue(np.isfinite(dst).all())
            np.testing.assert_array_equal(dst, repeat[name])
            if name in ('positions', 'normals', 'colors'):
                a, b = [v.reshape(len(root), 4, 2, -1) for v in (src, dst)]
                np.testing.assert_array_equal(a[:, 0], b[:, 0])
                np.testing.assert_array_equal(a[root[:, 1] < 1711.], b[root[:, 1] < 1711.])
            else:
                np.testing.assert_array_equal(src, dst)

    def test_surface(self):
        normals = self.new['normals']
        np.testing.assert_allclose(np.linalg.norm(normals, axis=1), 1., atol=2.e-7)
        a, b, c = _mesh(self.new).transpose(1, 0, 2)
        n = np.cross(b-a, c-a)
        area = np.linalg.norm(n, axis=1)
        self.assertGreater(.5*area.min(), .001)
        facing = np.einsum('ij,ikj->ik', n/area[:, None], normals[self.new['triangles']])
        self.assertGreater(facing.min(), .08)
        widths = np.linalg.norm(np.diff(_strips(self.new), axis=2), axis=3)
        self.assertTrue((np.diff(widths, axis=1) < 0.).all())
        r, g, b, rough = self.new['colors'].T
        self.assertTrue(((r >= g) & (g >= b) & (b > 0)).all())
        self.assertTrue(r.max() < 52 and rough.min() >= 155 and rough.max() < 223)

    def test_sweep(self):
        p, q = [_strips(m).mean(2) for m in (self.old, self.new)]
        root = p[:, 0]
        front = (root[:, 1] > 1735.) & (root[:, 2] > 85.)
        def measure(mid):
            tangent = KasperGroom._unit(np.diff(mid[front], axis=1))
            angle = (tangent[:, 0]*tangent[:, -1]).sum(1)
            return mid[:, -1, 1].max(), np.median(np.degrees(np.arccos(np.clip(angle, -1., 1.))))
        low, combed = measure(p)
        high, loose = measure(q)
        print(f'Top tip {low:.2f} -> {high:.2f} mm. Front median bend {combed:.2f} -> {loose:.2f} deg')
        self.assertTrue(3. < high-low < 9.)
        self.assertTrue(combed+2. < loose < 30.)
        self.assertTrue((np.abs(q[:, :, 0]) < 95.).all())

    def test_crown(self):
        # Camera centres from KasperSlingPreview and KasperPreview, in
        # source coordinates. This tests coverage only, not lighting.
        for eye in np.array([[51., 1700., 820.], [4., 1637., 1186.]]):
            samples = _samples(self.head, eye)
            old, new = [_exposure(samples, eye, m) for m in (self.old, self.new)]
            print(f'Crown exposed rays ({len(samples)} samples) {old:.1%} -> {new:.1%}')
            self.assertGreater(len(samples), 2000)
            self.assertLess(new, old-.10)
            self.assertGreater(new, .15)

    def test_contacts(self):
        for pose in (self.head, self.blink):
            self.assertEqual(hits(pose, self.new).sum(), 0)
        gap = _clearance(_mesh(self.new), _mesh(KasperSpecs.build(self.head)), 1.)
        print(f'Frame clearance >= {gap:.4f} mm')
        self.assertGreater(gap, .05)


if __name__ == '__main__':
    unittest.main()
