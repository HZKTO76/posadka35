"""The yellow jersey must not repeat the red band on the collar or at the cuffs."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

import numpy as np

import KasperBake
import KasperBody
import KasperGather
import KasperHead
import KasperRamen as tee
import KasperSkin
from KasperOutfit import stage


class Print(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        head = KasperBake.portrait(KasperHead.decode(
            '../ppl/kasper_cine.json', dict(smileL=.16, smileR=.13)))
        original = KasperBody.decode('../ppl/kasper.json', float(head['cut'][0]))
        cls.body = KasperSkin.layout(KasperGather.fit(KasperBake.fit_clothes(original, head)))
        cls.mapped = tee.layout(cls.body)

    def test_charts(self):
        before, after = self.body, self.mapped
        panels, folds = tee._pieces(after)
        for name in before.keys()-{'uv'}:
            np.testing.assert_array_equal(before[name], after[name])
        uv = after['uv']*tee.SIZE
        changed = np.flatnonzero((before['uv'] != after['uv']).any(1))
        np.testing.assert_array_equal(changed, np.unique(folds))
        self.assertFalse(np.intersect1d(changed, panels).size)
        self.assertGreater(uv[changed, 0].min()-uv[panels, 0].max(), 21.)
        areas = np.diff(uv[folds], axis=1)
        self.assertGreater(abs(np.linalg.det(areas)).min(), .08)
        strips = (uv[folds, 1]-tee._BINDINGS[1])//24
        self.assertTrue((np.ptp(strips, axis=1) == 0.).all())
        self.assertEqual(set(strips.ravel()), set(range(4)))
        with self.assertRaisesRegex(ValueError, 'Overlap'):
            collision = before['uv'].copy()
            collision[panels[0]] = (1865./2240., 508./1136.)
            tee.layout(dict(before, uv=collision))

    def test_dye(self):
        y, x = np.mgrid[920:1450, -211:212:2]
        p = np.column_stack((x.ravel(), y.ravel(), np.full(x.size, 250.)))
        result = tee.printing(p, np.full(len(p), 165.)).reshape(*x.shape, 3)
        self.assertTrue(np.isfinite(result).all())
        red, green, blue = np.moveaxis(result, -1, 0)
        dark = (red < 56.) & (green < 52.)
        white = (green > 187.) & (blue > 150.)
        for lo, hi in [(1314, 1356), (1361, 1414)]:
            self.assertGreater(np.sum(dark & (y > lo) & (y < hi)), 900)
        self.assertGreater(np.sum(white & (y > 1230) & (y < 1275)), 700)
        self.assertGreater(red[y < 1180].std(), 43.)
        response = tee.roughness(p)
        self.assertTrue(((response >= 190) & (response <= 224)).all())
        self.assertLess(response[y.ravel() < 1180].mean(), response[y.ravel() > 1360].mean()-10.)


class ThirdOutfit(unittest.TestCase):
    def test_refresh_and_failure(self):
        with TemporaryDirectory() as tmp:
            source = Path(tmp)
            dest = source/'out'
            with patch.object(KasperBake, '_write') as write:
                KasperBake.bake(source, dest, ramen=True)
                self.assertEqual(write.call_count, 2)
                self.assertEqual(write.call_args.kwargs, dict(ramen=True))
                (dest/'kasper_ramen.json').write_text('{}')
                write.reset_mock()
                KasperBake.bake(source, dest)
                self.assertEqual(write.call_args.kwargs, dict(ramen=True))
                with self.assertRaises(ValueError):
                    KasperBake.bake(source, dest, reference=True)
                def fail(src, root, reference, melange, *, ramen=False):
                    if ramen:
                        raise ValueError('Bad print')
                    (root/'runtime/kasper.rig').write_bytes(b'new')
                write.side_effect = fail
                (dest/'runtime').mkdir()
                rig = dest/'runtime/kasper.rig'
                rig.write_bytes(b'old')
                with self.assertRaisesRegex(ValueError, 'Bad print'):
                    KasperBake.bake(source, dest)
                self.assertEqual(rig.read_bytes(), b'old')
            with self.assertRaises(ValueError):
                KasperBake.assemble(source, False, melange=True, ramen=True)
            with self.assertRaises(ValueError):
                stage(dest, source/'invalid', '../ramen')


if __name__ == '__main__':
    unittest.main()
