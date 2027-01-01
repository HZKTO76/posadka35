#!/usr/bin/env bash
# Из unreal/. CLIP=1 добавляет 16-секундный показ HUD со звуком.
set -euo pipefail
w=${1:?Saved/Bend}
mkdir -p "$w"
read -ra flags <<< "${FLAGS:--O1}"
cc=("${CXX:-c++}" -std=c++20 "${flags[@]}" -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG -I"Source/Posadka35" -I"$w")
bash Tests/Chapters.sh "$w" --extract
"${cc[@]}" -O0 Tests/ChapterMode.cpp -o "$w/ChapterMode"
profile=$(mktemp -d "$w/profile.XXXXXXXX")
"$w/ChapterMode" "$profile" --finale
"$w/ChapterMode" "$profile" --bend
cp "$profile"/{bend.csv,bend-live.txt,finale-input.csv} "$w/"
"${cc[@]}" Tests/BendSound.cpp -o "$w/BendSound"
"$w/BendSound" > "$w/bend-sound.csv"
"${cc[@]}" Tests/BendBounds.cpp -o "$w/BendBounds"
"$w/BendBounds" > "$w/bend-bounds.csv"
bash Tests/ChapterHud.sh "$w"
"$w/check" --bend "$w"
if [[ ${CLIP:-0} == 1 ]]; then
    python3 -B Tests/BendClip.py "$w" | ffmpeg -v error -y -f rawvideo -video_size 848x516 -pixel_format rgb24 -framerate 15 -i pipe:0 \
        -f s16le -ar 48000 -ac 2 -i "$w/bend.s16" -c:v libx264 -threads 2 -crf 22 -pix_fmt yuv420p -af volume=3dB \
        -c:a aac -b:a 64k -movflags +faststart "$w/Bend.mp4"
    ffmpeg -v error -xerror -i "$w/Bend.mp4" -f null -
    ffprobe -v error -show_entries stream=codec_name,nb_frames,duration "$w/Bend.mp4"
fi
