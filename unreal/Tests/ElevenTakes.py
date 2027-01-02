"""Офлайн-подготовка дублей ElevenLabs для «Посадки 35». Python 3.10+.

Из unreal/ запустите проверку без сети и без ключей
    python -B Tests/ElevenTakes.py --sheet lines.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Advance/lines52.json --speaker Victoria
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/BankYard/lines53.json --speaker Kasper
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/BusStop/lines54.json --speaker Anton
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Courtesy/lines55.json --speaker Guard
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Brace/lines56.json --speaker Elder
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Eight/lines57.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Escape/lines58.json --speaker Roma
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Fund/lines59.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Suite/lines60.json --speaker Vika
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Cylinder/lines61.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Tour/lines62.json --speaker Vika
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Solo/lines63.json --speaker Victoria
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Cinema/lines64.json --speaker Mayor
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Heir/lines65.json --speaker Roma
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Score/lines66.json --speaker Anton
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Meet/lines67.json --speaker Bpanchik
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Left/lines68.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Airlift/lines69.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Midnight/lines70.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Reel/lines80.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Line/lines81.json --speaker Batya
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Gift/lines82.json --speaker Roma
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Wharf/lines83.json --speaker Gosha
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Price/lines84.json --speaker Batya
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Grace/lines85.json --speaker Gosha
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Roof/lines86.json --speaker LugMug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Rocco/lines87.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Rotor/lines88.json --speaker Roma
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Landing/lines89.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Pardon/lines90.json --speaker Ilya
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Desk/lines91.json --speaker Prosecutor
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Halt/lines79.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Lot/lines77.json --speaker Vika
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Silence/lines76.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Pier/lines75.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Backwater/lines74.json --speaker Utug
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Apron/lines73.json --speaker Tsarev
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Cargo/lines72.json --speaker Anton
    python -B Tests/ElevenTakes.py --sheet Docs/Handoff/Relay/lines71.json --speaker Anton

Для записи задайте ELEVENLABS_API_KEY и переменные для нужных ролей
в защищённом окружении процесса. Полный список приведён в конце справки.
Значение для роли — точный ID её готового голоса, без имени и без URL.
Для проверки без синтеза используйте --check-voices [--speaker Tsarev].
Если ID не задан, проверка ищет точное имя в сохранённых голосах. Для записи
по именам явно добавьте --resolve-by-name к --generate.
Только --generate отправляет текст и расходует кредиты. Без --speaker выбраны
все сольные роли. Ключи Crowd оставлены для отдельной записи зала.
Готовые файлы сохраняются в Saved/Eleven/<key>.pcm без замены.
При изменении текста или голоса используйте другой --out. Формат дубля —
один канал signed 16-bit LE, 24 кГц, без заголовка и без нормализации.
"""
import argparse
import http.client
import json
import os
from pathlib import Path
import re
import sys
import tempfile
import unicodedata
from urllib.parse import urlencode, urlsplit


ALIASES = {
    "Tsarev": ("царев", "tsarev"), "Utug": ("утюг", "utug", "utyug"),
    "Anton": ("антон", "anton"), "Engineer": ("звукач", "звукорежиссер", "engineer"),
    "Bpanchik": ("бпанчик", "bpanchik"), "Dyusha": ("дюша", "dyusha"),
    "Mama": ("мама", "mama"), "Viper": ("вайпер", "viper"),
    "Cashier": ("кассир", "cashier"), "Neighbour": ("соседка", "neighbour"),
    "Kasper": ("каспер", "kasper"), "Grom": ("гром", "grom"),
    "Halifax": ("галифакс", "halifax"), "Vika": ("вика", "vika"),
    "Victoria": ("виктория", "victoria", "viktoria"),
    "Guard": ("сторож", "guard"), "Elder": ("старик", "elder"),
    "LugMug": ("луг муг", "lug mug", "lugmug"),
    "Batya": ("батя", "batya"), "Gosha": ("гоша", "gosha"),
    "Roma": ("рома", "roma"), "Mayor": ("мэр", "mayor"),
    "Ilya": ("илья", "илья адвокат", "ilya"), "Officer": ("офицер", "officer"),
    "Vitya": ("капитан витя", "витя", "vitya"),
    "Prosecutor": ("прокурор", "заниженный бит", "prosecutor"),
}
SPEAKERS = tuple(ALIASES)
VOICE_ID = re.compile(r"[a-zA-Z0-9_-]{1,128}")
RATE = 24_000
MAX_SHEET = 1024 * 1024
# Дополнительная съёмка у киоска. Длина окна речи без шума и паузы до следующей фазы.
REEL37 = {
    "m37_reel_hello": ("Tsarev", 3120),
    "m37_reel_oven": ("Tsarev", 2400),
    "m37_reel_crust": ("Utug", 2400),
    "m37_reel_think": ("Tsarev", 3120),
    "m37_reel_club": ("Utug", 3000),
    "m37_reel_daisies": ("Utug", 1980),
    "m37_reel_tea": ("Tsarev", 3520),
    "m37_reel_basket": ("Tsarev", 3520),
    "m37_reel_beat": ("Tsarev", 3520),
}


