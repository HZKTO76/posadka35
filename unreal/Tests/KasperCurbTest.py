"""Kasper's tucked chain. Run from unreal/, with the posed head and body."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperCurb
import KasperSkin
import KasperSling
from KasperChain import _unit
from KasperChainTest import _nearest
from KasperSpecsTest import _bounds, _clearance
from KasperStanceTest import crossings


def _linking(loops):
    """Signed linking number of every successive pair in a generic projection.

    The links are twisted out of plane, so a planar disk test is insufficient.
    Two signed crossings in the same sense give linking number one.
    """
    a, b = loops, np.roll(loops, -1, axis=0)
    view = _unit(np.array([.334, .749, .213]))
    u = (np.roll(a, -1, axis=1)-a)[:, :, None]
    v = (np.roll(b, -1, axis=1)-b)[:, None]
    delta = b[:, None]-a[:, :, None]
    det = np.cross(u, v)@view
    valid = abs(det) > 1.e-10
    safe = np.where(valid, det, 1.)
    s = (np.cross(delta, v)@view)/safe
    t = (np.cross(delta, u)@view)/safe
    cross = valid & (s > 0.) & (s <= 1.) & (t > 0.) & (t <= 1.)
    depth = (s[..., None]*u-delta-t[..., None]*v)@view
    return .5*(np.sign(det*depth)*cross).sum((1, 2))


def _hidden(centres, shirt):
    """Ray from each link centre towards +Z, counting only garment cover."""
    lo, hi = shirt.min(1), shirt.max(1)
    blocked = []
    for x, y, z in centres:
        candidates = ((lo[:, 0] <= x) & (hi[:, 0] >= x) & (lo[:, 1] <= y)
                      & (hi[:, 1] >= y) & (hi[:, 2] > z))
        a, b, c = shirt[candidates].transpose(1, 0, 2)
        u, v = (b-a).T, (c-a).T
        r, t = x-a[:, 0], y-a[:, 1]
        det = u[0]*v[1]-v[0]*u[1]
        valid = abs(det) > 1.e-10
        det = np.where(valid, det, 1.)
        m, n = (r*v[1]-t*v[0])/det, (u[0]*t-u[1]*r)/det
        depth = a[:, 2]+m*u[2]+n*v[2]
        blocked.append(np.any(valid & (m >= 0.) & (n >= 0.) & (m+n <= 1.) & (depth > z)))
    return np.array(blocked)


def _surface(mesh):
    return mesh['positions'][mesh['triangles']].astype('f8')*1000.


class CurbTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.head, cls.lid = KasperBake.expressions('../ppl/kasper_cine.json')
        source = KasperBody.decode('../ppl/kasper.json', float(cls.head['cut'][0]))
        cls.body = KasperSkin.layout(KasperBake.fit_clothes(source, cls.head))
        for part in (cls.head, cls.body):
            for array in part.values():
                if isinstance(array, np.ndarray):
                    array.flags.writeable = False
        cls.mesh = KasperCurb.build(cls.head, cls.body)
        cls.links = cls.mesh['positions'].astype('f8').reshape(-1, 14, 6, 3)*1000.
        cls.faces = _surface(cls.mesh)

    def test_geometry(self):
        m, f = self.mesh, self.mesh['triangles']
        self.assertLessEqual(len(f), 20000)
        self.assertEqual(len(f), 2*len(m['positions']))
        self.assertTrue((m['joints'] == [4, 0, 0, 0]).all())
        self.assertTrue((m['weights'] == [255, 0, 0, 0]).all())
        self.assertTrue((abs(m['uv']) <= 1.).all())
        self.assertTrue((m['uv'][:, 0] == -1).all())
        self.assertTrue(((m['colors'][:, 3] >= 47) & (m['colors'][:, 3] <= 80)).all())
        self.assertGreater(np.ptp(m['colors'][:, 3]), 24)
        np.testing.assert_allclose(np.linalg.norm(m['normals'], axis=1), 1., atol=1.e-6)
        a, b, c = self.faces.transpose(1, 0, 2)
        cross = np.cross(b-a, c-a)
        area = np.linalg.norm(cross, axis=1)*.5
        # Flatter wire than the round necklace. Check every corner normal.
        facing = (_unit(cross)[:, None]*m['normals'][f]).sum(2)
        self.assertGreater(area.min(), .085)
        self.assertGreater(facing.min(), .3)
        self.assertGreater(np.median(facing.mean(1)), .80)
        e = np.column_stack((f.ravel(), np.roll(f, 1, axis=1).ravel()))
        self.assertEqual(len(np.unique(e, axis=0)), len(e))
        reverse = e[:, ::-1]
        np.testing.assert_array_equal(e[np.lexsort(e.T)], reverse[np.lexsort(reverse.T)])
        print(len(self.links), 'links', len(m['positions']), 'vertices', len(f), 'triangles',
              'min area mm2', round(area.min(), 5), 'minimum facing', round(facing.min(), 4))

    def test_chain(self):
        self.assertEqual(len(crossings(self.mesh)), 0)
        count = len(self.links)
        np.testing.assert_array_equal(abs(_linking(self.links.mean(2))), np.ones(count))
        faces = self.faces.reshape(count, -1, 3, 3)
        centre, radius = _bounds(faces.reshape(count, -1, 3))
        close = (abs(centre[:, None]-centre) <= radius[:, None]+radius+.5).all(2)
        i, j = np.where(np.triu(close, k=1))
        gap = min(_clearance(faces[a], faces[b], .5) for a, b in zip(i, j))
        self.assertGreater(gap, .05)
        print('Linked pairs', count, 'all link gaps >=', round(gap, 5))

    def test_tuck(self):
        centres = self.links.mean((1, 2))
        self.assertTrue(1490. < centres[0, 1] < 1498.)
        front = centres[:, 2] > 42.
        shirt = _surface(self.body)[self.body['kind'][self.body['triangles'][:, 0]] == 1]
        hidden = _hidden(centres, shirt)
        self.assertTrue(hidden[0])
        self.assertTrue(15 <= np.sum(front & hidden) <= 25)
        self.assertEqual(np.count_nonzero(hidden != np.roll(hidden, 1)), 2)
        print('Centre height mm', round(centres[0, 1], 3), 'front link centres covered',
              np.sum(hidden & front), '/', front.sum())

    def test_clearance(self):
        opened, closed, body = map(_surface, (self.head, self.lid, self.body))
        for weight in (0., .5, 1.):
            gap = _clearance(self.faces, opened+(closed-opened)*weight, .8)
            print('Blink', weight, 'skin gap >=', round(gap, 5))
            self.assertGreater(gap, .05)
        gap = _clearance(self.faces, body, .8)
        self.assertGreater(gap, .05)
        sling = _clearance(self.faces, _surface(KasperSling.build(self.body)), 2.)
        self.assertGreater(sling, .5)
        surface = np.vstack((opened, body))
        lo, hi = surface.min(1), surface.max(1)
        distances = []
        for link in self.links.reshape(len(self.links), -1, 3):
            near = ((lo <= link.max(0)+2.) & (hi >= link.min(0)-2.)).all(1)
            self.assertTrue(near.any())
            distances.append(_nearest(link, surface[near]))
        self.assertLess(max(distances), 1.)
        print('Body / strap gaps >=', round(gap, 5), round(sling, 5),
              'support upper bound median / max mm', np.percentile(distances, [50, 100]))


if __name__ == '__main__':
    unittest.main()
