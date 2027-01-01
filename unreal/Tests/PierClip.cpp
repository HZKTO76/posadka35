// №75. Бросок круга и подъём Утюга, план 1. Только шумы из игровой сцены.
#include "StarletCast.h"
#include "PierReview.h"
#include "PosadkaPierSound.h"
#include <bit>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace PosadkaPier;
    static_assert(std::endian::native==std::endian::little);
    constexpr int StartMs=9100,EndMs=23700,PerMs=96;
    std::vector<int16_t> Mix((EndMs-StartMs)*PerMs);
    const auto Add=[&](int AtMs,const std::vector<int16_t>& Bed)
    {
        const int Offset=(AtMs-StartMs)*PerMs;
        for (int I=std::max(0,-Offset);I<int(Bed.size()) && Offset+I<int(Mix.size());++I)
        {
            const int Sum=int(Mix[Offset+I])+Bed[I];
            assert(std::abs(Sum)<32767);
            Mix[Offset+I]=int16_t(Sum);
        }
    };
    // Тот же дубль, что при экспорте камер. Всплеск и ответ одновременно.
    auto N=PierReview::Start(1);
    for (int Tick=0;Tick<EndMs*120/1000;++Tick)
    {
        auto& V=N.Pier;
        const auto Before=V.Now;
        const auto Ring=V.Ring.Now;
        PierReview::Next(N,1,Tick,120);
        const int At=int(std::lround((Tick+1)*1000./120));
        if (Before==Phase::Cast && Ring!=V.Ring.Now)
        {
            assert(At==(Ring==PosadkaLifebuoy::Phase::Aim ? 9300:10125));
            Add(At,Ring==PosadkaLifebuoy::Phase::Aim ? Foley::Throw():Foley::Splash());
        }
        if (Before!=V.Now && V.HasSound() && At<EndMs)
        {
            auto Bed=Foley::Sound(V);
            // При склейке новая фаза останавливает фон ожидания.
            if (V.Now==Phase::Cast) Bed.resize((10125-At)*PerMs);
            Add(At,Bed);
        }
    }
    // Две выдержки по 3,6 с из одного прохождения. Фейды 8 мс
    // на границах фрагментов для экспорта, без изменения игровых файлов.
    for (int Offset:{0,20100-StartMs})
    {
        auto* Part=Mix.data()+Offset*PerMs;
        constexpr int Count=3600*PerMs;
        for (int I=0;I<8*PerMs;++I)
        {
            const double Gain=double(I)/(8*PerMs);
            Part[I]=int16_t(Part[I]*Gain);
            Part[Count-1-I]=int16_t(Part[Count-1-I]*Gain);
        }
        for (int J=0;J<Count;J+=50*PerMs)
            assert(std::any_of(Part+J,Part+J+50*PerMs,[](int16_t X){return X!=0;}));
        if (std::fwrite(Part,sizeof(int16_t),Count,stdout)!=Count) return 1;
    }
    return std::fflush(stdout)!=0;
}
