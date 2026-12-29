"""Checks on the final cage used by both UE Kasper outfits. Lengths in mm."""
import unittest

import numpy as np

import KasperBake
import KasperBody
import KasperCurb
import KasperGather
import KasperJaw
import KasperSeat
import KasperSkin
import KasperStubble
import KasperTrim
from KasperContoursScan import _profiles
from KasperGroomTest import hits
from KasperSeatScan import _crossings
from KasperSpecsTest import _clearance
from KasperCurbTest import _linking


def triangles(mesh):
    return mesh['positions'][mesh['triangles']].astype(float)*1000.


class JawTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.old = KasperBake.expressions('../ppl/kasper_cine.json')
        for mesh in cls.old:
            for value in mesh.values():
                if isinstance(value, np.ndarray):
                    value.flags.writeable = False
        cls.heads = [tuple(KasperJaw.fit(h, grey) for h in cls.old) for grey in (False, True)]

    def test_scope(self):
        for pair in self.heads:
            for old, new in zip(self.old, pair):
                x, y, z = old['positions'].astype(float).T*1000.
                fixed = ((old['source_uv'][:, 1] > .86) | (y >= 1629.) | (y < 1517.) |
                         ((abs(x) < 56.) & (y > 1582.)))
                for key in ('positions', 'ao'):
                    np.testing.assert_array_equal(old[key][fixed], new[key][fixed])
                for key in ('uv', 'triangles', 'source_vertex', 'joints', 'weights', 'source_uv'):
                    np.testing.assert_array_equal(old[key], new[key])
                ids = new['source_vertex']
                first = np.unique(ids, return_index=True)[1]
                for key in ('positions', 'normals', 'ao'):
                    np.testing.assert_array_equal(new[key], new[key][first[ids]])
            for key in ('positions', 'normals'):
                np.testing.assert_array_equal(pair[0][key]-pair[1][key], self.old[0][key]-self.old[1][key])

    def test_shape(self):
        def sections(h):
            return _profiles(h['positions'].astype(float)*1000., h['triangles'])
        old = sections(self.old[0])
        for grey, (head, _) in enumerate(self.heads):
            new = sections(head)
            fold = new['folds']['front_x0']
            self.assertTrue(.6 < fold['depth_below_chord_mm'] < 2.)
            self.assertLess(fold['peak_turn']['degrees'], 24.)
            for k, v in new['peak_turn'].items():
                self.assertLess(v['degrees'], old['peak_turn'][k]['degrees'])
            for level in ('1560', '1580', '1600'):
                delta = old['widths_mm_by_y'][level]-new['widths_mm_by_y'][level]
                if grey:
                    self.assertTrue(8. < delta < 27.)
                else:
                    # The fourth portrait has fuller cheeks at mouth height.
                    self.assertTrue(-6. < delta < -1.)
            print('Chin and under-ear width', fold, new['widths_mm_by_y']['1600'])

    def test_surface(self):
        def area(mesh):
            a, b, c = triangles(mesh).transpose(1, 0, 2)
            n = np.cross(b-a, c-a)
            size = np.linalg.norm(n, axis=1)
            return n/size[:, None], size
        for pair in self.heads:
            for old, new in zip(self.old, pair):
                n, a = area(old)
                m, b = area(new)
                faces = new['triangles']
                mapped = np.any(old['positions'] != new['positions'], axis=1)[faces].any(1)
                self.assertGreater((m*n).sum(1).min(), .40)
                self.assertGreater((b/a).min(), .55)
                self.assertLess((b/a).max(), 2.)
                self.assertGreater((m[mapped, None]*new['normals'][faces[mapped]]).sum(2).min(), .75)
                self.assertEqual(len(_crossings(new['positions'].astype(float)*1000., faces)), 0)

    def test_necklace(self):
        for grey, (head, shut) in enumerate(self.heads):
            raw = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
            body = KasperBake.fit_clothes(raw, head)
            body = KasperSkin.layout(KasperGather.fit(body) if grey else body)
            chain = KasperCurb.build(head, body)
            self.assertEqual(len(_crossings(chain['positions'].astype(float)*1000., chain['triangles'])), 0)
            links = triangles(chain)
            loops = chain['positions'].astype(float).reshape(112, 14, 6, 3).mean(2)*1000.
            np.testing.assert_array_equal(np.abs(_linking(loops)), np.ones(112))
            rings = links.reshape(112, -1, 3, 3)
            gap = min(_clearance(rings[i-1], v, .4) for i, v in enumerate(rings))
            print('Adjacent links gap (mm)', gap)
            self.assertGreater(gap, .05)
            for skin in (head, shut):
                gap = _clearance(links, triangles(skin), 1., vertex_edges=True)
                self.assertGreater(gap, .05)
            for suit in ([body, KasperSeat.fit(body)] if grey else [body]):
                xyz = triangles(suit)
                yarn = _clearance(links, xyz, 1., vertex_edges=True)
                space = _clearance(triangles(head), xyz, 1., vertex_edges=True)
                self.assertGreater(yarn, .05)
                self.assertGreater(space, .5)
                print('Chain to skin, chain to collar, skin to jersey (mm)', gap, yarn, space)

    def test_beard(self):
        for grey, (head, shut) in enumerate(self.heads):
            beard = KasperBake.groom(head, 'beard')
            if grey:
                beard = KasperTrim.fit(head, 'beard', beard)
            stubble = triangles(KasperStubble.build(head))
            v = stubble[:, 2:]-stubble[:, :2]
            stubble[:, :2] += .15*v/np.linalg.norm(v, axis=2, keepdims=True)
            for skin in (head, shut):
                self.assertEqual(hits(skin, beard).sum(), 0)
                self.assertGreater(_clearance(stubble, triangles(skin), .25), .012)


if __name__ == '__main__':
    unittest.main()