def sheet(path, *, speakers=SPEAKERS):
    with path.open("rb") as src:
        data = src.read(MAX_SHEET + 1)
    if len(data) > MAX_SHEET:
        raise ValueError("Файл реплик больше 1 МиБ.")
    try:
        lines = json.loads(data.decode("utf-8-sig"))
    except (ValueError, RecursionError):
        raise ValueError("Нужен JSON в UTF-8.") from None
    if not isinstance(lines, list) or not lines:
        raise ValueError("Нужен непустой список реплик.")
    seen = set()
    for i, line in enumerate(lines, 1):
        if not isinstance(line, dict) or set(line) != {"key", "speaker", "text", "limit_ms"}:
            raise ValueError(f"Строка {i} должна содержать key, speaker, text и limit_ms.")
        key, text, ms = line["key"], line["text"], line["limit_ms"]
        if (not isinstance(key, str) or not re.fullmatch(r"[a-zA-Z0-9_-]{1,80}", key)
                or re.fullmatch(r"con|nul|prn|aux|com[0-9]|lpt[0-9]", key, re.I)
                or key.casefold() in seen):
            raise ValueError(f"Строка {i} содержит неверное или повторное имя файла.")
        seen.add(key.casefold())
        if line["speaker"] not in speakers:
            raise ValueError(f"Неизвестная роль в строке {i}.")
        if (not isinstance(text, str) or not text.strip() or len(text) > 1000
                or any(not (c.isprintable() or c.isspace()) for c in text)
                or type(ms) is not int or not 100 <= ms <= 30_000):
            raise ValueError(f"Неверный текст или длительность в строке {i}.")
        chapter = re.match(r"m([0-9]+)_", key, re.I)
        reel = key.casefold().startswith("m37_reel_")
        if reel and REEL37.get(key) != (line["speaker"], ms):
            raise ValueError(f"{key} — проверь ключ, исполнителя и окно реплики №37.")
        if reel or (chapter and int(chapter[1]) >= 64):
            # Count punctuation and spaces. Round up to a whole millisecond.
            minimum = 300 + (1000 * len(text) + 11) // 12
            if ms < minimum:
                raise ValueError(f"{key} — нужно минимум {minimum} мс при 12 знаках/с с паузой 300 мс.")
    return lines


def connection():
    host = "api.elevenlabs.io"
    proxy = os.environ.get("https_proxy") or os.environ.get("HTTPS_PROXY")
    if not proxy:
        return http.client.HTTPSConnection(host, timeout=45)
    try:
        p = urlsplit(proxy)
        port = p.port or 80
    except ValueError:
        raise ValueError("Проверьте HTTPS_PROXY.") from None
    if (p.scheme != "http" or not p.hostname or p.path not in ("", "/") or p.query or p.fragment
            or p.username is not None or not re.fullmatch(r"[a-zA-Z0-9.:-]+", p.hostname)):
        raise ValueError("HTTPS_PROXY должен указывать HTTP-прокси без пути и пароля.")
    # CONNECT без xi-api-key. Ключ передаётся только после установки TLS до API.
    conn = http.client.HTTPSConnection(p.hostname, port, timeout=45)
    conn.set_tunnel(host, 443)
    return conn


