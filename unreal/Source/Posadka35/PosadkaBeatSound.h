// №18, «Не выключай бит». Три фразы, стерео PCM16 LR, 48 кГц.
// Реплики в субтитрах. Единственная музыкальная дорожка — оригинал r02.
#pragma once
#include "PosadkaRowSound.h"

namespace PosadkaBeat
{
namespace Cabin
{
using namespace PosadkaCafe::WindowSound;
constexpr int Count=5200*Ms;
constexpr double Open=2.4,Close=4.2;

inline bool Valid(int Line,int Mix)
{
    return Line>=0 && Line<3 && Mix>=0 && Mix<4;
}

// Костяшка по пластиковой обшивке и короткий дребезг тяги замка.
// Царёв справа, Утюг за рулём слева.
inline void Finger(Pcm& Out,int At,double Side,double Level)
{
    Place(Out,At,166,Side,[=](int N)
    {
        const auto& Bank=PosadkaRow::Venue::Metal();
        const double Knock=PosadkaRow::Venue::Car().Body[N]*.78;
        const double Fingernail=Impulses::At(Bank.Sheet,N*3/2);
        const double Lock=Impulses::At(Bank.Latch,N-11*Ms);
        return Level*(Knock+3230.*Fingernail+1730.*Lock)*Soft(166*Ms-N,64*Ms);
    });
}

inline void Coat(Pcm& Out,int At,int Span,int Salt,double Level)
{
    Place(Out,At,Span,.82,[=,Fold=Air{}](int N) mutable
    {
        const double Wind=Fold.Band(Noise(N+Salt),.029,.33);
        return Level*Wind*Soft(N,84*Ms)*Soft(Span*Ms-N,178*Ms)*
            (1.+.43*std::sin(.0012*N)+.21*std::sin(.0021*N));
    });
}

// В ЛР-каналах сохраняем фазу мастера. В частном дубле записали голос
// вблизи, в сольном играет одна колонка, у зала есть возврат от стены ДК.
inline void Track(Pcm& Out,const PosadkaSound::Master* Song,int Line,int Mix,int First,bool Answer)
{
    if (!Song || !Song->Ready()) return;
    Song->OnTheBet(Out.data()+2*First,Count-First,double(Line*Count+First)/Rate);
    for (int N=Count-1;N>=First;--N)
    {
        const double Level=Soft(Count-1-N,255*Ms)*Soft(N-First,(Answer ? 63:101)*Ms);
        const double Duck=1.-.88*Soft(N-2060*Ms,307*Ms);
        const double Gain=Level*(Answer ? .94:Duck);
        const double Left=Out[2*N],Right=Out[2*N+1];
        for (int C=0;C<2;++C)
        {
            const double Direct=C ? Right:Left;
            const int J=N-(C ? 46:37)*Ms;
            const double Wall=J>=First ? Out[2*J+1-C]*.18:0.;
            const double Feed=Mix==0 ? .29*(Left+Right):
                Mix==2 ? .83*Direct+Wall:
                Mix==3 ? (C ? .16:.45)*(Left+Right):Direct;
            Out[2*N+C]=Add(0,Gain*Feed);
        }
    }
}
}

inline std::vector<int16_t> Phrase(const PosadkaSound::Master* Song,int Line,int Mix)
{
    using namespace Cabin;
    if (!Valid(Line,Mix)) return {};
    Pcm Out(2*Count);
    Track(Out,Song,Line,Mix,0,false);
    // Между фразами дыхание замедляется, ладонь на панели слабеет.
    const int Knock=421+Line*93;
    const double Force=.95-.17*Line;
    Finger(Out,Knock,.89,Force);
    Finger(Out,Knock+278,.89,.79*Force);
    Coat(Out,1280+Line*136,815,67588+Line*2831,2040.);
    Finger(Out,2047+Line*72,.81,.54*Force);
    if (Mix==2) PosadkaRow::Venue::Hands(Out,125,1050,28,.21,1420.);
    return Out;
}

// Второй слой в абсолютном времени Phrase. На входе пользовательский
// ответ начинается с нуля по уровню. Промах оставляет паузу и шорох ремня.
inline std::vector<int16_t> Echo(const PosadkaSound::Master* Song,int Line,int Mix,bool Hit,
                                 double At=Cabin::Open)
{
    using namespace Cabin;
    if (!Valid(Line,Mix) || !std::isfinite(At)) return {};
    const double When=Hit ? std::clamp(At,Open,Close):Close;
    const int First=int(std::lround(When*Rate)),Begin=int(std::ceil(When*1000.));
    Pcm Out(2*Count);
    if (Hit)
    {
        Track(Out,Song,Line,Mix,First,true);
        Finger(Out,Begin+28,-.84,.94);
        Finger(Out,Begin+306,-.84,.76);
        // Максимум 4200 + 382 + 457 + 64 + 41 = 5144 мс включая отражение.
        if (Mix==2) PosadkaRow::Venue::Hands(Out,Begin+382,457,29,.28,2350.);
        Finger(Out,Begin+593,.89,.85-.16*Line);
    }
    else
    {
        Coat(Out,Begin+16,788,110145+Line*3997,3120.);
        PosadkaRow::Venue::Socket(Out,Begin+427,.87,5900.);
    }
    return Out;
}
}
