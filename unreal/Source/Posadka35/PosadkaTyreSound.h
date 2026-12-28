// Выход воздуха и удар сложенной резины о дорогу. Моно 48 кГц.
// Очередь содержит события физических шагов, звуковых файлов не требуется.
#pragma once
#include "PosadkaTyreDamage.h"
#include <cstdint>

namespace PosadkaSound
{
class TyreNoise
{
public:
    static constexpr int Rate=48000, Samples=Rate/120;

    // При смене машины и выходе из гаража не воспроизводим старую аварию.
    void Reset(const PosadkaTyres::Damage& T)
    {
        *this=TyreNoise{};
        for (int I=0;I<4;++I)
            Last[I]={T.Air[I],T.Carcass[I].Tear,T.Bead[I].Shift,0.,false};
    }

    void Step(const PosadkaTyres::Damage& T,const double (&Spin)[4],const bool (&Touch)[4],double Radius)
    {
        // Ограничиваем очередь при свёрнутом окне или выключенном звуке.
        // В игровом такте не более 12 подшагов. Устаревшие удары не догоняют машину.
        if (Count==Size) Pop();
        auto& F=Frames[(First+Count++)%Size];
        F={};
        for (int I=0;I<4;++I)
        {
            const auto& C=T.Carcass[I];
            const auto& B=T.Bead[I];
            auto& Old=Last[I];
            const double Lost=std::max(0.,Old.Air-T.Air[I]);
            if (Lost>0.) F.Hiss+=std::sqrt(Lost*Old.Air);
            if (C.Tear>Old.Tear) F.Bang+=C.Tear*(.18+.82*Old.Air);
            if (B.Shift && !Old.Bead) F.Snap+=1.;
            if (Old.Contact && Touch[I] && !T.Overturned && (C.Tear || B.Shift))
            {
                // Время прохождения повреждённого участка через нижнюю точку.
                // Учитываем изменение знака вращения и переход через ±π.
                constexpr double Pi=std::numbers::pi;
                const double Change=std::remainder(Spin[I]-Old.Spin,2.*Pi);
                const double Site=C.Tear ? C.Angle : B.Angle;
                const double Ahead=std::remainder(Site+.5*Pi-Old.Spin,2.*Pi);
                const double Speed=120.*std::abs(Change)*Radius*(1.-T.Collapse(I));
                if (Speed>1. && Ahead*Change>0. && std::abs(Ahead)<=std::abs(Change))
                {
                    const double Weight=T.Flat(I)*(.53*C.Tear+.74*B.Loss());
                    F.Flaps[I]={std::clamp(int(Samples*Ahead/Change),0,Samples-1),
                                Weight*std::min(1.,(Speed-1.)/20.)};
                }
            }
            Old={T.Air[I],C.Tear,B.Shift,Spin[I],Touch[I] && !T.Overturned};
        }
    }

    void Mix(std::int16_t* Out,int N)
    {
        if (!Out) return;
        for (int K=0;K<N && Count;)
        {
            const auto& F=Frames[First];
            const int Take=std::min(N-K,Samples-Cursor);
            const bool Active=Tail || F.Bang || F.Snap || F.Hiss ||
                F.Flaps[0].Level || F.Flaps[1].Level || F.Flaps[2].Level || F.Flaps[3].Level;
            if (Active)
                for (int J=0;J<Take;++J)
                {
                    const double Fx=Render(F,Cursor+J);
                    if (Fx==0.) continue;
                    auto& Dry=Out[K+J];
                    const double Room=Fx>0. ? 32767.-Dry : 32768.+Dry;
                    if (Room>0.) Dry=static_cast<std::int16_t>(Dry+std::lround(Room*std::tanh(Fx*32768./Room)));
                }
            K+=Take;
            Cursor+=Take;
            if (Cursor==Samples) Pop();
        }
    }

private:
    struct Snapshot { double Air=1.,Tear=0.,Bead=0.,Spin=0.; bool Contact=false; };
    struct Tap { int At=0; double Level=0.; };
    struct Frame { double Hiss=0.,Bang=0.,Snap=0.; Tap Flaps[4]{}; };
    static constexpr int Size=16;
    Snapshot Last[4]{};
    Frame Frames[Size]{};
    int Cursor=0,First=0,Count=0,Tail=0;
    std::uint32_t Seed=0x35c6u;
    double High=0.,Mid=0.,Low=0.,Base=0.,Burst=0.,Rubber=0.,Hiss=0.,Shock=0.,Return=0.;

    void Pop()
    {
        First=(First+1)%Size;
        --Count;
        Cursor=0;
    }
    double Render(const Frame& F,int At)
    {
        double Strike=0.;
        if (!At)
        {
            Strike=.49*F.Bang+.25*F.Snap;
            Burst+=F.Bang+.31*F.Snap;
            Rubber+=F.Snap*.57;
            if (F.Hiss>0.) Tail=Rate/5;
        }
        for (auto& Flap:F.Flaps)
            if (At==Flap.At && Flap.Level>0.)
            {
                Strike+=.078*Flap.Level;
                Rubber+=.72*Flap.Level;
            }
        if (Strike>0.)
        {
            Shock+=Strike;
            Return+=Strike;
            Tail=Rate/5;
        }
        if (!Tail) return 0.;
        --Tail;
        Seed=1664525u*Seed+1013904223u;
        const double Air=(Seed>>8)*(1./8388608.)-1.;
        High+=.52*(Air-High);
        Mid+=.104*(Air-Mid);
        Low+=.026*(Air-Low);
        Base+=.006*(Air-Base);
        Hiss+=.004*(F.Hiss-Hiss);
        // Короткий фронт давления, затухающий шелест струи и глухой
        // низкочастотный удар складки. Все огибающие привязаны к 48 кГц.
        Shock*=.993;
        Return*=.9986;
        Burst*=.9982;
        Rubber*=.9976;
        return Shock-.20*Return+(Low-Base)*(.95*Burst+1.17*Rubber)+
               (Mid-Low)*(.58*Burst+.23*Rubber)+(High-Mid)*(.24*Burst+.40*Hiss);
    }
};
}