def request(api, path, limit, body=None):
    conn = connection()
    try:
        headers = {"xi-api-key": api}
        if body is not None:
            headers["Content-Type"] = "application/json"
        conn.request("POST" if body is not None else "GET", path, body, headers)
        response = conn.getresponse()
        if response.status != 200:
            raise ValueError(f"ElevenLabs HTTP {response.status}. Повтора нет.")
        mime = response.getheader("Content-Type", "").split(";")[0].strip().lower()
        if mime != ("audio/pcm" if body is not None else "application/json"):
            raise ValueError("ElevenLabs вернул неподходящий тип ответа.")
        size = response.getheader("Content-Length")
        if size is not None and (not re.fullmatch(r"[0-9]{1,10}", size) or int(size) > limit):
            raise ValueError("Ответ больше допустимого размера.")
        data = response.read(limit + 1)
        if len(data) > limit or (size is not None and len(data) != int(size)):
            raise ValueError("Неверный размер ответа.")
        return data
    finally:
        conn.close()


def voices(api):
    token, seen = None, set()
    while True:
        query = {"page_size": 100}
        if token:
            query["next_page_token"] = token
        data = request(api, "/v2/voices?" + urlencode(query), 8 * 1024 * 1024)
        try:
            page = json.loads(data)
        except (ValueError, RecursionError):
            raise ValueError("Некорректный список голосов.") from None
        if (not isinstance(page, dict) or not isinstance(page.get("voices"), list)
                or not isinstance(page.get("has_more"), bool)):
            raise ValueError("Неполный список голосов.")
        for item in page["voices"]:
            if not isinstance(item, dict):
                raise ValueError("Неверный формат голоса.")
            yield item
        if not page["has_more"]:
            return
        token = page.get("next_page_token")
        if (not isinstance(token, str) or not 1 <= len(token) <= 4096 or not token.isascii()
                or not token.isprintable() or token in seen or len(seen) >= 99):
            raise ValueError("Не удалось проверить все страницы голосов.")
        seen.add(token)


def normalized(value):
    return unicodedata.normalize("NFC", value).strip().casefold().replace("ё", "е")


def credentials(roles, resolve=False, check=False):
    api = os.getenv("ELEVENLABS_API_KEY", "")
    if not re.fullmatch(r"[!-~]{1,512}", api):
        raise ValueError("Задайте ELEVENLABS_API_KEY в окружении.")
    ids, missing = {}, {}
    for role in roles:
        name = "ELEVENLABS_VOICE_" + role.upper()
        value = os.getenv(name, "")
        if not value and (resolve or check):
            missing[role] = set()
        elif not VOICE_ID.fullmatch(value):
            raise ValueError(f"Задайте действительный {name} в окружении.")
        else:
            ids[role] = value
    if missing or check:
        found = set()
        for item in voices(api):
            name, uid, category = item.get("name"), item.get("voice_id"), item.get("category")
            if not isinstance(uid, str) or not VOICE_ID.fullmatch(uid):
                raise ValueError("Некорректный ID в ответе ElevenLabs.")
            if uid in ids.values():
                found.add(uid)
            if not isinstance(name, str) or category not in ("generated", "cloned", "professional"):
                continue
            for role, matches in missing.items():
                if normalized(name) in ALIASES[role]:
                    matches.add(uid)
        if check and found != set(ids.values()):
            raise ValueError("Настроенный голос не найден в аккаунте.")
        for role, matches in missing.items():
            if len(matches) != 1:
                raise ValueError(f"{role} — нет однозначного совпадения. Задайте ELEVENLABS_VOICE_{role.upper()}.")
            ids[role] = matches.pop()
    if len(set(ids.values())) != len(ids):
        raise ValueError("Один ID назначен разным персонажам.")
    # A pending sheet may contain only one of the two women.
    for role, other in (("Vika", "Victoria"), ("Victoria", "Vika")):
        if role in ids and ids[role] == os.getenv("ELEVENLABS_VOICE_" + other.upper()):
            raise ValueError("Вике и Виктории нужны разные голоса.")
    for role, other in (("LugMug", "Gosha"), ("Gosha", "LugMug")):
        if role in ids and ids[role] == os.getenv("ELEVENLABS_VOICE_" + other.upper()):
            raise ValueError("Луг Мугу и Гоше нужны разные голоса.")
    return api, ids


