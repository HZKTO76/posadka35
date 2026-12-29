"""Real P35H atlas checks and synthetic skin samples in millimetres."""
import unittest
from unittest.mock import patch

import numpy as np
from PIL import Image

import KasperBake
import KasperComplexion
import KasperDermis as skin
import KasperHead
import KasperJaw
from KasperContourTest import _sample


def _fields(points):
    channels = tuple(np.zeros_like(points) for _ in range(3))
    skin.apply(points, *channels)
    return channels


def _patch(step, x=58., y=1615., z=141.):
    xy = np.arange(-12., 12., step)
    u, v = np.meshgrid(xy, xy)
    p = np.stack((x+.85*u, y+v, z-.53*u), axis=2).astype('f4')
    return np.pad(p, ((2, 2), (2, 2), (0, 0)))


class DermisTest(unittest.TestCase):
    def test_physical_alignment(self):
        points = _patch(.125)
        points.flags.writeable = False
        first = _fields(points)
        second = _fields(points)
        reflected = _fields(points[:, ::-1])
        left = _fields(points*[-1., 1., 1.])
        for i, (a, b, c) in enumerate(zip(first, second, reflected, strict=True)):
            np.testing.assert_array_equal(a, b)
            # Reversing the U direction reverses the relief slope only.
            flip = [-1., 1., 1.] if i == 1 else [1., 1., 1.]
            np.testing.assert_allclose(a, c[:, ::-1]*flip, atol=1.e-6)
            self.assertTrue(np.isfinite(a).all())
            np.testing.assert_array_equal(a[points[:, :, 1] == 0.], 0.)
        color, normal, response = first
        np.testing.assert_array_equal(normal[:, :, 2], 0.)
        np.testing.assert_array_equal(response[:, :, 1:], 0.)
        self.assertLess(np.abs(normal).max(), .111)
        self.assertGreater(np.std(normal[:, :, 0]), .005)
        self.assertGreater(np.std(response[:, :, 0]), 1.)
        corr = np.corrcoef(color[:, :, 0].ravel(), left[0][:, :, 0].ravel())[0, 1]
        self.assertLess(abs(corr), .55)
        self.assertTrue(.001 < np.mean(color[:, :, 1] < -20.) < .12)

    def test_filtering(self):
        # Sample the same physical square on the dense and coarse charts.
        fine, coarse = [_fields(_patch(step)) for step in (.125, .5)]
        for k in (0, 2):
            a, b = fine[k][6:-6:4, 6:-6:4, 0], coarse[k][3:-3, 3:-3, 0]
            self.assertGreater(np.corrcoef(a.ravel(), b.ravel())[0, 1], .92)
        self.assertLess(np.std(coarse[1]), np.std(fine[1]))
        self.assertLess(np.std(coarse[0]), np.std(fine[0]))

    def test_exclusions(self):
        for centre in ((26., 1660., 144.), (-26., 1660., 144.),
                       (2., 1595., 160.), (-1., 1625., 170.), (60., 1580., 35.)):
            for field in _fields(_patch(.25, *centre)):
                np.testing.assert_array_equal(field, 0.)
        with self.assertRaisesRegex(ValueError, 'padding'):
            _fields(_patch(.25)[2:-2, 2:-2])

    def test_chart_seam(self):
        base = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        head = KasperJaw.fit(base)
        # The grey pose samples the same skin at the same UVs.
        grey = KasperJaw.fit(base, melange=True)
        for key in ('uv', 'triangles', 'source_vertex'):
            np.testing.assert_array_equal(head[key], grey[key])
        uv, src, tri = (head[k] for k in ('uv', 'source_vertex', 'triangles'))
        jaw = uv[:, 1] < .80
        neck = (uv[:, 1] > .82) & (uv[:, 0] > .42)
        common = np.intersect1d(src[jaw], src[neck])
        edges = np.column_stack((tri.ravel(), np.roll(tri, 1, axis=1).ravel()))
        edges = edges[np.isin(src[edges], common).all(1)]
        paths = []
        for island in (jaw, neck):
            group = edges[island[edges].all(1)]
            ids = np.sort(group, axis=1)
            pair, count = np.unique(ids, return_counts=True, axis=0)
            cut = pair[count == 1]
            order = np.argsort(src[cut], axis=1)
            cut = np.take_along_axis(cut, order, axis=1)
            paths.append(cut[np.lexsort(src[cut].T)])
        self.assertEqual(len(paths[0]), 96)
        np.testing.assert_array_equal(src[paths[0]], src[paths[1]])
        sheets = [Image.new('RGB', size, value) for size, value in zip(
            (KasperComplexion.SIZE, KasperComplexion.SIZE, (1024, 2048)),
            ('#d39783', '#8080ff', '#8df103'), strict=True)]
        apply = skin.apply
        probes = []

        def record(xyz, rgb, n, packed):
            mask = skin._mask(*np.moveaxis(xyz, -1, 0)) > .5
            previous = rgb[mask, 1], n[mask, 0], packed[mask, 0]
            apply(xyz, rgb, n, packed)
            fields = (rgb[mask, 1], n[mask, 0], packed[mask, 0])
            spread = [float(np.std(a-b)) for a, b in zip(fields, previous, strict=True)]
            probes.append(len(previous[0]))
            print('Skin probes', probes[-1], 'std of changes (G, Nx, Rrough)', np.round(spread, 4))
            self.assertTrue(2. < spread[0] < 7.)
            self.assertTrue(.002 < spread[1] < .04)
            self.assertTrue(1. < spread[2] < 6.)

        with patch.object(skin, 'apply', record):
            KasperComplexion.finish(head, sheets)
        self.assertEqual(len(probes), 2)
        self.assertGreater(probes[0], 500000)
        self.assertGreater(probes[1], 40000)
        t = np.linspace(0., 1., 21)[:, None]
        for sheet in sheets:
            values = []
            for chain in paths:
                a, b = uv[chain].transpose(1, 0, 2)
                sample = a[:, None]+t*(b-a)[:, None]
                values.append(_sample(sheet, sample.reshape(-1, 2)))
            diff = np.abs(values[0]-values[1])
            print('Face seam', sheet.size, 'probes', len(values[0]),
                  'mean/max', np.round([diff.mean(), diff.max()], 3))
            self.assertLess(diff.mean(), .1)
            self.assertLess(diff.max(), 2.)


if __name__ == '__main__':
    unittest.main()
