"""Приёмка дополнительной съёмки №37 без старых листов, аудио и доступа в сеть."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import VoiceDelivery as vo
import ElevenTakes as eleven


class TestWarmReelVoice(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.voices = self.root / "Voices"
        self.voices.mkdir()
        self.rows = vo.reel37()

    def run_part(self, *args, success=True):
        cmd = [sys.executable, "-B", vo.__file__, "--part", "37", "--voices", self.voices, *args]
        # Имитируем однобайтовую кодировку перенаправленного вывода на Windows.
        result = subprocess.run(cmd, capture_output=True, env=dict(os.environ, PYTHONIOENCODING="cp1251"))
        self.assertEqual(result.returncode, 0 if success else 1, result.stderr)
        return result.stdout.decode("utf-8")

    def test_cues(self):
        self.assertEqual(len(self.rows), 9)
        self.assertEqual(sum(len(row["text"]) for row in self.rows), 256)
        source = (vo.BASE / "Source/Posadka35/PosadkaWarmRun.h").read_text(encoding="utf-8")
        for row in self.rows:
            cue = '"{key}",Voice::{speaker},"{text}",'.format(**row)
            self.assertEqual(source.count(cue), 1, row["key"])
            self.assertGreaterEqual(12 * (row["limit_ms"] - 300), 1000 * len(row["text"]))
            # Проверяем последнее допустимое значение и выход на один сэмпл.
            raw = b"\x10\x02" * (row["limit_ms"] * 24)
            eleven.validate(raw, row)
            with self.assertRaises(ValueError):
                eleven.validate(raw + b"\x10\x02", row)

    def test_pending_subset_and_rejections(self):
        path = self.root / "NightTake/lines37_reel.json"
        path.parent.mkdir()
        oven = next(r for r in self.rows if r["key"] == "m37_reel_oven")

        def write(row):
            path.write_text(json.dumps([row], ensure_ascii=False), encoding="utf-8-sig")

        write(oven)
        self.assertEqual(eleven.sheet(path), [oven])  # Заказ последнего дубля
        with patch.object(vo, "SHEETS", self.root / "Convoy"), self.assertRaises(ValueError):
            vo.reel37()  # В исходном листе нужны все девять
        for change in (dict(key="m37_reel_chat"), dict(speaker="Utug"),
                       dict(limit_ms=2401), dict(text=oven["text"] + "!")):
            with self.subTest(change=change), self.assertRaises(ValueError):
                write({**oven, **change})
                eleven.sheet(path)

    def test_delivery(self):
        self.assertEqual(json.loads(self.run_part("--pending")), self.rows)
        self.run_part("--require-all", success=False)
        source = self.root / "in"
        source.mkdir()
        for i, row in enumerate(self.rows):
            (source / (row["key"] + ".pcm")).write_bytes(bytes([i, 3]) * 2400)
        self.run_part("--source", source, "--require-all")
        self.assertEqual(json.loads(self.run_part("--pending")), [])
        for path in source.iterdir():
            self.assertEqual((self.voices / "37" / path.name).read_bytes(), path.read_bytes())
        first = source / "m37_reel_hello.pcm"
        original = first.read_bytes()
        first.write_bytes(b"\x10\x02" * 2400)
        self.run_part("--source", source, success=False)
        self.assertEqual((self.voices / "37" / first.name).read_bytes(), original)
        (self.voices / "37/m37_reel_crust.pcm").write_bytes(original)
        self.run_part("--require-all", success=False)


if __name__ == "__main__":
    unittest.main()
