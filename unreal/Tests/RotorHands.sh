#!/usr/bin/env bash
# №88. Две диагностические камеры на том же кресле. Меняется только решение рук.
set -euo pipefail
data=${1:?Content/PosadkaData}
w=${2:?Saved/Rotor}
utug=${3:-$data}
tmp=$(mktemp -d "$w/hands.XXXXXXXX")
mkdir "$tmp/Tests"
cp -R Source "$tmp/"
cp Tests/*.h Tests/RotorExport.cpp "$tmp/Tests/"
python3 -B - "$tmp/Source/Posadka35/PosadkaRotorStage.h" <<'PY'
import sys
from pathlib import Path
p = Path(sys.argv[1])
s = p.read_text().replace('#pragma once','#pragma once\n#include <cstdlib>')
i = s.index('    const double T=BeatTime(V),U=')
s = s[:i] + """    if (V.Now==Phase::Cruise && V.T<7.) return {{51.,-16.,98.},{23.,-28.,75.},57.,910};
    if (V.Now==Phase::Cruise) return {{45.,-8.,115.},{32.,8.,79.},69.,911};
""" + s[i:]
i = s.index('        const Vec Centre=')
s = s[:i] + """        if (!Friend && std::getenv("P35_FIRST_GRIP"))
        {
            PosadkaRig::Vec Goal{float(-A.Y*.01),float(A.Z*.01),float(A.X*.01)};
            PosadkaBenchHand::Hand(Left,Bones,1.f,Goal,float(BeatTime(V)),0.f,0.f);
            continue;
        }
""" + s[i:]
p.write_text(s)
PY
"${CXX:-c++}" -std=c++20 -pipe -O0 -UNDEBUG -I"$tmp/Source/Posadka35" "$tmp/Tests/RotorExport.cpp" -o "$tmp/RotorExport"
"$tmp/RotorExport" "$data" "$utug" "$tmp" 1 -1 > "$tmp/plan1.csv"
for pass in before after; do
    if [[ "$pass" == before ]]; then export P35_FIRST_GRIP=1; else unset P35_FIRST_GRIP; fi
    for t in 24.45 25.25; do
        "$tmp/RotorExport" "$data" "$utug" "$tmp" 1 "$t" > "$tmp/$pass$t.csv"
    done
    "${BPY:-python3}" Tests/StarletView.py "$data" "$tmp" "$utug" --rotor 1 --samples 6 --threads 3 --width 490 --times 24.45 25.25
    for t in 24.45 25.25; do mv "$tmp/t$t.jpg" "$tmp/$pass$t.jpg"; done
done
for t in 24.45 25.25; do cmp "$tmp/before$t.csv" "$tmp/after$t.csv"; done
python3 -B - "$tmp" "$w" <<'PY'
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
import sys
folder, out = map(Path,sys.argv[1:])
a = Image.new("RGB",(1016,533),"#0b1720")
draw = ImageDraw.Draw(a)
for x, txt, color in [(12, 'ПЕРВЫЙ ХВАТ', '#efbd76'),(514,'ПОСЛЕ ПРАВКИ', '#88f4da')]:
    draw.text((x,10),txt,font=ImageFont.truetype('DejaVuSans-Bold.ttf',20),fill=color)
draw.text((12,45),'№88   /   Руки Царёва   /   Сетка P35H и позы C++   /   Проверочные камеры Blender Cycles вне UE',
          font=ImageFont.truetype('DejaVuSans.ttf',16),fill='#f5f4eb')
for j, time in enumerate(('24.45','25.25')):
    for i, name in enumerate(('before','after')):
        a.paste(Image.open(folder / (name+time+'.jpg')),(12+502*i,75+214*j))
a.save(out/'Hands.jpg',quality=84,optimize=True)
PY
