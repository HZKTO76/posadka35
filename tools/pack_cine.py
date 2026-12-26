"""Подробные головы ppl/*_cine.json лежат сжатыми. Распаковать: pack_cine.py x файл.json куда.json, собрать обратно: pack_cine.py c откуда.json файл.json"""
import sys, json, gzip, base64
m, a, b = sys.argv[1:4]
if m == 'x': open(b, 'wb').write(gzip.decompress(base64.b64decode(json.load(open(a)))))
else: open(b, 'w').write('"' + base64.b64encode(gzip.compress(open(a, 'rb').read(), 9, mtime=0)).decode() + '"')
