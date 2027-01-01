#!/usr/bin/env bash
# Короткая техническая прослушка. Только звуки без речи из двух очередей кабинета.
set -euo pipefail
out=${1:?bash Tests/DiscListen.sh Saved/Summit}
mkdir -p "$out"
"${CXX:-c++}" -std=c++20 -O1 -pipe -Wall -Wextra -Werror -Wshadow -pedantic \
    -ISource/Posadka35 -x c++ - -o "$out/DiscListen" <<'CPP'
#include "PosadkaDiscSound.h"
#include <fstream>
int main(int argc,char** argv)
{
    if (argc!=2) return 1;
    std::ofstream File(argv[1],std::ios::binary);
    for (int Id:{11,12})
        for (int16_t X:PosadkaDisc::Foley::Sound(Id))
        {
            File.put(char(uint16_t(X)&255));
            File.put(char(uint16_t(X)>>8));
        }
    return File ? 0:1;
}
CPP
"$out/DiscListen" "$out/chime-slide.s16"
ffmpeg -v error -nostdin -y -f s16le -ar 48000 -ac 2 -i "$out/chime-slide.s16" \
    -c:a aac -b:a 48k -movflags +faststart "$out/chime-slide.m4a"
