// «Голос за стеклом». Вокзальная площадь и две метки для записи.
// Вся музыка берётся из уже проверенной мастер-записи Царёва.
#pragma once
#include "PosadkaDebtSound.h"
#include "PosadkaMaster.h"

namespace PosadkaVerse
{
namespace RecorderAudio
{
using PosadkaDebt::WorkshopAudio::Pcm;
using PosadkaDebt::WorkshopAudio::Band;
using PosadkaFirst::FoleyDetail::Noise;
using PosadkaFirst::FoleyDetail::Add;
using PosadkaFirst::FoleyDetail::Soft;
using PosadkaFirst::FoleyDetail::Impulses;
constexpr int Ms=48,Frames=8*48000;

// Угол площади за павильоном. Ветер за стеклом, дальний гул,
// стыки медленно проходящих вагонов с отражением от навеса.
inline Pcm Square()
{
    static const Impulses Hit;
    Pcm Out(Frames*2);
    Band Wind,Axle,Left,Right;
    for (int I=0;I<Frames;++I)
    {
        const double Gate=Soft(I,97*Ms)*Soft(Frames-1-I,281*Ms);
        const double Near=Soft(I,3720*Ms)*Soft(6970*Ms-I,1910*Ms);
        const double Haze=Wind.Step(Noise(I+151244),.003,.032)*2930.;
        const double Rolling=(1280.+2580.*Near)*Axle.Step(Noise(I+831297),.002,.069);
        const double Pan=Soft(I-325*Ms,5810*Ms);
        const int Age=(I+990*Ms)%(1430*Ms);
        const auto Rail=[&](int J)
        {
            return 1370.*Impulses::At(Hit.Latch,J)+612.*Impulses::At(Hit.Sheet,J-122);
        };
        const double Wheels=(.38+.62*Near)*(Rail(Age)+.79*Rail(Age-189*Ms));
        const double L=Haze+(.4+.6*Pan)*(Rolling+Wheels)+891.*Left.Step(Noise(I+49991),.015,.131);
        const double R=Haze+(1.-.6*Pan)*(Rolling+Wheels)+.23*Rail(Age-71*Ms)+1120.*Right.Step(Noise(I+522399),.015,.131);
        Out[2*I]=Add(0,Gate*L);
        Out[2*I+1]=Add(0,Gate*R);
    }
    return Out;
}

// Отрезок исходного PCM без изменения скорости. Время — в миллисекундах.
inline void Clip(Pcm& Out,const Pcm& Source,int At,int From,int Count,double Level)
{
    const int Begin=At*Ms,Offset=From*Ms;
    const int Length=std::min({Count*Ms,Frames-Begin,int(Source.size()/2)-Offset});
    for (int I=0;I<Length;++I)
    {
        const double Gain=Level*Soft(I,6*Ms)*Soft(Length-1-I,32*Ms);
        for (int C=0;C<2;++C)
        {
            auto& To=Out[2*(Begin+I)+C];
            To=Add(To,Gain*Source[2*(Offset+I)+C]);
        }
    }
}

inline void Button(Pcm& Out,int At,double Level)
{
    static const Impulses Key;
    for (int I=0;I<Impulses::Size;++I)
    {
        const int K=2*(At*Ms+I);
        const double Push=Level*(Key.Latch[I]+.37*Impulses::At(Key.Latch,I-454));
        Out[K]=Add(Out[K],Push);
        Out[K+1]=Add(Out[K+1],.86*Push);
    }
}

inline void Bed(Pcm& Out,const PosadkaSound::Master& Song)
{
    // Первые восемь секунд метки «На спор» в переданном r02.
    // На обоих щелчках фон немного отступает. Конец гаснет до остановки.
    Pcm Under(Frames*2);
    Song.OnTheBet(Under.data(),Frames,0.);
    for (int I=0;I<Frames;++I)
    {
        const auto Dip=[&](int At)
        {
            const int Age=I-At*Ms;
            return Soft(Age+132*Ms,121*Ms)*Soft(308*Ms-Age,231*Ms);
        };
        const double Gain=.29*Soft(I-334*Ms,196*Ms)*Soft(7630*Ms-I,557*Ms)*
            (1.-.64*(Dip(2100)+Dip(5400)));
        Out[2*I]=Add(Out[2*I],Gain*Under[2*I]);
        Out[2*I+1]=Add(Out[2*I+1],Gain*Under[2*I+1]);
    }
}
}

// 8 секунд PCM16 LR на 48 кГц. Никакого озвучивания от имени героев.
inline std::vector<int16_t> TakeAudio(const PosadkaSound::Master* Song,bool Truth,bool Roof)
{
    using namespace RecorderAudio;
    static const auto Background=Square();
    auto Out=Background;
    Button(Out,260,8270.);
    Button(Out,7710,5250.);
    // Подсказки из первых двух дел. Ограничитель и нож кассовой ленты.
    Clip(Out,PosadkaDebt::Garage(),2084,1184,202,1.13);
    Clip(Out,PosadkaDebt::Station(),5384,4634,165,.98);
    if (Truth)
    {
        // Дюша. Оставляем на записи гудок товарняка с вокзальной площади.
        Clip(Out,PosadkaDebt::Station(),2700,2600,2220,.46);
    }
    else
    {
        // «На смене». Царёв подкладывает под отговорку шум пневматики.
        Clip(Out,PosadkaDebt::Garage(),2660,2950,1530,1.45);
        Clip(Out,PosadkaDebt::Garage(),4178,5000,745,1.31);
    }
    if (Roof)
    {
        // Распознаваемый ответ только при сохранённом сигнале из пролога.
        static const auto Reply=PosadkaChapters::RoofReply(false);
        Clip(Out,Reply,6565,0,673,.92);
    }
    if (Song && Song->Ready()) Bed(Out,*Song);
    return Out;
}
}
