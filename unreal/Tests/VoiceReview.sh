#!/usr/bin/env bash
# Из unreal/ с установленными голосами, без доступа к ElevenLabs.
set -euo pipefail
out=${1:?Saved/VoiceCheck}
src=Source/Posadka35
voices=Content/PosadkaStory/Voices
mkdir -p "$out"
python3 -B Tests/TestVoiceDelivery.py
python3 -B Tests/TestElevenTakes.py
python3 -B Tests/VoiceDelivery.py --pending >"$out/pending.json"
cxx=("${CXX:-c++}" -std=c++20 -O1 -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic -I"$src" -I"$out")
"${cxx[@]}" Tests/ChapterCues.cpp "$src/PosadkaMaster.cpp" -o "$out/ChapterCues"
"$out/ChapterCues" >"$out/cues.csv"
python3 -B Tests/ChapterCues.py "$out/cues.csv" "$voices"
sed '/^#include/d' "$src/PosadkaChapterSound.cpp" >"$out/ChapterAudio.inl"
"${cxx[@]}" Tests/ChapterAudio.cpp "$src/PosadkaMaster.cpp" -o "$out/ChapterAudio"
"$out/ChapterAudio"
bash Tests/ChapterSpeech.sh "$voices" "$out"
bash Tests/ChapterTakes.sh "$voices" "$out" >/dev/null
bash Tests/KeysTakes.sh "$voices/Keys" "$out"
python3 -B Tests/VoiceReview.py "$out" >"$out/levels.csv"
