"""Проверка подготовки озвучки без сети и ключей. python -B Tests/TestElevenTakes.py"""
from contextlib import redirect_stdout, redirect_stderr
from io import StringIO
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import ElevenTakes as takes


class Response:
    def __init__(self, data, status=200, kind="audio/pcm", length=None):
        self.status = status
        self.headers = {"Content-Length": length, "Content-Type": kind}
        self.data = data

    def getheader(self, name, default=None):
        return self.headers.get(name, default)

    def read(self, size):
        return self.data[:size]


class TestElevenTakes(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)
        self.out = self.folder / "takes"
        self.path = self.folder / "sheet.json"
        self.lines = [dict(speaker=role, text="Слышно?", key=role.lower(), limit_ms=100)
                      for role in takes.SPEAKERS]
        self.recording = b"\x01\x00" * 2400
        self.write(self.lines)
        env = patch.dict(os.environ, {}, clear=True)
        env.start()
        self.addCleanup(env.stop)
        network = patch.object(takes.http.client, "HTTPSConnection")
        self.https = network.start()
        self.addCleanup(network.stop)
        self.conn = self.https.return_value
        self.conn.getresponse.return_value = Response(self.recording)
        self.keys = {"ELEVENLABS_API_KEY": "secretTest"}
        for line in self.lines:
            self.keys["ELEVENLABS_VOICE_" + line["speaker"].upper()] = "idFor" + line["speaker"]

    def write(self, lines):
        self.path.write_text(json.dumps(lines, ensure_ascii=False), encoding="utf-8")

    def call(self, *extra, expected=0):
        output = StringIO()
        with redirect_stdout(output), redirect_stderr(output):
            result = takes.main(["--sheet", str(self.path), "--out", str(self.out), *extra])
        for secret in self.keys.values():
            self.assertNotIn(secret, output.getvalue())
        self.assertEqual(result, expected, output.getvalue())

    def test_voice_variables_help(self):
        with redirect_stdout(StringIO()) as output, self.assertRaises(SystemExit) as caught:
            takes.main(["--help"])
        self.assertEqual(caught.exception.code, 0)
        for role in takes.SPEAKERS:
            self.assertIn(f"{role} — ELEVENLABS_VOICE_{role.upper()}", output.getvalue())
        self.https.assert_not_called()

    def test_vika_and_victoria_use_distinct_voices(self):
        self.write([r for r in self.lines if r["speaker"] in ("Vika", "Victoria")])
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_VICTORIA"] = os.environ["ELEVENLABS_VOICE_VIKA"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()
        for role in ("Vika", "Victoria"):
            self.write([r for r in self.lines if r["speaker"] == role])
            self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.assertFalse(set(takes.ALIASES["Victoria"]) & set(takes.ALIASES["Vika"]))

    def test_advance_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Advance/lines52.json"
        self.call()
        for role in ("Tsarev", "Utug", "Victoria"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_bank_yard_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/BankYard/lines53.json"
        self.call()
        for role in ("Tsarev", "Utug", "Kasper"):
            self.call("--speaker", role)
        self.call("--speaker", "Victoria", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_bus_stop_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/BusStop/lines54.json"
        self.call()
        for role in ("Tsarev", "Utug", "Kasper", "Anton", "Vika"):
            self.call("--speaker", role)
        self.call("--speaker", "Victoria", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_courtesy_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Courtesy/lines55.json"
        self.call()
        for role in ("Tsarev", "Utug", "Anton", "Guard"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_brace_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Brace/lines56.json"
        self.call()
        for role in ("Tsarev", "Utug", "Guard", "Anton", "Bpanchik", "Cashier", "Elder"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_eight_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Eight/lines57.json"
        self.call()
        for role in ("Tsarev", "Utug", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Elder", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_escape_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Escape/lines58.json"
        self.call()
        for role in ("Tsarev", "Utug", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_heir_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Heir/lines65.json"
        self.call()
        for role in ("Tsarev", "Roma", "Utug", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Mayor", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_line_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Line/lines81.json"
        self.call()
        for role in ("Utug", "Tsarev", "Batya"):
            self.call("--speaker", role)
        self.call("--speaker", "Elder", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_gift_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Gift/lines82.json"
        self.call()
        for role in ("Utug", "Tsarev", "Batya", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Elder", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_wharf_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Wharf/lines83.json"
        self.call()
        for role in ("Utug", "Tsarev", "Batya", "Gosha"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_desk_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Desk/lines91.json"
        self.call()
        for role in ("Utug", "Tsarev", "Prosecutor"):
            self.call("--speaker", role)
        self.call("--speaker", "Ilya", expected=1)
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_PROSECUTOR"] = self.keys["ELEVENLABS_VOICE_UTUG"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_prosecutor_name(self):
        os.environ["ELEVENLABS_API_KEY"] = self.keys["ELEVENLABS_API_KEY"]
        prosecutor = {"name": "Заниженный бит", "voice_id": "case", "category": "generated"}
        with patch.object(takes, "voices", return_value=[prosecutor]):
            _, ids = takes.credentials(["Prosecutor"], resolve=True)
            self.assertEqual(ids, {"Prosecutor": "case"})
            with self.assertRaisesRegex(ValueError, "Ilya"):
                takes.credentials(["Ilya"], resolve=True)
        self.https.assert_not_called()

    def test_pardon_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Pardon/lines90.json"
        self.call()
        for role in ("Tsarev", "Utug", "Ilya", "Gosha", "Officer"):
            self.call("--speaker", role)
        self.call("--speaker", "Guard", expected=1)
        os.environ.update(self.keys)
        for role in ("Ilya", "Officer"):
            with patch.dict(os.environ, {"ELEVENLABS_VOICE_" + role.upper(): self.keys["ELEVENLABS_VOICE_GOSHA"]}):
                self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_pardon_speakers(self):
        os.environ["ELEVENLABS_API_KEY"] = self.keys["ELEVENLABS_API_KEY"]
        roles = {"Ilya": "Илья", "Officer": "Офицер", "Guard": "Сторож", "Gosha": "Гоша"}
        catalog = [{"name": name, "voice_id": "idFor" + role, "category": "generated"}
                   for role, name in roles.items()]
        with patch.object(takes, "voices", return_value=catalog):
            _, ids = takes.credentials(roles, resolve=True)
            self.assertEqual(ids, {role: "idFor" + role for role in roles})
            catalog.append(dict(catalog[0], voice_id="other"))
            with self.assertRaisesRegex(ValueError, "Ilya"):
                takes.credentials(roles, resolve=True)
        self.https.assert_not_called()

    def test_landing_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Landing/lines89.json"
        self.call()
        for role in ("Utug", "Tsarev"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_rotor_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Rotor/lines88.json"
        self.call()
        for role in ("Utug", "Tsarev", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Gosha", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_rocco_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Rocco/lines87.json"
        self.call()
        for role in ("Utug", "Tsarev", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Gosha", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_roof_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Roof/lines86.json"
        self.call()
        for role in ("Utug", "Tsarev", "Gosha", "LugMug", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Batya", expected=1)
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_LUGMUG"] = os.environ["ELEVENLABS_VOICE_GOSHA"]
        self.call("--generate", expected=1)
        for role in ("LugMug", "Gosha"):
            self.call("--generate", "--speaker", role, expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_grace_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Grace/lines85.json"
        self.call()
        for role in ("Utug", "Tsarev", "Gosha"):
            self.call("--speaker", role)
        self.call("--speaker", "Batya", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_price_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Price/lines84.json"
        self.call()
        for role in ("Utug", "Tsarev", "Batya", "Gosha"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_reel_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Reel/lines80.json"
        self.call()
        for role in ("Utug", "Tsarev"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_halt_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Halt/lines79.json"
        self.call()
        for role in ("Utug", "Tsarev"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_spool_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Spool/lines78.json"
        self.call()
        for role in ("Utug", "Tsarev", "Anton", "Dyusha", "Engineer"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_lot_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Lot/lines77.json"
        self.call()
        for role in ("Utug", "Tsarev", "Vika", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Victoria", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_silence_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Silence/lines76.json"
        self.call()
        for role in ("Utug", "Tsarev"):
            self.call("--speaker", role)
        for role in ("Anton", "Bpanchik"):
            self.call("--speaker", role, expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_pier_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Pier/lines75.json"
        self.call()
        for role in ("Utug", "Tsarev", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Bpanchik", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_backwater_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Backwater/lines74.json"
        self.call()
        for role in ("Utug", "Tsarev", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Bpanchik", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_apron_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Apron/lines73.json"
        self.call()
        for role in ("Utug", "Tsarev", "Bpanchik"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_cargo_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Cargo/lines72.json"
        self.call()
        for role in ("Utug", "Tsarev", "Anton", "Bpanchik"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_relay_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Relay/lines71.json"
        self.call()
        for role in ("Utug", "Tsarev", "Anton", "Bpanchik"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_midnight_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Midnight/lines70.json"
        self.call()
        for role in ("Utug", "Tsarev", "Bpanchik"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_airlift_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Airlift/lines69.json"
        self.call()
        for role in ("Utug", "Bpanchik"):
            self.call("--speaker", role)
        self.call("--speaker", "Tsarev", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_left_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Left/lines68.json"
        self.call()
        for role in ("Tsarev", "Utug"):
            self.call("--speaker", role)
        for role in ("Bpanchik", "Engineer"):
            self.call("--speaker", role, expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_meet_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Meet/lines67.json"
        self.call()
        for role in ("Bpanchik", "Utug", "Engineer"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_score_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Score/lines66.json"
        self.call()
        for role in ("Tsarev", "Utug", "Anton"):
            self.call("--speaker", role)
        self.call("--speaker", "Roma", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_cinema_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Cinema/lines64.json"
        self.call()
        for role in ("Tsarev", "Utug", "Victoria", "Mayor"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_mayor_is_a_separate_voice(self):
        self.write([r for r in self.lines if r["speaker"] in ("Mayor", "Tsarev")])
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_MAYOR"] = os.environ["ELEVENLABS_VOICE_TSAREV"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()

    def test_solo_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Solo/lines63.json"
        self.call()
        for role in ("Tsarev", "Utug", "Victoria"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_tour_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Tour/lines62.json"
        self.call()
        for role in ("Tsarev", "Utug", "Vika"):
            self.call("--speaker", role)
        self.call("--speaker", "Victoria", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_cylinder_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Cylinder/lines61.json"
        self.call()
        for role in ("Tsarev", "Utug"):
            self.call("--speaker", role)
        self.call("--speaker", "Vika", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_suite_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Suite/lines60.json"
        self.call()
        for role in ("Tsarev", "Utug", "Vika"):
            self.call("--speaker", role)
        self.call("--speaker", "Victoria", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_fund_sheet(self):
        self.path = Path(__file__).resolve().parents[1] / "Docs/Handoff/Fund/lines59.json"
        self.call()
        for role in ("Tsarev", "Utug", "Roma"):
            self.call("--speaker", role)
        self.call("--speaker", "Anton", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_roma_is_not_utug(self):
        self.write([r for r in self.lines if r["speaker"] in ("Roma", "Utug")])
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_ROMA"] = os.environ["ELEVENLABS_VOICE_UTUG"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()

    def test_elder_is_not_guard(self):
        self.write([r for r in self.lines if r["speaker"] in ("Elder", "Guard")])
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_ELDER"] = os.environ["ELEVENLABS_VOICE_GUARD"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()

    def test_guard_is_a_separate_voice(self):
        self.write([r for r in self.lines if r["speaker"] in ("Anton", "Guard")])
        os.environ.update(self.keys)
        os.environ["ELEVENLABS_VOICE_GUARD"] = os.environ["ELEVENLABS_VOICE_ANTON"]
        self.call("--generate", expected=1)
        self.https.assert_not_called()

    def test_dry_run(self):
        self.call()
        os.environ.update(self.keys)
        self.call("--speaker", "Tsarev")
        with self.assertRaises(SystemExit):
            self.call("--gen")
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_audience_is_separate_from_solo_recordings(self):
        os.environ.update(self.keys)
        crowd = dict(speaker="Crowd", text="Харовск!", key="m48_crowd_city", limit_ms=2000)
        self.write([crowd])
        self.call("--generate")
        self.https.assert_not_called()
        self.write([self.lines[0], self.lines[1], crowd])
        self.call("--generate", "--speaker", "Tsarev")
        self.call("--generate")
        self.assertEqual(self.conn.request.call_count, 2)
        self.assertEqual(sorted(p.name for p in self.out.iterdir()), ["tsarev.pcm", "utug.pcm"])
        self.write([self.lines[0], crowd | dict(speaker="Typo")])
        self.call("--speaker", "Tsarev", expected=1)

    def test_identity_and_idempotence(self):
        os.environ.update(self.keys)
        self.call("--generate", "--speaker", "Tsarev")
        self.assertEqual(self.https.call_count, 1)
        self.assertEqual(list(self.out.iterdir()), [self.out / "tsarev.pcm"])
        self.call("--generate")
        self.assertEqual(self.conn.request.call_count, len(self.lines))
        for line, call in zip(self.lines, self.conn.request.call_args_list, strict=True):
            method, url, body, headers = call.args
            self.assertEqual(method, "POST")
            self.assertEqual(url, f"/v1/text-to-speech/idFor{line['speaker']}?output_format=pcm_24000")
            self.assertEqual(headers["xi-api-key"], "secretTest")
            self.assertEqual(json.loads(body), dict(text=line["text"], model_id="eleven_multilingual_v2",
                                                    language_code="ru"))
            self.assertEqual((self.out / (line["key"] + ".pcm")).read_bytes(), self.recording)
        self.https.assert_called_with("api.elevenlabs.io", timeout=45)
        self.https.reset_mock()
        os.environ.clear()
        self.call("--generate")
        self.https.assert_not_called()

    def test_pacing(self):
        for key in ("m64_line", "m66_line", "m67_line", "m68_line", "m69_line", "m70_line", "m71_line", "m72_line", "m73_line", "m74_line", "m75_line", "m76_line", "m77_line", "m78_line", "m79_line", "m80_line", "m81_line", "m82_line", "m83_line", "m84_line", "m90_line", "m91_line", "m92_line", "m93_line", "m100_line"):
            row = dict(self.lines[0], key=key, text="Ты?", limit_ms=550)
            self.write([row])
            self.assertEqual(takes.sheet(self.path), [row])
            self.write([dict(row, limit_ms=549)])
            with self.assertRaisesRegex(ValueError, key):
                takes.sheet(self.path)
        self.write([dict(row, text="А", limit_ms=383)])
        self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.write([dict(row, text="А", limit_ms=384)])
        self.assertEqual(takes.sheet(self.path)[0]["limit_ms"], 384)

    def test_sheet_validation(self):
        os.environ.update(self.keys)
        for wrong in (dict(key="../escape"), dict(key="x/.."), dict(key=r"C:\temp"), dict(key="AUX"),
                      dict(key="TSAREV"), dict(voice_id="alias"), dict(speaker="anyone"),
                      dict(limit_ms=-1), dict(limit_ms=True), dict(limit_ms=99_999), dict(text="")):
            self.write([self.lines[0], self.lines[1] | wrong])
            self.call("--generate", expected=1)
        self.path.write_bytes(b" " * (takes.MAX_SHEET + 1))
        self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.assertFalse(self.out.exists())

    def test_credentials_before_any_billing(self):
        self.call("--generate", expected=1)
        os.environ.update(self.keys)
        del os.environ["ELEVENLABS_VOICE_UTUG"]
        self.call("--generate", expected=1)
        for bad in ["../../../escape", "bad?path", "test\r\nheader", ""]:
            os.environ["ELEVENLABS_VOICE_UTUG"] = bad
            self.call("--generate", expected=1)
        self.https.assert_not_called()

    def test_no_redirect_retry_or_partial_files(self):
        os.environ.update(self.keys)
        for reply in (Response(b"secretTest", 307), Response(b"secretTest", 429),
                      Response(b"secretTest", 500), OSError("secretTest"), Response(b""),
                      Response(self.recording, length="4801"), Response(self.recording, length="4799"),
                      Response(self.recording, kind="audio/mpeg"), Response(self.recording + b"xx"),
                      Response(self.recording[:-1]), Response(self.recording[:-2]), Response(b"RIFF" + self.recording[4:])):
            self.https.reset_mock()
            self.conn.getresponse.side_effect = [reply]
            self.call("--generate", expected=1)
            self.conn.request.assert_called_once()
            self.conn.close.assert_called_once()
            self.assertEqual(list(self.out.iterdir()), [])

    def page(self, *items, token=None):
        return Response(json.dumps(dict(voices=items, has_more=bool(token), next_page_token=token)).encode(),
                        kind="application/json; charset=utf-8")

    def test_check_without_synthesis(self):
        os.environ["ELEVENLABS_API_KEY"] = self.keys["ELEVENLABS_API_KEY"]
        names = [" ЦаРёВ ", "UTYUG", "Антон", "Звукач", "Бпанчик", "Дюша",
                 "Мама", "Вайпер", "Кассир", "Соседка", "Каспер", "Гром", "Галифакс", "Вика", "Виктория", "Сторож", "Старик", "Луг Муг", "Батя", "Гоша", "Рома", "Мэр", "Илья", "Офицер", "Капитан Витя", "Прокурор"]
        saved = [dict(name=n, voice_id="idFor" + role, category="cloned")
                 for n, role in zip(names, takes.SPEAKERS, strict=True)]
        ignore = dict(name="Царев", category="premade", voice_id="premade001")
        self.conn.getresponse.side_effect = [self.page(ignore, token="next&?"), self.page(*saved)]
        self.call("--check-voices")
        self.assertFalse(self.out.exists())
        self.assertEqual([call.args[:2] for call in self.conn.request.call_args_list], [
            ("GET", "/v2/voices?page_size=100"),
            ("GET", "/v2/voices?page_size=100&next_page_token=next%26%3F")])
        self.conn.getresponse.side_effect = [self.page(saved[0])]
        self.assertEqual(takes.main(["--check-voices", "--speaker", "Tsarev"]), 0)
        with self.assertRaises(SystemExit):
            self.call("--generate", "--check-voices")

    def test_name_lookup_precedence_and_proxy(self):
        os.environ.update(self.keys)
        os.environ["HTTPS_PROXY"] = "http://proxy.invalid:3128"
        del os.environ["ELEVENLABS_VOICE_TSAREV"]
        self.write(self.lines[:2])
        self.conn.getresponse.side_effect = [
            self.page(dict(name="tsarev", voice_id="idForTsarev", category="professional"),
                      dict(name="Утюг", voice_id="other", category="generated")),
            Response(self.recording), Response(self.recording)]
        self.call("--generate", "--resolve-by-name")
        self.assertEqual(self.https.call_count, 3)
        self.https.assert_called_with("proxy.invalid", 3128, timeout=45)
        self.assertEqual(self.conn.set_tunnel.call_count, 3)
        self.conn.set_tunnel.assert_called_with("api.elevenlabs.io", 443)
        self.assertEqual([call.args[1] for call in self.conn.request.call_args_list],
                         ["/v2/voices?page_size=100"] +
                         [f"/v1/text-to-speech/idFor{role}?output_format=pcm_24000" for role in takes.SPEAKERS[:2]])

    def test_missing_ambiguous_and_incomplete(self):
        os.environ.update(self.keys)
        del os.environ["ELEVENLABS_VOICE_TSAREV"]
        one = dict(name="Царев", voice_id="idForTsarev", category="cloned")
        for pages in ([self.page()], [self.page(one | dict(name="Царёв 2"))],
                      [self.page(one | dict(category="premade"))],
                      [self.page(one | dict(voice_id="idForUtug"))],
                      [self.page(one, token="p"), self.page(one | dict(voice_id="alt"))],
                      [self.page(one, token="p"), self.page(token="p")],
                      [self.page(one | dict(voice_id="../path"))],
                      [Response(b"secretTest", 302)], [Response(b"secretTest", kind="application/json")]):
            self.https.reset_mock()
            self.conn.getresponse.side_effect = pages
            self.call("--generate", "--resolve-by-name", expected=1)
            self.assertTrue(all(call.args[0] == "GET" for call in self.conn.request.call_args_list))
            self.assertEqual(self.conn.request.call_count, len(pages))
            self.assertFalse(self.out.exists())
        self.https.reset_mock()
        os.environ["ELEVENLABS_VOICE_TSAREV"] = "idForUtug"
        self.call("--generate", "--resolve-by-name", expected=1)
        self.https.assert_not_called()

    def test_keep_previous_takes(self):
        os.environ.update(self.keys)
        self.conn.getresponse.side_effect = [Response(self.recording), Response(b"", 403)]
        self.call("--generate", expected=1)
        self.assertEqual(self.conn.request.call_count, 2)
        kept = self.out / "tsarev.pcm"
        self.assertEqual(kept.read_bytes(), self.recording)
        with self.assertRaises(FileExistsError):
            takes.save(kept, b"other")
        self.assertEqual(kept.read_bytes(), self.recording)
        broken = self.out / "utug.pcm"
        broken.write_bytes(b"broken!")
        self.https.reset_mock()
        self.call("--generate", expected=1)
        self.https.assert_not_called()
        self.assertEqual(broken.read_bytes(), b"broken!")


if __name__ == "__main__":
    unittest.main()
