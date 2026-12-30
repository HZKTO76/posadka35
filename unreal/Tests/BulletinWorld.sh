#!/usr/bin/env bash
# Из unreal/. Те же заглушки камеры, компонентов и света, что у №23–24.
set -euo pipefail
out=${1:?Usage: bash Tests/BulletinWorld.sh output-directory}
src=Source/Posadka35
mkdir -p "$out"
sed '/^#include/d' "$src/PosadkaBulletinWorld.cpp" > "$out/BulletinWorld.inl"
# Переиспользуем только модель объектов UE из соседней сцены, вплоть до ReturnActor.
sed -n '/^struct FVector$/,/^struct APosadkaMode$/ { /^struct APosadkaMode$/!p; }' Tests/StarletWorld.cpp |
    sed -e 's/Story::Point/PosadkaFirst::Point/' -e '/void StarletTake/ {
        s/StarletTake(const Story::Night/BulletinTake(const Story::Take/
        p
        s/BulletinTake(const Story::Take/ShiftTake(const PosadkaShift::Take/
        p
        s/ShiftTake(const PosadkaShift::Take/BillTake(const PosadkaBill::Take/
    }' > "$out/BulletinActors.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/BulletinWorld.cpp -o "$out/BulletinWorld"
"$out/BulletinWorld" | tee "$out/bulletin-world.csv"
"$out/BulletinWorld" --shift | tee "$out/shift-world.csv"
"$out/BulletinWorld" --bill | tee "$out/bill-world.csv"
