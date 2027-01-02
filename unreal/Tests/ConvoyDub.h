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
    if (!File) return {};
    return std::vector<uint8_t>(std::istreambuf_iterator<char>(File),{});
}
inline std::vector<int16_t> Play(Event When,int Driver,bool Known,bool& Used)
{
    return Render(When,Driver,Known,Used,[](auto& Track,const Line& L)
    {
        const auto Take=Load(L);
        return Overlay(Track,L,Take.data(),Take.size());
    });
}
inline std::vector<int16_t> Play(Event When)
{
    bool Used=false;
    return Play(When,1,false,Used);
}
}
