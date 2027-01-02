#!/usr/bin/env bash
# From unreal/ on Linux. Exercise the real file operations with two processes.
set -euo pipefail
out=${1:?Usage: bash Tests/ChapterWriteRace.sh output-directory}
mkdir -p "$out"
{
    sed '/^struct Avatar/,$d' Tests/DuoSave/Mimic.h
    sed '/^void APosadkaMode::BeginChapters()/,$d; /^#include/d' Source/Posadka35/PosadkaChapterMode.cpp
} > "$out/ChapterJournal.inl"
"${CXX:-c++}" -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG \
    -I"$out" -ISource/Posadka35 Tests/ChapterWriteRace.cpp -o "$out/race"
"$out/race" "$(mktemp -d "$out/saved.XXXXXXXX")"
