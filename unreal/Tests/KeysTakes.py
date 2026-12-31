"""Сверка таблицы реплик игры с листом актёров. Из unreal/
  python3 -B Tests/KeysTakes.py
  python3 -B Tests/KeysTakes.py --write  # при обновлении листа
"""
import argparse
import json
from pathlib import Path

BASE = Path(__file__).resolve().parents[1]
ROLES = {"Tsarev": "Царёв", "Utug": "Утюг", "Kasper": "Каспер", "Grom": "Гром"}


def catalogue():
    sheet = json.loads((BASE/"Docs/Handoff/Convoy/lines_keys.json").read_bytes())
    rows = ["// Лист «Два ключа». Обновление через Tests/KeysTakes.py --write."]
    used, keys = set(), set()
    for item in sheet:
        key, text, limit = item["key"], item["text"], item["limit_ms"]
        role = ROLES[item["speaker"]]
        assert key.startswith("keys_") and key.isascii() and key.replace("_", "").isalnum()
        assert key not in keys and (role, text) not in used and 100 <= limit <= 4000
        keys.add(key)
        used.add((role, text))
        parts = [json.dumps(value, ensure_ascii=False) for value in (key, role, text, limit)]
        rows.append("    {" + ",".join(parts) + "},")
    return "\n".join(rows) + "\n"


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--write", action="store_true")
    out = BASE/"Source/Posadka35/PosadkaKeysLines.inl"
    expected = catalogue()
    if cli.parse_args().write:
        out.write_bytes(expected.encode("utf-8"))
    assert out.read_text(encoding="utf-8") == expected
    print("KeysTakes:", len(expected.splitlines())-1, "lines")
