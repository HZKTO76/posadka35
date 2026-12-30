// «На спор». Оригинальные шумы бубенца, двери и кузова Читырки.
// Источник вставок в петле — тот самый удар шарика в кадре.
#pragma once
#include "PosadkaFirstFoley.h"
#include <iterator>

namespace PosadkaEncore
{
namespace Detail
{
using PosadkaFirst::FoleyDetail::Noise;
using PosadkaFirst::FoleyDetail::Soft;
constexpr int Ms=48,Rate=48000,Live=8860*Ms,Start=9400*Ms;
// YA TSAREV, 82.5 BPM. Привязка к целому сэмплу от начала, без накопления ошибки.
constexpr int HalfBeat(int N) { return (N*2*Rate+5)/11; }

// Сумма затухающих колебаний оболочки. Частоты и потери у пар
// близких мод различаются из-за прорези бубенца и ушка крепления.
template<std::size_t N>
inline void Strike(std::array<float,N>& Wave,int Begin,double Hz,double Decay,double Strength)
{
    const double W=6.283185307179586*Hz/Rate;
    const double Loss=std::exp(-1./(Rate*Decay));
    const double A=2.*Loss*std::cos(W),B=Loss*Loss;
    double Last=Strength*std::sin(W),Previous=0.;
    for (int I=Begin;I<int(N);++I)
    {
        Wave[I]+=float(Last);
        const double Next=A*Last-B*Previous;
        Previous=Last;
        Last=Next;
    }
}

template<std::size_t N>
inline double Read(const std::array<float,N>& Wave,int Age)
{
    return Age>=0 && Age<int(N) ? Wave[Age]:0.;
}

struct Sounds
{
    std::array<float,410*Ms> Bell{};
    std::array<float,350*Ms> Door{};
    std::array<float,290*Ms> Body{};

    Sounds()
    {
        // Свободный шарик достаёт противоположную стенку и отскакивает.
        const auto Hit=[this](int At,double Gain)
        {
            Strike(Bell,At,2713,.068,Gain*.39);
            Strike(Bell,At,2759,.054,Gain*.33);
            Strike(Bell,At,4184,.032,Gain*.27);
            Strike(Bell,At,5972,.018,Gain*.18);
            Strike(Bell,At,7836,.011,Gain*.13);
            for (int I=0;I<3*Ms;++I)
                Bell[At+I]+=float(Gain*.24*Noise(At+I)*Soft(3*Ms-I,3*Ms));
        };
        Hit(0,6200);
        Hit(1692,-4180);
        Hit(4534,2910);
        Hit(7057,-1180);
        for (int I=0;I<int(Bell.size());++I)
            Bell[I]*=float(Soft(I,10)*Soft(int(Bell.size())-I-1,45*Ms));

        // Воздух при захлопывании, два положения защёлки, дребезг обшивки.
        constexpr int Shut=140*Ms;
        double Air=0.,Seal=0.;
        for (int I=0;I<int(Door.size());++I)
        {
            const double White=Noise(81413+I);
            Air+=.071*(White-Air);
            Seal+=.27*(White-Seal);
            const int J=I-Shut;
            const double Sweep=Soft(I,Shut)*Soft(9*Ms-J,20*Ms);
            const double Catch=J<0 ? 0.:Soft(211-J,211);
            Door[I]=float(Sweep*(4900.*Air+760.*Seal)+Catch*2500.*White);
        }
        Strike(Door,Shut,119,.034,2790);
        Strike(Door,Shut,334,.019,1230);
        Strike(Door,Shut+417,1581,.007,2110);
        Strike(Door,Shut+1297,643,.013,830);
        Strike(Door,Shut+1800,117,.024,630);
        for (int I=0;I<int(Door.size());++I)
            Door[I]*=float(Soft(int(Door.size())-I-1,30*Ms));

        // Короткий глухой удар по панели, низкий отклик полого кузова.
        Strike(Body,0,56,.067,6650);
        Strike(Body,0,88,.032,3550);
        Strike(Body,0,148,.018,1490);
        Strike(Body,0,263,.009,860);
        for (int I=0;I<int(Body.size());++I)
            Body[I]*=float(Soft(I,26)*Soft(int(Body.size())-I-1,48*Ms));
    }
};

// Доля приходится на 9,54 с и далее совпадает с покачиванием героев.
// Короткая вырезка из Bell сделана без транспонирования.
struct Layer { double Sweep,Thump,Clip; int Offset; };
inline constexpr Layer Accents[]={
    {.66,1.,.61,1}, {.72,0.,.44,0}, {.12,.82,0.,0}, {.42,0.,.45,1},
    {.39,.79,0.,0}, {.65,0.,.68,0}, {.16,.79,0.,0}, {.48,.24,.42,1},
    {.76,.67,0.,0}, {.34,0.,.48,1}, {.36,.51,0.,0}, {.25,.4,.47,0}
};
}

// At — время первого кадра с учётом очереди. Фон RoomTone уже в буфере.
// Один отсчёт вычисляется по абсолютному времени, в том числе после R.
inline void Foley(int16_t* Stereo,int Frames,double At,bool Sampled)
{
    using namespace Detail;
    constexpr int Count=int(std::size(Accents));
    constexpr int End=Start+HalfBeat(2*Count)+140*Ms;
    if (!Stereo || Frames<=0 || !std::isfinite(At)) return;
    // Готовим отклики в начале сцены, до крупного плана бубенца.
    static const Sounds Bank;
    if (At>=double(End)/Rate || At<=double(Live-Frames)/Rate) return;
    const int64_t First=std::llround(At*Rate);
    const int From=int(std::max<int64_t>(First,Live)),To=int(std::min<int64_t>(First+Frames,End));
    for (int I=From;I<To;++I)
    {
        double L,R;
        if (I<Start)
        {
            const int N=I-Live;
            L=.86*Read(Bank.Bell,N-6)+.21*Read(Bank.Bell,N-692)+.08*Read(Bank.Bell,N-1640);
            R=Read(Bank.Bell,N)+.16*Read(Bank.Bell,N-851)+.11*Read(Bank.Bell,N-1363);
        }
        else
        {
            L=R=0.;
            // Удар и звон могут затухать уже на фоне следующей двери.
            const int Pulse=(I-Start)*11/(4*Rate);
            for (int J=std::max(0,Pulse-1);J<=std::min(Pulse+1,Count-1);++J)
            {
                const auto& A=Accents[J];
                const int Age=I-Start-HalfBeat(2*J),N=Age-140*Ms;
                const double Low=A.Thump*Read(Bank.Body,N);
                L+=Low+A.Sweep*Read(Bank.Door,Age);
                R+=.95*Low+.78*A.Sweep*Read(Bank.Door,Age-10);
                if (Sampled && A.Clip>0.)
                {
                    const int Cut=I-Start-140*Ms-HalfBeat(2*J+A.Offset);
                    const double Bell=A.Clip*Read(Bank.Bell,Cut)*Soft(102*Ms-Cut,31*Ms);
                    L+=Bell;
                    R+=.91*Bell;
                }
            }
        }
        auto* Out=Stereo+2*(I-First);
        Out[0]=PosadkaFirst::FoleyDetail::Add(Out[0],L);
        Out[1]=PosadkaFirst::FoleyDetail::Add(Out[1],R);
    }
}
}
