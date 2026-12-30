// №29. Балкон «Старлета», оригинальные шумы и три монтажа r02. PCM16 LR 48 кГц.
#pragma once
#include "PosadkaDawnSound.h"
#include "PosadkaMaster.h"
#include "PosadkaStepsTiming.h"

namespace PosadkaSteps::Foley
{
enum class Event { Start,Left,Right,Slip,Help,Rail,Record,Voice,Clean,Duet,HelpLeft,HelpRight };

namespace Detail
{
using namespace PosadkaCafe::WindowSound;
using PosadkaWard::Corridor::Fabric;
using PosadkaWard::Corridor::Rail;
using PosadkaWard::Corridor::Material;
using PosadkaStarlet::Foley::Detail::Click;

inline void Breath(Pcm& Out,int At,int Span,double Side,double Gain)
{
    Place(Out,At,Span,Side,[=,Throat=Air{},Mouth=Air{}](int N) mutable
    {
        const double T=double(N)/(Span*Ms);
        const double Wind=Throat.Band(Noise(N+At*267),.016,.157);
        const double Airflow=Mouth.Band(Noise(N+At*531),.16,.55);
        return Gain*Soft(N,Span*Ms/4)*Soft(Span*Ms-N,Span*Ms/2)*
            (6100.*Wind+1290.*(1.-T)*Airflow)*(1.+.21*std::sin(16.*T));
    });
}

// Пятка нагружает настил, затем подошва перекатывается на носок.
// Опорная левая нога приземляется увереннее. Справа слышнее волочение.
inline void Sole(Pcm& Out,int At,bool Left,double Side,double Gain)
{
    const int Roll=(Left ? 72:107)*Ms;
    const int Salt=At*382+(Left ? 21237:3255);
    Place(Out,At,369,Side,[=,Leather=Air{},Sand=Air{}](int N) mutable
    {
        const double T=double(N)/Rate;
        const double Grain=Leather.Band(Noise(Salt+N),.026,.37);
        const double Dust=Sand.Band(Noise(Salt+10008+N),.17,.82);
        const double Heel=(8400.*std::sin(Tau*T*(Left ? 108.:119.))+3790.*std::sin(Tau*T*232.7))*
            std::exp(-T/.036)+7390.*Grain*std::exp(-T/.018);
        const double U=double(std::max(0,N-Roll))/Rate;
        const double Toe=Soft(N-Roll,5*Ms)*std::exp(-U/.047)*
            (4830.*std::sin(Tau*U*86.)+4070.*Grain+2510.*Dust);
        const double Drag=Soft(N,16*Ms)*Soft(Roll+57*Ms-N,58*Ms)*(Left ? 1170.:2430.)*Dust;
        return Gain*(Heel+Toe+Drag);
    });
    // Одна короткая отдача от стены номера.
    Place(Out,At+39,198,-Side,[=](int N)
    {
        return Gain*std::exp(-N/2040.)*(1060.*std::sin(Tau*N*109./Rate)+1050.*Impulses::At(Material().Sheet,N));
    });
}

inline Pcm Stand()
{
    Pcm Out(1800*2*Ms);
    Place(Out,2,1780,-.73,[Wind=Air{}](int N) mutable
    {
        return Soft(N,150*Ms)*Soft(1780*Ms-N,218*Ms)*Wind.Band(Noise(12381+N),.007,.052)*
            (1750.+940.*std::sin(N*.00013));
    });
    Fabric(Out,21,615,.23,3640.);
    Breath(Out,382,754,-.1,1.04);
    Rail(Out,765,.81,.72);
    Sole(Out,1320,true,-.47,.67);
    return Out;
}

inline Pcm Move(bool Left,bool Braced)
{
    // На половине Stride ведущая стопа на настиле. Догоняющая
    // касается его уже при 14/15 шага, до следующего сигнала.
    const int Duration=Braced ? 1000:750;
    const int Lead=Duration/2,Trailing=Duration*14/15;
    Pcm Out((Trailing+380)*2*Ms);
    const double Side=Left ? -.66:.61;
    Fabric(Out,6,Lead-47,Side,Braced ? 2520.:1860.);
    Sole(Out,Lead,Left,Side,(Left ? .95:.78)*(Braced ? .84:1.));
    Breath(Out,Lead+21,Trailing-Lead,.12,Left ? .52:.78);
    Sole(Out,Trailing,!Left,-Side,Braced ? .48:.59);
    return Out;
}

inline Pcm Skid()
{
    Pcm Out(810*2*Ms);
    Sole(Out,9,false,.63,.59);
    Place(Out,86,396,.72,[Drag=Air{},Phase=0.](int N) mutable
    {
        const double T=double(N)/Rate;
        Phase+=Tau/Rate*(1056.-821.*T+83.*std::sin(81.*T));
        return Soft(N,37*Ms)*Soft(396*Ms-N,82*Ms)*
            (2720.*std::sin(Phase)+6900.*Drag.Band(Noise(311+N),.072,.59))*
            (.7+.3*std::sin(.0094*N));
    });
    Fabric(Out,214,430,-.13,4180.);
    Rail(Out,395,.82,1.18);
    Breath(Out,490,290,.04,1.31);
    return Out;
}

inline Pcm Hold(bool Together)
{
    Pcm Out((Together ? 1120:860)*2*Ms);
    if (Together)
    {
        Sole(Out,19,true,-.84,.91);
        Fabric(Out,145,419,-.42,5130.);
        Fabric(Out,301,402,.19,3450.);
        Breath(Out,364,680,.24,1.29);
    }
    else
    {
        Rail(Out,27,.86,1.09);
        Fabric(Out,141,411,.66,2640.);
        Rail(Out,306,.82,.37);
        Breath(Out,338,480,-.11,1.03);
    }
    return Out;
}

inline Pcm Button()
{
    Pcm Out(920*2*Ms);
    Fabric(Out,16,427,-.52,2480.);
    Click(Out,325,-.44,5940.,Material().Latch);
    Click(Out,366,-.39,2670.,Material().Sheet);
    Breath(Out,427,407,-.16,.83);
    return Out;
}

// Во всех трёх прослушиваниях один и тот же фрагмент пользовательской записи.
// Отсчёт Утюга дан шагами. Отдельной записи его речи в исходниках нет.
inline Pcm Listen(Event Cue,const PosadkaSound::Master* Song,unsigned Late)
{
    constexpr int Count=6*Rate;
    Pcm Out(2*Count);
    if (Song && Song->Ready())
    {
        Song->OnTheBet(Out.data(),Count,10.);
        for (int I=0;I<Count;++I)
        {
            const double Fade=Soft(I,71*Ms)*Soft(Count-1-I,190*Ms);
            const double Gain=Fade*(.47+.53*Soft(I-4870*Ms,314*Ms));
            for (int Ch:{0,1}) Out[2*I+Ch]=Add(0,Gain*Out[2*I+Ch]);
        }
    }
    // Один щелчок воспроизведения остаётся слышен и при отсутствии мастера.
    Click(Out,17,-.44,3470.,Material().Latch);
    if (Cue!=Event::Clean)
    {
        for (int I=0;I<6;++I)
            Sole(Out,FootMs(I,Late),I%2==0,I%2 ? -.23:-.69,.94-.035*I);
    }
    if (Cue==Event::Duet)
    {
        const auto Answer=PosadkaDawn::Foley::Sound(PosadkaDawn::Foley::Event::Answer);
        for (size_t I=0;I<Answer.size();++I) Out[I]=Add(Out[I],1.16*Answer[I]);
    }
    return Out;
}
}

inline std::vector<int16_t> Sound(Event Cue,const PosadkaSound::Master* Song=nullptr,unsigned Late=0)
{
    switch (Cue)
    {
    case Event::Start:return Detail::Stand();
    case Event::Left:case Event::Right:return Detail::Move(Cue==Event::Left,false);
    case Event::HelpLeft:case Event::HelpRight:return Detail::Move(Cue==Event::HelpLeft,true);
    case Event::Slip:return Detail::Skid();
    case Event::Help:case Event::Rail:return Detail::Hold(Cue==Event::Help);
    case Event::Record:return Detail::Button();
    case Event::Voice:case Event::Clean:case Event::Duet:return Detail::Listen(Cue,Song,Late);
    default:return {};
    }
}
}
