// Файловый стенд. Читаем тот же каталог UFS, что в PosadkaConvoyLines.cpp.
#pragma once
#include "PosadkaConvoyLines.h"
#include <cassert>
#include <string>
#include <fstream>
#include <iterator>

namespace PosadkaConvoy::Dialogue
{
inline std::vector<uint8_t> Load(const Line& L)
{
    std::ifstream File(std::string("Content/PosadkaStory/Voices/47/")+L.Key+".pcm",std::ios::binary);
    assert(File);
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(File),{});
}
inline std::vector<int16_t> Play(Event When)
{
    auto Track=PosadkaSoundcheck::Foley::Sound(When);
    if (const auto* L=Find(When))
    {
        const auto Take=Load(*L);
        assert(Mix(Track,*L,Take.data(),Take.size()));
    }
    return Track;
}
}
