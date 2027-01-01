#!/usr/bin/env bash
# Сравнение с первой постановкой. Камеры, костюм, собака и свет финальной версии.
set -euo pipefail
data=${1:?data}
w=${2:?out}
utug=${3:-$data}
scene=${4:-$w/scene}
tmp=$(mktemp -d "$w/earlier.XXXXXXXX")
mkdir "$tmp/Tests"
cp -R Source "$tmp/"
cp Tests/*.h Tests/RoccoExport.cpp "$tmp/Tests/"
python3 -B - "$tmp/Source/Posadka35" <<'PY'
from pathlib import Path
import sys
root = Path(sys.argv[1])
floor = root / "PosadkaRoccoScene.h"
s = floor.read_text()
assert s.count("535.-V*1070.") == 2
floor.write_text(s.replace("535.-V*1070.", "V*1070.-535."))
pose = root / "PosadkaRoccoStage.h"
s = pose.read_text()
i = s.index("    if (Hold>0.f)")
j = s.index("    Layer.Clock=",i)
s = s[:i] + "    if (Hold>0.f) Reach(Bones,-1.f,{-.24f,1.37f,.48f},{.14f,.49f,.92f},{-.28f,-.91f,.22f},Hold,-.56f);\n" + s[j:]
assert "Out ? 512.:121.5" in s
pose.write_text(s.replace("Out ? 512.:121.5","Out ? 512.:118."))
PY
"${CXX:-c++}" -std=c++20 -O1 -pipe -UNDEBUG -I"$tmp/Source/Posadka35" "$tmp/Tests/RoccoExport.cpp" -o "$tmp/RoccoExport"
"$tmp/RoccoExport" "$data" "$utug" "$tmp" 5 -1 > "$tmp/plan5.csv"
cmp "$tmp/plan5.csv" "$scene/plan5.csv"
for pair in '29 1.01 26.91' '5 36.44'; do
    read -ra fields <<< "$pair"
    for t in "${fields[@]:1}"; do
        # 9 полей камеры и 6 × 7 полей ламп. Сами части пса меняют положение.
        "$tmp/RoccoExport" "$data" "$utug" "$tmp" "${fields[0]}" "$t" > "$tmp/earlier.csv"
        "$scene/RoccoExport" "$data" "$utug" "$scene" "${fields[0]}" "$t" > "$tmp/acted.csv"
        python3 -B - "$tmp" <<'PY'
from pathlib import Path
import sys
prev, now = (Path(sys.argv[1],f).read_text().split(',') for f in ('earlier.csv','acted.csv'))
assert prev[:9] == now[:9] and prev[-42:] == now[-42:]
PY
    done
    "${BPY:-python3}" Tests/StarletView.py "$data" "$tmp" "$utug" --rocco "${fields[0]}" --width 490 --threads 2 --samples 3 --times "${fields[@]:1}"
done
python3 -B Tests/RoccoFrames.py "$scene" "$tmp" "$w"
