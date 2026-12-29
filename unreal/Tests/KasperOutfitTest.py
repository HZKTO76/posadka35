"""Keep both outfits on the same revision and the inputs usable by RestoreData."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import KasperBake
from KasperOutfit import stage


class Outfits(unittest.TestCase):
    def setUp(self):
        scratch = tempfile.TemporaryDirectory()
        self.addCleanup(scratch.cleanup)
        self.root = Path(scratch.name)
        self.src = self.root/'ppl'
        self.dest = self.root/'export'
        self.src.mkdir()
        self.revision = b'first'
        self.sequence = []

        def assemble(src, reference, *, melange):
            self.sequence.append(melange)
            return self.revision+bytes([melange]), {}, None, None

        def sheets(src, out, *unused, melange):
            out.mkdir(parents=True)
            for name in ('body', 'body_n') if melange else ('body', 'body_n', 'face', 'face_r', 'face_n'):
                (out/(name+'.png')).write_bytes(self.revision+name.encode()+bytes([melange]))

        self._substitute(patch.object(KasperBake, 'assemble', assemble))
        self._substitute(patch.object(KasperBake, 'textures', sheets))

    def _substitute(self, substitute):
        substitute.start()
        self.addCleanup(substitute.stop)

    def test_rebuild_both(self):
        KasperBake.bake(self.src, self.dest, melange=True)
        self.revision = b'second'
        KasperBake.bake(self.src, self.dest)
        self.assertEqual(self.sequence, [False, True, False, True])
        stage(self.dest, self.root/'view')
        for f in self.dest.rglob('*'):
            if f.is_dir():
                self.assertRegex(f.name, '^[a-z]+$')
            elif f.suffix != '.json':
                self.assertTrue(f.read_bytes().startswith(b'second'))
        self.assertEqual((self.root/'view/kasper/body.png').read_bytes(), b'secondbody\x01')
        self.assertEqual((self.root/'view/kasper/face.png').read_bytes(), b'secondface\x00')
        with self.assertRaises(ValueError):
            KasperBake.bake(self.src, self.dest, reference=True)

    def test_incomplete_bake_does_not_publish(self):
        KasperBake.bake(self.src, self.dest)
        self.assertEqual(self.sequence, [False])
        initial = (self.dest/'kasper.json').read_bytes()
        self.revision = b'failed'
        original = KasperBake.assemble

        def fail(src, reference, *, melange):
            if melange:
                raise RuntimeError('Bad outfit')
            return original(src, reference, melange=melange)

        with patch.object(KasperBake, 'assemble', fail), self.assertRaisesRegex(RuntimeError, 'Bad outfit'):
            KasperBake.bake(self.src, self.dest, melange=True)
        self.assertFalse((self.dest/'kasper_melange.json').exists())
        self.assertEqual((self.dest/'kasper.json').read_bytes(), initial)
        for name, digest in json.loads(initial)['outputs'].items():
            self.assertEqual(hashlib.sha256((self.dest/name).read_bytes()).hexdigest(), digest)

    def test_seated_refresh(self):
        with patch('KasperSeat.fit') as fit, patch('KasperSeat.encode', side_effect=[b'pose1', b'pose2']):
            KasperBake.bake(self.src, self.dest, seated=True)
            pose = self.dest/'runtime/kasper_seated.pose'
            self.assertEqual(pose.read_bytes(), b'pose1')
            KasperBake.bake(self.src, self.dest)
            self.assertEqual(pose.read_bytes(), b'pose2')
            self.assertEqual(self.sequence, [False, True, False, True])
            self.assertEqual(fit.call_count, 2)
            fit.side_effect = ValueError('Defective sitting pose')
            self.revision = b'failed'
            with self.assertRaisesRegex(ValueError, 'Defective'):
                KasperBake.bake(self.src, self.dest, seated=True)
            self.assertEqual(pose.read_bytes(), b'pose2')
            self.assertTrue((self.dest/'runtime/kasper_melange.rig').read_bytes().startswith(b'first'))

    def test_carry_refresh(self):
        with patch('KasperSeat.fit'), patch('KasperHang.fit'), patch('KasperCarry.fit') as held, \
                patch('KasperSeat.encode', side_effect=[b'P35S1', b'P35Sa', b'P35S2', b'P35Sb', b'P35S3']):
            KasperBake.bake(self.src, self.dest, carry=True)
            pair = self.dest/'runtime/kasper_carry.pose'
            sitting = self.dest/'runtime/kasper_seated.pose'
            self.assertEqual(pair.read_bytes(), b'P35Ca')
            self.assertEqual(sitting.read_bytes(), b'P35S1')
            KasperBake.bake(self.src, self.dest)
            self.assertEqual(pair.read_bytes(), b'P35Cb')
            self.assertEqual(sitting.read_bytes(), b'P35S2')
            held.side_effect = ValueError('Broken elbow')
            with self.assertRaisesRegex(ValueError, 'Broken elbow'):
                KasperBake.bake(self.src, self.dest)
            self.assertEqual(pair.read_bytes(), b'P35Cb')
            self.assertEqual(sitting.read_bytes(), b'P35S2')

    def test_reject_stale_pair(self):
        KasperBake.bake(self.src, self.dest, melange=True)
        (self.dest/'kasper/melange/body.png').write_bytes(b'other')
        with self.assertRaisesRegex(ValueError, 'Output mismatch'):
            stage(self.dest, self.root/'wrong')
        self.assertFalse((self.root/'wrong').exists())


if __name__ == '__main__':
    unittest.main()
