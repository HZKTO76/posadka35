// Речь №47. Моно PCM16 LE 24 кГц поверх стерео 48 кГц.
// Метки времени общие для субтитров, сборки дублей и игрового звука.
#pragma once
#include "PosadkaSoundcheckSound.h"
#include <algorithm>
#include <cstdint>
#include <vector>

namespace PosadkaConvoy::Dialogue
{
using PosadkaSoundcheck::Foley::Event;
struct Line
{
    Event When;
    const char* Key;
    const char* Actor;
    const char* Text;
    int StartMs,LimitMs;
    int Left,Right;
};
inline constexpr Line Lines[]={
    {Event::Start,"start","Dyusha","Он как раз выезжает. Держись сзади, не свети фарами в спину.",230,3700,58,66},
    {Event::Swap,"swap","Tsarev","Едем ровно. Улыбаемся.",1350,2550,70,68},
    {Event::Breakdown,"breakdown","Tsarev","Стоим. Хорошо стоим.",1650,2250,70,68},
    {Event::Rescue,"rescue","Utug","Так. Никому ни слова. Иди сюда.",480,3400,63,72},
    {Event::Solo,"solo","Tsarev","Греем резину, греем район.",1550,2350,70,68},
    {Event::Crew,"crew","Tsarev","Вот это я понимаю.",2190,1750,70,68},
    {Event::Finish,"finish","Tsarev","Готов.",970,940,70,68}
};
inline const Line* Find(Event When)
{
    for (const auto& L:Lines) if (L.When==When) return &L;
    return nullptr;
}

inline bool Mix(std::vector<int16_t>& Bed,const Line& L,const uint8_t* Data,size_t Bytes)
{
    if (!Data || Bytes%2 || Bytes<48*100 || Bytes>48*size_t(L.LimitMs)) return false;
    const size_t Begin=48*size_t(L.StartMs);
    // Два выходных кадра на отсчёт. Не выпускаем голос за границу сцены.
    if (Begin+Bytes>Bed.size()/2) return false;
    const auto Sample=[&](size_t I){
        const int Word=int(Data[I])+256*int(Data[I+1]);
        return Word<32768 ? Word:Word-65536;
    };
    for (size_t I=0;I<Bytes;I+=2)
    {
        const int A=Sample(I),B=I+2<Bytes ? Sample(I+2):0;
        for (size_t J=0;J<2;++J)
        {
            const size_t Frame=I+J;
            const int Level=int(std::min({Frame,Bytes-1-Frame,size_t(192)}));
            const int Speech=(J ? (A+B)/2:A)*Level/192;
            const int Duck=int(std::min({Frame,Bytes-1-Frame,size_t(1440)}));
            for (size_t Channel=0;Channel<2;++Channel)
            {
                auto& Out=Bed[(Begin+Frame)*2+Channel];
                const int V=int(Out)*(4800-Duck)/4800+Speech*(Channel ? L.Right:L.Left)/100;
                Out=int16_t(std::clamp(V,-32768,32767));
            }
        }
    }
    return true;
}
std::vector<int16_t> Play(Event When);
}
