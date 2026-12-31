#!/usr/bin/env bash
set -euo pipefail
w=${1:?Saved/VoiceTrip}
bash Tests/Chapters.sh "$w" --extract
read -ra opts <<< "${FLAGS:--O1}"
"${CXX:-c++}" -std=c++20 "${opts[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG \
    -I"$w" -ISource/Posadka35 Tests/ChapterMode.cpp -o "$w/VoiceTrip"
profile=$(mktemp -d "$w/profile.XXXXXXXX")
"$w/VoiceTrip" "$profile" --voice-trip
cp "$profile/voice-trip.csv" "$profile/voice-playout.csv" "$w/"