def byte_limit(line):
    return 2 * RATE * line["limit_ms"] // 1000


def validate(data, line):
    size = len(data)
    if size < 4800 or size % 2 or size > byte_limit(line) or data.startswith((b"RIFF", b"ID3", b"OggS", b"fLaC")):
        raise ValueError(f"{line['key']} — ожидается PCM s16le в пределах {line['limit_ms']} мс.")


def record(line, api, voice):
    body = json.dumps({"text": line["text"], "model_id": "eleven_multilingual_v2",
                       "language_code": "ru"}, ensure_ascii=False).encode("utf-8")
    data = request(api, f"/v1/text-to-speech/{voice}?output_format=pcm_24000", byte_limit(line), body)
    validate(data, line)
    return data


def save(path, data):
    # Зритель не увидит оборванный дубль. os.link не заменяет чужой файл.
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        take = Path(tmp) / "voice.pcm"
        take.write_bytes(data)
        os.link(take, path)


def main(argv=None):
    variables = "\n".join(f"  {role} — ELEVENLABS_VOICE_{role.upper()}" for role in SPEAKERS)
    parser = argparse.ArgumentParser(allow_abbrev=False, description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter,
                                     epilog="Переменные для голосов\n" + variables)
    parser.add_argument("--sheet", type=Path)
    parser.add_argument("--out", type=Path, default=Path("Saved/Eleven"))
    parser.add_argument("--speaker", choices=SPEAKERS)
    parser.add_argument("--resolve-by-name", action="store_true", help="Разрешить поиск по имени при отсутствии ID.")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check-voices", action="store_true", help="Проверить доступные голоса без синтеза.")
    mode.add_argument("--generate", action="store_true", help="Записать отсутствующие дубли с расходом кредитов.")
    args = parser.parse_args(argv)
    if args.sheet is None and not args.check_voices:
        parser.error("Для подготовки дублей укажите --sheet.")
    if args.resolve_by_name and not (args.generate or args.check_voices):
        parser.error("--resolve-by-name требует --generate или --check-voices.")
    try:
        pending = []
        selected = (args.speaker,) if args.speaker else SPEAKERS
        rows = sheet(args.sheet, speakers=(*SPEAKERS, "Crowd")) if args.sheet else []
        lines = [line for line in rows if line["speaker"] in selected]
        crowd = [line["key"] for line in rows if line["speaker"] == "Crowd"]
        if crowd and not args.speaker:
            print("Отдельно записать зал", *crowd)
            if not lines:
                return 0
        if args.check_voices:
            roles = dict.fromkeys(line["speaker"] for line in lines) if args.sheet else selected
            if not roles:
                raise ValueError("Для выбранной роли нет реплик.")
            credentials(roles, check=True)
            print("Роли проверены без синтеза.", len(roles))
            return 0
        if not lines:
            raise ValueError("Для выбранной роли нет реплик.")
        for line in lines:
            path = args.out / (line["key"] + ".pcm")
            if path.is_symlink():
                raise ValueError("Ссылка вместо дубля.")
            if path.exists():
                if not path.is_file():
                    raise ValueError("Путь дубля занят.")
                with path.open("rb") as src:
                    validate(src.read(byte_limit(line) + 1), line)
                print("Есть", line["key"])
            else:
                pending.append(line)
                print(line["speaker"], line["key"], line["limit_ms"], "мс")
        print("К записи", len(pending), "реплик,", sum(len(line["text"]) for line in pending), "символов.")
        if args.generate and pending:
            api, ids = credentials(dict.fromkeys(line["speaker"] for line in pending), args.resolve_by_name)
            args.out.mkdir(parents=True, exist_ok=True)
            for line in pending:
                data = record(line, api, ids[line["speaker"]])
                save(args.out / (line["key"] + ".pcm"), data)
                print("Записано", line["key"], len(data) * 500 / RATE, "мс")
        return 0
    except ValueError as error:
        print(error, file=sys.stderr)
    except (OSError, http.client.HTTPException):
        print("Ошибка файла или сети. Автоматического повтора нет.", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
