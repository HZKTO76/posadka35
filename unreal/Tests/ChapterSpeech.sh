#!/usr/bin/env bash
# Из unreal/ — bash Tests/ChapterSpeech.sh Content/PosadkaStory/Voices Saved/ChapterSpeech
set -euo pipefail
voices=${1:?Content/PosadkaStory/Voices}
out=${2:?Saved/ChapterSpeech}
mkdir -p "$out"
src=Source/Posadka35
{
    sed '/^namespace PosadkaChapterSpeech$/,$d' Tests/ChapterAudio.cpp
    echo '#include "TakesFiles.h"'
    sed '/^#include/d;s/FString::FromInt/std::to_string/g' "$src/PosadkaChapterSpeech.cpp"
    sed -n '/^void PlayChapterSignal(/,/^}/p; /^void APosadkaMode::\(Duet\|Letter\|Wall\|Latch\|Spare\|Siding\)Sound(/,/^}/p' "$src/PosadkaChapterSound.cpp"
    cat Tests/ChapterSpeech.inl
} >"$out/ChapterSpeech.cpp"
read -ra opts <<< "${FLAGS:--O2}"
"${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"$src" -ITests \
    "$out/ChapterSpeech.cpp" "$src/PosadkaMaster.cpp" -o "$out/ChapterSpeech"
"$out/ChapterSpeech" "$voices" >"$out/chapter-speech.csv"
