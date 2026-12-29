"""Regression for the final Kasper eye openings, with NumPy and SciPy.

From unreal/ run PYTHONPATH=Content/Python/Kasper python3 -B Tests/KasperLidsTest.py
"""
from pathlib import Path
import unittest

import numpy as np

import KasperContour
import KasperEyes
import KasperGroom
import KasperHead
import KasperLids
from KasperEyesTest import front, rotated
from KasperGroomTest import hits
from KasperStanceTest import crossings


def _opening(head, eyes, index, step=.125):
    """Front portrait projected onto the plane of this eye, units in mm."""
    centre = head['eyes']['centers'][index]
    camera = np.array([.004, 1.637, 1.186])-centre

    def project(mesh):
        rel = mesh['positions'].astype(float)-centre
        rel[:, :2] = ((rel[:, :2]*camera[2]-camera[:2]*rel[:, 2:]) /
                      (camera[2]-rel[:, 2:]))
        return dict(mesh, positions=centre+rel)

    projected = project(eyes)
    x, y, eye = front(projected, centre, step)
    skin = front(project(head), centre, step)[2]
    visible = eye > skin
    pole = np.flatnonzero(eyes['joints'][:, 0] == 25+index)[0]
    px, py = (projected['positions'][pole]-centre)[:2]*1000.

    # Only count triangles outside the 6.23 mm outer limbus ring in
    # KasperEyes._paint, on the visible hemisphere of this same eye.
    axis = eyes['normals'][pole].astype(float)
    direction = (eyes['positions'].astype(float)-centre)*1000.
    radius = np.linalg.norm(np.cross(direction, axis), axis=1)
    white = (radius >= 6.23-1.e-4) & (eyes['joints'][:, 0] == 25+index)
    tri = eyes['triangles']
    sclera = dict(projected, triangles=tri[white[tri].all(axis=1)])
    outer = front(sclera, centre, step)[2]
    area = np.count_nonzero(visible & (outer == eye))*step**2
    return abs(px-x[visible].mean()), abs(py-y[visible].mean()), area, np.ptp(y[visible])


class Lids(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = Path('../ppl/kasper_cine.json')
        expression = {'smileL': .16, 'smileR': .13}

        def pose(**weights):
            head = KasperHead.decode(source, dict(expression, **weights))
            return KasperContour.fit(KasperHead.portrait(head))

        opened = pose()
        closed = KasperEyes.close_lids(opened, pose(blinkL=1., blinkR=1.))
        cls.before = (opened, closed)
        cls.after = tuple(map(KasperLids.fit, cls.before))
        cls.eyes = KasperEyes.build(opened['eyes'])

    def test_static_globes_and_uv(self):
        for before, after in zip(self.before, self.after):
            for key in ('triangles', 'joints', 'weights', 'uv', 'ao', 'source_vertex'):
                np.testing.assert_array_equal(before[key], after[key])
            rebuilt = KasperEyes.build(after['eyes'])
            for key, values in self.eyes.items():
                np.testing.assert_array_equal(rebuilt[key], values)
            np.testing.assert_allclose(np.linalg.norm(after['normals'], axis=1),
                                       1., atol=2.e-7)
            _, first, ids = np.unique(after['source_vertex'], return_index=True,
                                      return_inverse=True)
            p = after['positions']
            np.testing.assert_array_equal(p, p[first[ids.ravel()]])

    def test_visible_area(self):
        for i in range(2):
            old = _opening(self.before[0], self.eyes, i)
            new = _opening(self.after[0], self.eyes, i)
            print('Eye', 25+i, 'centroid offset XY mm, sclera mm², height mm',
                  np.round(old, 3), '->', np.round(new, 3))
            self.assertLess(new[0], min(.16, .25*old[0]))
            self.assertLess(new[1], .6*old[1])
            self.assertTrue(.70*old[2] < new[2] < .92*old[2])
            self.assertTrue(6.5 < new[3] < old[3]-.6)

    def test_closed(self):
        for centre in self.after[0]['eyes']['centers']:
            for yaw in (-35., 0., 35.):
                for pitch in (-15., 0., 15.):
                    def depth(mesh):
                        angle = np.radians(pitch)
                        s, c = np.sin(angle), np.cos(angle)
                        r = np.array([[1., 0., 0.], [0., c, -s], [0., s, c]])
                        p = rotated(mesh, centre, yaw)['positions']
                        moved = dict(mesh, positions=(p-centre)@r+centre)
                        return front(moved, centre, .125)[2]
                    globe = depth(self.eyes)
                    self.assertFalse((globe > depth(self.after[1])).any(), (yaw, pitch))

    def test_no_new_crossings(self):
        # Include both moved and stationary triangles around the sockets.
        head = self.before[0]
        p = head['positions']
        tri = head['triangles']
        region = (abs(p[:, 1]-1.66) < .025) & (p[:, 2] > .105)
        faces = tri[region[tri].any(axis=1)]

        def pairs(v):
            return set(map(tuple, crossings(dict(positions=v, triangles=faces))))

        def directions(v):
            a, b, c = v[tri].astype(float).transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            return n/np.linalg.norm(n, axis=1, keepdims=True)

        for t in np.linspace(0., 1., 9):
            a, b = [(1.-t)*o['positions']+t*s['positions']
                    for o, s in (self.before, self.after)]
            dot = (directions(a)*directions(b)).sum(1).min()
            before, after = pairs(a), pairs(b)
            print('Blink', t, 'min face dot', round(dot, 4), 'socket pairs',
                  len(before), '->', len(after), 'new', len(after-before))
            self.assertGreater(dot, .8)
            self.assertFalse(after-before)

    def test_lashes(self):
        opened, closed = self.after
        lashes, target = KasperGroom.lash_pair(opened, closed)
        guides = opened['hair']['lash']
        indices = opened['triangles'][guides['triangle']]
        worst = 0.
        for t in np.linspace(0., 1., 9):
            p = (1.-t)*opened['positions']+t*closed['positions']
            v = (1.-t)*lashes['positions']+t*target['positions']
            n = (1.-t)*lashes['normals']+t*target['normals']
            roots = v.reshape(-1, 3, 2, 3)[:, 0].astype(float).mean(1)
            ref = np.einsum('ij,ijk->ik', guides['barycentric'].astype(float), p[indices])
            worst = max(worst, np.linalg.norm(ref-roots, axis=1).max()*1000.)
            tri = lashes['triangles']
            a, b, c = v[tri].astype(float).transpose(1, 0, 2)
            self.assertTrue(((np.cross(b-a, c-a)[:, None]*n[tri]).sum(2) > 0.).all())
            strands = dict(lashes, positions=v)
            self.assertFalse(hits(dict(opened, positions=p), strands).any())
            self.assertFalse(hits(self.eyes, strands).any())
        print('Lashes', len(indices), 'max root error mm', round(worst, 7))
        self.assertLess(worst, .0005)


if __name__ == '__main__':
    unittest.main()
