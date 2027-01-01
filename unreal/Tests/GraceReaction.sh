#!/usr/bin/env bash
# Запуск после GraceExport и кадров варианта 7. Убираем только одну реакцию в копии заголовка.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/GracePreview}
utug=${3:-$data}
scene=${4:-$w/scene}
tmp=$(mktemp -d "$w/neutral.XXXXXXXX")
mkdir "$tmp/Tests"
cp -R Source "$tmp/"
cp Tests/*.h Tests/GraceExport.cpp "$tmp/Tests/"
python3 -B - "$tmp/Source/Posadka35/PosadkaGracePose.h" <<'PY'
from pathlib import Path
import sys
path = Path(sys.argv[1])
s = path.read_text()
branch = "if (After && Friend && V.Matched)"
assert s.count(branch) == 1
path.write_text(s.replace(branch, "if (false)"))
PY
"${CXX:-c++}" -std=c++20 -O1 -pipe -UNDEBUG -I"$tmp/Source/Posadka35" "$tmp/Tests/GraceExport.cpp" -o "$tmp/GraceExport"
"$tmp/GraceExport" "$data" "$utug" "$tmp" 7 -1 > "$tmp/plan7.csv"
cmp "$tmp/plan7.csv" "$scene/plan7.csv"
times=(39.65 40.72 41.22)
for t in "${times[@]}"; do
    "$tmp/GraceExport" "$data" "$utug" "$tmp" 7 "$t" > "$tmp/still.csv"
    "$scene/GraceExport" "$data" "$utug" "$scene" 7 "$t" > "$tmp/acted.csv"
    cmp "$tmp/still.csv" "$tmp/acted.csv"
done
"${BPY:-python3}" Tests/StarletView.py "$data" "$tmp" "$utug" --grace 7 --width 490 --threads 4 --samples 3 --times "${times[@]}"
python3 -B - "$tmp" "$scene" "$w" <<'PY'
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
before, after, out = map(Path, sys.argv[1:4])
sheet = Image.new('RGB', (1016, 758), '#0b1720')
draw = ImageDraw.Draw(sheet)
font = ImageFont.truetype('DejaVuSans.ttf', 16)
title = ImageFont.truetype('DejaVuSans-Bold.ttf', 21)
draw.text((14, 11), '85    /    УТЮГ         ДО РЕАКЦИИ', '#efbd76', font=title)
draw.text((514, 11), 'ПОСЛЕ     /     «УТЮГА ОСТАВЬТЕ ЗДЕСЬ»', '#88f4da', font=title)
draw.text((15, 45), 'Blender Cycles    /    одна камера и свет    /    позы и мимика C++    /    вне UE', '#f5f4eb', font=font)
for i, t in enumerate(['39.65', '40.72', '41.22']):
    y = 79 + 222*i
    for j, folder in enumerate([before, after]):
        x = 12 + 502*j
        frame = Image.open(folder/f't{t}.jpg')
        assert frame.size == (490, 204)
        sheet.paste(frame, (x, y))
        draw.rectangle((x, y+178, x+74, y+204), fill='#0b1720')
        draw.text((x+5, y+181), f'{t} с', '#f5f4eb', font=font)
sheet.save(out/'Reaction.jpg', quality=80, optimize=True)
PY
