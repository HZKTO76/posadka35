#!/usr/bin/env bash
# Из unreal/. Исходное видео Blender с музыкой и шумами проекта.
set -euo pipefail
out=${1:?Saved/VoiceCheck}
mkdir -p "$out"
"${CXX:-c++}" -std=c++20 -O1 -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic -ISource/Posadka35 \
    Tests/BetVoices.cpp -o "$out/BetVoices"
"$out/BetVoices" Content/PosadkaStory/Voices/Keys "$out/bet.pcm"
ffmpeg -loglevel error -y -i "${2:-Docs/Handoff/SpeechContact/OnTheBet.mp4}" \
    -f s16le -ar 48000 -ac 2 -i "$out/bet.pcm" \
    -filter_complex "[0:a]volume=0.84[bed];[bed][1:a]amix=inputs=2:normalize=0:duration=first,alimiter=limit=0.9:level=false:latency=1[a]" \
    -map 0:v:0 -map "[a]" -t 16 -c:v copy -c:a aac -b:a 80k -movflags +faststart "$out/OnTheBet.mp4"
