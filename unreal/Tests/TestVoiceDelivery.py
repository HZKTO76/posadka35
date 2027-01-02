"""Тест загрузки в отдельный временный каталог. Никаких обращений к ElevenLabs."""
from collections import Counter
import contextlib
import io
import json
import sys
from unittest.mock import patch
from pathlib import Path
import tempfile
import unittest
import wave

import VoiceDelivery as vo


class TestVoices(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.src = Path(tmp.name)/"in"
        self.dst = Path(tmp.name)/"out"
        self.src.mkdir()
        self.group = vo.schedule()["47"]
        self.item = self.group[0]
        self.key = self.item["key"]
        self.take = (vo.VOICES/"47"/"swap.pcm").read_bytes()

    def run_test(self):
        with contextlib.redirect_stdout(io.StringIO()):
            return vo.accept("47", self.group, self.dst, self.src)

    def test_closed_and_new(self):
        # The missing-file case must fail even for a scoped acceptance run.
        for scope, count in ((["--through", "63"], 653), (["--through", "78"], 1024),
                             (["--part", "79"], 18), (["--through", "79"], 1042),
                             (["--part", "80"], 21), (["--through", "80"], 1063),
                             (["--part", "81"], 16), (["--part", "82"], 24), (["--part", "83"], 24), (["--part", "84"], 25), (["--part", "85"], 26), (["--part", "86"], 29), (["--part", "87"], 31), (["--part", "88"], 24), (["--through", "88"], 1262), (["--part", "89"], 31), (["--through", "89"], 1293), (["--part", "90"], 30), (["--through", "90"], 1323), (["--part", "91"], 28), (["--through", "91"], 1351), (["--part", "92"], 27), (["--through", "92"], 1378), (["--part", "93"], 52),
                             (["--through", "93"], 1430), (["--part", "37"], 9), ([], 1439)):
            with patch.object(sys, "argv", ["check", "--voices", str(self.src), *scope, "--pending"]), \
                    contextlib.redirect_stdout(io.StringIO()) as stream, contextlib.redirect_stderr(io.StringIO()):
                vo.main()
                self.assertEqual(len(json.loads(stream.getvalue())), count)
            with patch.object(sys, "argv", ["check", "--voices", str(self.src), *scope, "--require-all"]), \
                    contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
                with self.assertRaisesRegex(ValueError, "Нет дублей"):
                    vo.main()

    def test_catalog(self):
        source = "".join(p.read_text(encoding="utf-8") for p in (vo.BASE/"Source/Posadka35").glob("*.h"))
        for group in vo.schedule().values():
            for line in group:
                self.assertIn(line["text"], source, line["key"])

    def test_pending(self):
        groups = vo.schedule()
        self.assertEqual([len(groups[p]) for p in ("48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91", "92", "93")], [29, 24, 33, 25, 25, 13, 28, 16, 18, 22, 14, 28, 33, 9, 35, 32, 25, 20, 28, 27, 26, 34, 34, 28, 25, 24, 18, 16, 22, 20, 24, 18, 21, 16, 24, 24, 25, 26, 29, 31, 24, 31, 30, 28, 27, 52])
        self.assertEqual(sum(len(rows) for rows in groups.values()), 1439)
        self.assertEqual(Counter(r["speaker"] for r in groups["37"]), {"Tsarev": 6, "Utug": 3})
        self.assertEqual(Counter(r["speaker"] for r in groups["93"]),
                         {"Tsarev": 16, "Utug": 21, "Dyusha": 6, "Roma": 5, "Gosha": 3, "Vitya": 1})
        self.assertEqual({r["limit_ms"] for r in groups["93"]}, {2700})
        self.assertEqual(sum(len(r["text"]) for r in groups["93"]), 1268)
        self.assertTrue(all(r["key"].startswith("m93_") for r in groups["93"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["92"]),
                         {"Utug": 10, "Tsarev": 10, "Vitya": 7})
        self.assertEqual(sum(len(r["text"]) for r in groups["92"]), 704)
        self.assertTrue(all(r["key"].startswith("m92_") for r in groups["92"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["91"]),
                         {"Utug": 14, "Tsarev": 5, "Prosecutor": 9})
        self.assertEqual({r["key"] for r in groups["91"] if r["limit_ms"] == 2300}, {"m91_place", "m91_two"})
        self.assertEqual(Counter(r["limit_ms"] for r in groups["91"]), {2300: 2, 3000: 26})
        self.assertEqual(sum(len(r["text"]) for r in groups["91"]), 641)
        self.assertTrue(all(r["key"].startswith("m91_") for r in groups["91"]))
        replay = {"m90_offer", "m90_names", "m90_window"}
        self.assertEqual({part for part in groups if any(r["key"] in replay for r in groups[part])}, {"90"})
        self.assertEqual(Counter(r["speaker"] for r in groups["90"]),
                         {"Utug": 10, "Tsarev": 12, "Officer": 3, "Ilya": 4, "Gosha": 1})
        self.assertEqual({r["limit_ms"] for r in groups["90"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["90"]), 764)
        self.assertTrue(all(r["key"].startswith("m90_") for r in groups["90"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["89"]), {"Utug": 18, "Tsarev": 13})
        self.assertEqual({r["limit_ms"] for r in groups["89"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["89"]), 729)
        self.assertTrue(all(r["key"].startswith("m89_") for r in groups["89"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["88"]), {"Utug": 9, "Tsarev": 9, "Roma": 6})
        self.assertEqual({r["limit_ms"] for r in groups["88"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["88"]), 586)
        self.assertTrue(all(r["key"].startswith("m88_") for r in groups["88"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["87"]), {"Utug": 15, "Tsarev": 13, "Roma": 3})
        self.assertEqual({r["limit_ms"] for r in groups["87"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["87"]), 793)
        self.assertTrue(all(r["key"].startswith("m87_") for r in groups["87"]))
        self.assertEqual([r["speaker"] for r in groups["87"] if r["key"] == "m87_demo"], ["Tsarev"])
        self.assertEqual(Counter(r["speaker"] for r in groups["86"]),
                         {"Utug": 9, "Tsarev": 8, "Gosha": 4, "LugMug": 4, "Roma": 4})
        self.assertEqual({r["limit_ms"] for r in groups["86"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["86"]), 773)
        self.assertTrue(all(r["key"].startswith("m86_") for r in groups["86"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["85"]), {"Tsarev": 8, "Utug": 9, "Gosha": 9})
        self.assertEqual({r["limit_ms"] for r in groups["85"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["85"]), 759)
        self.assertTrue(all(r["key"].startswith("m85_") for r in groups["85"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["84"]), {"Tsarev": 10, "Utug": 8, "Batya": 4, "Gosha": 3})
        self.assertEqual({r["limit_ms"] for r in groups["84"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["84"]), 695)
        self.assertTrue(all(r["key"].startswith("m84_") for r in groups["84"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["83"]), {"Tsarev": 8, "Utug": 9, "Batya": 5, "Gosha": 2})
        self.assertEqual({r["limit_ms"] for r in groups["83"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["83"]), 644)
        self.assertTrue(all(r["key"].startswith("m83_") for r in groups["83"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["82"]), {"Tsarev": 6, "Utug": 9, "Batya": 3, "Roma": 6})
        self.assertEqual({r["limit_ms"] for r in groups["82"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["82"]), 699)
        self.assertTrue(all(r["key"].startswith("m82_") for r in groups["82"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["81"]), {"Tsarev": 8, "Utug": 6, "Batya": 2})
        self.assertEqual({r["limit_ms"] for r in groups["81"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["81"]), 459)
        self.assertTrue(all(r["key"].startswith("m81_") for r in groups["81"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["80"]), {"Tsarev": 13, "Utug": 8})
        self.assertEqual({r["limit_ms"] for r in groups["80"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["80"]), 605)
        self.assertTrue(all(r["key"].startswith("m80_") for r in groups["80"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["79"]), {"Tsarev": 10, "Utug": 8})
        self.assertEqual({r["limit_ms"] for r in groups["79"]}, {3000})
        self.assertEqual(sum(len(r["text"]) for r in groups["79"]), 524)
        self.assertTrue(all(r["key"].startswith("m79_") for r in groups["79"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["78"]),
                         {"Utug": 9, "Tsarev": 7, "Anton": 3, "Dyusha": 3, "Engineer": 2})
        self.assertEqual({r["limit_ms"] for r in groups["78"]}, {2800})
        self.assertEqual(sum(len(r["text"]) for r in groups["78"]), 619)
        self.assertTrue(all(r["key"].startswith("m78_") for r in groups["78"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["77"]),
                         {"Tsarev": 4, "Utug": 8, "Vika": 6, "Anton": 2})
        self.assertEqual({r["limit_ms"] for r in groups["77"]}, {2800})
        self.assertEqual(sum(len(r["text"]) for r in groups["77"]), 486)
        self.assertTrue(all(r["key"].startswith("m77_") for r in groups["77"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["76"]), {"Tsarev": 11, "Utug": 11})
        self.assertEqual({r["limit_ms"] for r in groups["76"]}, {2800})
        self.assertEqual(sum(len(r["text"]) for r in groups["76"]), 538)
        self.assertTrue(all(r["key"].startswith("m76_") for r in groups["76"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["75"]), {"Tsarev": 7, "Utug": 7, "Anton": 2})
        self.assertEqual({r["limit_ms"] for r in groups["75"]}, {2600})
        self.assertEqual(sum(len(r["text"]) for r in groups["75"]), 344)
        self.assertTrue(all(r["key"].startswith("m75_") for r in groups["75"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["74"]),
                         {"Tsarev": 5, "Utug": 8, "Anton": 5})
        self.assertEqual({r["limit_ms"] for r in groups["74"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["74"]), 385)
        self.assertTrue(all(r["key"].startswith("m74_") for r in groups["74"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["73"]),
                         {"Tsarev": 11, "Utug": 6, "Bpanchik": 7})
        self.assertEqual({r["limit_ms"] for r in groups["73"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["73"]), 496)
        self.assertTrue(all(r["key"].startswith("m73_") for r in groups["73"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["72"]),
                         {"Tsarev": 6, "Utug": 10, "Anton": 5, "Bpanchik": 4})
        self.assertEqual({r["limit_ms"] for r in groups["72"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["72"]), 499)
        self.assertTrue(all(r["key"].startswith("m72_") for r in groups["72"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["71"]),
                         {"Tsarev": 6, "Utug": 14, "Anton": 6, "Bpanchik": 2})
        self.assertEqual({r["limit_ms"] for r in groups["71"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["71"]), 561)
        self.assertTrue(all(r["key"].startswith("m71_") for r in groups["71"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["70"]), {"Tsarev": 18, "Utug": 15, "Bpanchik": 1})
        self.assertEqual({r["limit_ms"] for r in groups["70"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["70"]), 694)
        self.assertTrue(all(r["key"].startswith("m70_") for r in groups["70"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["69"]), {"Utug": 17, "Bpanchik": 17})
        self.assertEqual({r["limit_ms"] for r in groups["69"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["69"]), 698)
        self.assertTrue(all(r["key"].startswith("m69_") for r in groups["69"]))
        self.assertEqual(Counter(r["speaker"] for r in groups["68"]), {"Tsarev": 22, "Utug": 4})
        self.assertEqual({r["limit_ms"] for r in groups["68"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["68"]), 545)
        self.assertTrue(all(r["key"].startswith("m68_") for r in groups["68"]))
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["67"])
                          for role in ("Utug", "Bpanchik", "Engineer")},
                         {"Utug": 9, "Bpanchik": 6, "Engineer": 12})
        self.assertEqual({r["limit_ms"] for r in groups["67"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["67"]), 571)
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["66"])
                          for role in ("Tsarev", "Utug", "Anton")},
                         {"Tsarev": 2, "Utug": 14, "Anton": 12})
        self.assertEqual({r["limit_ms"] for r in groups["66"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["66"]), 640)
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["65"])
                          for role in ("Tsarev", "Roma", "Utug", "Anton")},
                         {"Tsarev": 9, "Roma": 7, "Utug": 3, "Anton": 1})
        self.assertEqual({r["limit_ms"] for r in groups["65"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["65"]), 451)
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["64"])
                          for role in ("Tsarev", "Utug", "Victoria", "Mayor")},
                         {"Tsarev": 10, "Utug": 10, "Victoria": 4, "Mayor": 1})
        for row in groups["64"]:
            self.assertEqual(row["speaker"] == "Mayor", row["key"] == "m64_pier")
            self.assertEqual(row["limit_ms"], 1500 if row["speaker"] == "Mayor" else 2400)
        self.assertEqual(sum(len(r["text"]) for r in groups["64"]), 544)
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["63"])
                          for role in ("Tsarev", "Utug", "Victoria")}, {"Tsarev": 15, "Utug": 15, "Victoria": 2})
        self.assertEqual({r["limit_ms"] for r in groups["63"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["63"]), 1041)
        self.assertFalse(any(r["speaker"] == "Vika" for r in groups["63"]))
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["62"])
                          for role in ("Tsarev", "Utug", "Vika")}, {"Tsarev": 7, "Utug": 20, "Vika": 8})
        self.assertEqual({r["limit_ms"] for r in groups["62"]}, {2400})
        self.assertEqual(sum(len(r["text"]) for r in groups["62"]), 1079)
        self.assertFalse(any(r["key"] == "m62_stamp" for r in groups["62"]))
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["61"])
                          for role in ("Tsarev", "Utug")}, {"Tsarev": 3, "Utug": 6})
        self.assertEqual({r["limit_ms"] for r in groups["61"]}, {2800})
        self.assertEqual(sum(len(r["text"]) for r in groups["61"]), 308)
        self.assertFalse({"m61_kept", "m61_missed"} & {r["key"] for r in groups["61"]})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["60"])
                          for role in ("Tsarev", "Utug", "Vika")},
                         {"Tsarev": 14, "Utug": 12, "Vika": 7})
        self.assertEqual({r["limit_ms"] for r in groups["60"]}, {2400})
        self.assertFalse(any(r["key"].startswith("m60_msg_") for r in groups["60"]))
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["59"])
                          for role in ("Tsarev", "Utug", "Roma")},
                         {"Tsarev": 15, "Utug": 11, "Roma": 2})
        self.assertEqual({r["limit_ms"] for r in groups["59"]}, {2400})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["58"])
                          for role in ("Tsarev", "Utug", "Roma")},
                         {"Tsarev": 5, "Utug": 8, "Roma": 1})
        self.assertEqual({r["limit_ms"] for r in groups["58"]}, {2400})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["57"])
                          for role in ("Tsarev", "Utug", "Anton")},
                         {"Tsarev": 9, "Utug": 10, "Anton": 3})
        self.assertEqual({r["limit_ms"] for r in groups["57"]}, {2000})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["56"])
                          for role in ("Tsarev", "Utug", "Guard", "Anton", "Bpanchik", "Cashier", "Elder")},
                         {"Tsarev": 4, "Utug": 7, "Guard": 1, "Anton": 1, "Bpanchik": 1, "Cashier": 2, "Elder": 2})
        self.assertEqual({r["limit_ms"] for r in groups["56"]}, {2000})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["55"])
                          for role in ("Tsarev", "Utug", "Guard", "Anton")},
                         {"Tsarev": 4, "Utug": 5, "Guard": 4, "Anton": 3})
        self.assertEqual({r["limit_ms"] for r in groups["55"]}, {2000})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["54"])
                          for role in ("Tsarev", "Utug", "Kasper", "Anton", "Vika")},
                         {"Tsarev": 8, "Utug": 10, "Kasper": 2, "Anton": 2, "Vika": 6})
        self.assertEqual({r["limit_ms"] for r in groups["54"]}, {2000})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["53"])
                          for role in ("Tsarev", "Utug", "Kasper")},
                         {"Tsarev": 7, "Utug": 5, "Kasper": 1})
        self.assertEqual({r["limit_ms"] for r in groups["53"]}, {2400})
        self.assertEqual({role: sum(r["speaker"] == role for r in groups["52"])
                          for role in ("Tsarev", "Utug", "Victoria")},
                         {"Tsarev": 10, "Utug": 9, "Victoria": 6})
        self.assertEqual({r["limit_ms"] for r in groups["52"]}, {2000})
        self.assertEqual(sum(r["speaker"] == "Victoria" for r in groups["51"]), 4)
        self.assertEqual(sum(r["speaker"] == "Vika" for r in groups["51"]), 2)
        self.assertEqual(sum(r["speaker"] == "Vika" for r in groups["50"]), 7)
        self.assertEqual(sum(r["speaker"] == "Crowd" for r in groups["48"]), 3)
        self.assertNotIn("m48_both", {row["key"] for row in groups["49"]})
        self.dst.mkdir()
        for part in ("48", "49", "50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "90", "91", "92", "93"):
            first = groups[part][0]["key"]
            (self.dst/part).mkdir()
            (self.dst/part/(first+".pcm")).write_bytes(self.take[:48000])
            args = ["VoiceDelivery", "--voices", str(self.dst), "--part", part, "--pending"]
            with patch.object(sys, "argv", args), contextlib.redirect_stdout(io.StringIO()) as out:
                with contextlib.redirect_stderr(io.StringIO()):
                    vo.main()
            self.assertEqual(json.loads(out.getvalue()), groups[part][1:])

    def test_same_pcm_across_roles(self):
        # У двух ролей разные имена файлов, перепутан сам звук.
        sections = vo.schedule()
        lines = {"50": [next(r for r in sections["50"] if r["speaker"] == "Vika")],
                 "51": [next(r for r in sections["51"] if r["speaker"] == "Victoria")]}
        for part, (row,) in lines.items():
            (self.src/part).mkdir()
            (self.src/part/(row["key"]+".pcm")).write_bytes(self.take[:48000])
        args = ["check", "--voices", str(self.src), "--through", "63", "--require-all"]
        with patch.object(vo, "schedule", return_value=lines), patch.object(sys, "argv", args), \
                contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaisesRegex(ValueError, "Совпадают записи .*Vika.*Victoria"):
                vo.main()
            path = self.src/"51"/(lines["51"][0]["key"]+".pcm")
            path.write_bytes(self.take[2400:50400])
            vo.main()

    def test_partial_catalog_duplicates(self):
        # В каждой из двух неполных поставок по одному ключу. Проверяем их вместе.
        args = ["check", "--voices", str(self.src), "--check-duplicates"]
        old = self.src/"64"/"m64_tickets.pcm"
        new = self.src/"84"/"m84_alone.pcm"
        archive = self.src/"47"/"swap.pcm"
        for path in (old, new, archive):
            path.parent.mkdir()
        old.write_bytes(self.take[:48000])
        new.write_bytes(self.take[:48000])
        with patch.object(sys, "argv", args), contextlib.redirect_stdout(io.StringIO()), \
                contextlib.redirect_stderr(io.StringIO()):
            with self.assertRaisesRegex(ValueError, "64/m64_tickets.*84/m84_alone"):
                vo.main()
            new.write_bytes(self.take[2400:50400])
            vo.main()
            archive.write_bytes(self.take[:48000])
            with self.assertRaisesRegex(ValueError, "47/swap.*64/m64_tickets"):
                vo.main()
            archive.write_bytes(self.take)
            vo.main()
        self.assertEqual(old.read_bytes(), self.take[:48000])
        self.assertEqual(new.read_bytes(), self.take[2400:50400])
        self.assertEqual(archive.read_bytes(), self.take)

    def test_duplicate_check_scope(self):
        for option in (["--through", "63"], ["--part", "84"], ["--source", str(self.src)]):
            with self.subTest(option=option), contextlib.redirect_stderr(io.StringIO()), \
                    patch.object(sys, "argv", ["check", "--check-duplicates", *option]):
                with self.assertRaises(SystemExit) as caught:
                    vo.main()
                self.assertEqual(caught.exception.code, 2)

    def test_knock_pause(self):
        row = next(r for r in vo.schedule()["60"] if r["key"] == "m60_knock")
        path = self.src/"m60_knock.pcm"
        # Первый отрицательный отсчёт имеет нулевой младший байт.
        for first in (0, 21599, 24000, 21600, 23999):
            with self.subTest(first=first), contextlib.redirect_stdout(io.StringIO()):
                data = bytes(2*first) + b"\x00\xff" + b"\x00\x08" * 4800
                path.write_bytes(data)
                if first in (21600, 23999):
                    self.assertEqual(vo.accept("60", [row], self.src), [])
                else:
                    folder = self.dst / str(first)
                    with self.assertRaisesRegex(ValueError, "m60_knock"):
                        vo.accept("60", [row], folder, self.src)
                    self.assertFalse((folder/path.name).exists())

    def test_sound(self):
        for data in (b"", self.take[:-1], bytes(len(self.take)), self.take*2,
                     self.take[:-2]+bytes([255, 127]), b"RIFF"+self.take[4:]):
            with self.assertRaises(ValueError):
                vo.inspect(data, self.item)

    def test_import(self):
        with wave.open(str(self.src/(self.key+".wav")), "wb") as out:
            out.setparams((1, 2, 24000, 0, "NONE", ""))
            out.writeframes(self.take)
        self.assertEqual(len(self.run_test()), len(self.group)-1)
        self.assertNotIn(self.key, self.run_test())
        target = self.dst/(self.key+".pcm")
        self.assertEqual(target.read_bytes(), self.take)
        (self.src/target.name).write_bytes(self.take[:-2])
        with self.assertRaises(FileExistsError):
            self.run_test()
        self.assertEqual(target.read_bytes(), self.take)

    def test_wrong_mission(self):
        (self.src/"swap.pcm").write_bytes(self.take)
        with self.assertRaises(ValueError):
            self.run_test()
        self.assertFalse(self.dst.exists())


if __name__ == "__main__":
    unittest.main()
