#!/usr/bin/env bash
# Из unreal/. Общие заглушки сцены и контроллера берём из FirstStage.
set -euo pipefail
out=${1:?Expected a temporary directory}
src=Source/Posadka35
mkdir -p "$out"
{
    sed -e '/^#include "FirstStage.inl"/,$d' \
        -e '/^    void CafeTake/i\    void RowTake(const PosadkaRow::Take\& Scene) {assert(Registered \&\& Visible); Clock=float(Scene.T);KeyHold=float(Scene.Hit); } void GateTake(const PosadkaGate::Take\& Scene) {assert(Registered \&\& Visible); Clock=float(Scene.T); KeyHold=float(Scene.Hit);}' \
        -e '/^    PosadkaCafe::Take Cafe;/a\    PosadkaRow::Visit RowScene; void RowSound(bool) {ChapterSignal.Playing=true; ++Audio;} PosadkaGate::Visit Gate; bool StartGate(); bool UpdateGate(); void StopGate();' \
        -e 's/} ChapterSignal;/} ChapterSignal,GateEcho;/' \
        -e '/^    void CafeSound/i\    void GateSound() {assert(Gate.Scene.Open); ChapterSignal.Playing=true; ++Audio;}' \
        -e 's/Debut.Open() || Remix.Open() || Cafe.Open/IsValid(FirstRoom)/' \
        -e 's/Lamps\[std::size(PosadkaCafe::Light)\]/Lamps[std::size(PosadkaGate::Light)]/' \
        Tests/FirstStage/Mimic.cpp
    sed -n '/^void APosadkaMode::StopRecording(/,/^}/p' "$src/PosadkaFirstStage.cpp"
    sed '/^#include/d' "$src/PosadkaGateStage.cpp"
} > "$out/GateStage.inl"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic "${opts[@]}" -UNDEBUG \
    -I"$src" -I"$out" Tests/GateStage.cpp -o "$out/GateStage"
"$out/GateStage" | tee "$out/gate-stage.csv"
