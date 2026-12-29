// Выход воздуха, удары шины и скрежет голого диска. Моно 48 кГц.
// Очередь содержит события физических шагов, звуковых файлов не требуется.
#pragma once
#include "PosadkaTyreDamage.h"
#include "PosadkaResonator.h"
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
            Last[I]={T.Air[I],T.Carcass[I].Tear,T.Bead[I].Shift,0.,false,T.Belt[I].Gone(),T.Carcass[I].SecondTear};
    }

    void Step(const PosadkaTyres::Damage& T,const double (&Spin)[4],const bool (&Touch)[4],double Radius,
              const std::array<double,4>& Impulses={},const std::array<double,4>& Slip={})
    {
        // Ограничиваем очередь при свёрнутом окне или выключенном звуке.
        // В игровом такте не более 12 подшагов. Устаревшие удары не догоняют машину.
        if (Count==Size) Pop();
        auto& F=Frames[(First+Count++)%Size];
        F={};
        bool OtherRubber=false;
        for (int I=0;I<4;++I)
        {
            // Звон только при новом ударе в обод. После ремонта и повторного
            // входа сама по себе неподвижная вмятина звука не даёт.
            if (Touch[I] && !T.Overturned && Impulses[I]>F.Metal && T.Flange(I)>0.)
            {
                F.Metal=Impulses[I];
                F.Pitch=std::clamp(19.1/(T.Flange(I)*T.RimScale),.63,1.25);
            }
            const auto& C=T.Carcass[I];
            const auto& B=T.Bead[I];
            auto& Old=Last[I];
            const bool Contact=Touch[I] && !T.Overturned;
            if (T.Belt[I].Gone())
            {
                // Блокировка прекращает качение. Скользящий при этом
                // обод скребёт дорогу только при реальном контакте.
                if (Contact && T.Bare(I))
                {
                    const double Turn=Old.Contact ? std::remainder(Spin[I]-Old.Spin,2.*std::numbers::pi) : 0.;
                    const double Rolling=120.*std::abs(Turn)*T.RollingRadius(I,Radius);
                    const double Speed=std::max(Rolling,Slip[I]);
                    if (Speed>.15)
                    {
                        const double Level=std::sqrt(std::min(1.,(Speed-.15)/25.));
                        F.Grind=std::max(F.Grind,Level);
                        if (!Old.Gone) F.Release=std::max(F.Release,.5+.5*Level);
                    }
                }
                F.Cut=true;
                Old={T.Air[I],C.Tear,B.Shift,Spin[I],Contact,true,C.SecondTear};
                continue;
            }
            if (C.Tear>0. || B.Shift!=0. || T.Air[I]<1.) OtherRubber=true;
            const double Lost=std::max(0.,Old.Air-T.Air[I]);
            if (Lost>0.) F.Hiss+=std::sqrt(Lost*Old.Air);
            if (C.Tear>Old.Tear) F.Bang+=C.Tear*(.18+.82*Old.Air);
            if (C.SecondTear>Old.SecondTear) F.Bang+=C.SecondTear*(.18+.82*Old.Air);
            if (B.Shift && !Old.Bead) F.Snap+=1.;
            if (Old.Contact && Contact && (C.Tear || B.Shift))
            {
                // Время прохождения повреждённого участка через нижнюю точку.
                // Учитываем изменение знака вращения и переход через ±π.
                constexpr double Pi=std::numbers::pi;
                const double Change=std::remainder(Spin[I]-Old.Spin,2.*Pi);
                const double Speed=120.*std::abs(Change)*Radius*(1.-T.Collapse(I));
                const auto TapAt=[&](double Site,double Amount)
                {
                    const double Ahead=std::remainder(Site+.5*Pi-Old.Spin,2.*Pi);
                    if (Speed>1. && Ahead*Change>0. && std::abs(Ahead)<=std::abs(Change))
                        F.Flaps[F.Taps++]={std::clamp(int(Samples*Ahead/Change),0,Samples-1),
                                          T.Flat(I)*Amount*std::min(1.,(Speed-1.)/20.)};
                };
                TapAt(C.Tear ? C.Angle : B.Angle,.53*C.Tear+.74*B.Loss());
                if (C.SecondTear) TapAt(C.SecondAngle,.53*C.SecondTear);
            }
            Old={T.Air[I],C.Tear,B.Shift,Spin[I],Contact,false,C.SecondTear};
        }
        // У соседней повреждённой шины может ещё затухать свой хлопок.
        F.Cut=F.Cut && !OtherRubber;
    }

    void Mix(std::int16_t* Out,int N)
    {
        if (!Out) return;
        for (int K=0;K<N && Count;)
        {
            const auto& F=Frames[First];
            const int Take=std::min(N-K,Samples-Cursor);
            if (!Cursor)
            {
                if (F.Cut && Tail)
                {
                    Tail=0;
                    High=Mid=Low=Base=Burst=Rubber=Hiss=Shock=Return=0.;
                }
                if (!F.Grind && ContactLevel>0.)
                {
                    Scrape=Shell={};
                    ContactLevel=Coarse=Fine=Peel=0.;
                }
            }
            const bool Active=Tail || RingLeft || F.Bang || F.Snap || F.Hiss || F.Metal || F.Grind || F.Taps;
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
    struct Snapshot { double Air=1.,Tear=0.,Bead=0.,Spin=0.; bool Contact=false,Gone=false; double SecondTear=0.; };
    struct Tap { int At=0; double Level=0.; };
    struct Frame
    {
        double Hiss=0.,Bang=0.,Snap=0.,Metal=0.,Pitch=1.,Grind=0.,Release=0.;
        bool Cut=false;
        int Taps=0;
        Tap Flaps[8]{}; // до двух очагов на каждом из четырёх колёс
    };
    static constexpr int Size=16;
    Snapshot Last[4]{};
    Frame Frames[Size]{};
    Resonator<Rate> Lip,Drum,Spoke,Hub;
    int RingLeft=0;
    int Cursor=0,First=0,Count=0,Tail=0;
    std::uint32_t Seed=0x35c6u;
    double High=0.,Mid=0.,Low=0.,Base=0.,Burst=0.,Rubber=0.,Hiss=0.,Shock=0.,Return=0.;
    Resonator<Rate> Scrape,Shell;
    std::uint32_t GritSeed=0x45dd4u;
    double ContactLevel=0.,Coarse=0.,Fine=0.,Peel=0.;

    void Pop()
    {
        First=(First+1)%Size;
        --Count;
        Cursor=0;
    }
    // Независимая огибающая. Удар не продлевает шипение и не сдвигает
    // генератор шума резины. При одновременных ударах берём самый сильный.
    double Ring(const Frame& F,int At)
    {
        double Contact=0.;
        if (!At && F.Metal>0.)
        {
            Contact=std::sqrt(F.Metal/(F.Metal+105.));
            Lip.Tune(2250.*F.Pitch,.009,.11);
            Drum.Tune(357.*F.Pitch,.028,.20);
            Spoke.Tune(1132.*F.Pitch,.017,.13);
            Hub.Tune(116.*F.Pitch,.017,.23);
            RingLeft=Rate/5;
        }
        if (!RingLeft) return 0.;
        const double Sound=.19*Contact+Lip.Ring(Contact)+Drum.Ring(Contact)+Spoke.Ring(Contact)+Hub.Ring(Contact);
        const double Fade=std::min(1.,RingLeft/240.);
        if (--RingLeft==0) Lip=Drum=Spoke=Hub={};
        return Fade*Sound;
    }

    // Шероховатость дороги возбуждает короткие моды стали. Отрыв
    // протектора даёт один глухой удар с затухающим треском волокон.
    double Grinding(const Frame& F,int At)
    {
        if (!At)
        {
            if (ContactLevel==0.)
            {
                Scrape.Tune(1840.,.003,.044);
                Shell.Tune(579.,.004,.031);
            }
            if (F.Release>0.) Peel=F.Release;
        }
        GritSeed=1664525u*GritSeed+1013904223u;
        const double Noise=(GritSeed>>8)*(1./8388608.)-1.;
        ContactLevel+=.006*(F.Grind-ContactLevel);
        Coarse+=.046*(Noise-Coarse);
        Fine+=(.21+.36*ContactLevel)*(Noise-Fine);
        const double Grain=Fine-Coarse;
        const double Steel=Scrape.Ring(Grain)+Shell.Ring(Grain);
        const double Rip=Peel*(.79*Grain+1.15*Coarse)+(!At ? .46*F.Release : 0.);
        Peel=std::max(0.,.9988*Peel-1.e-7);
        return Rip+ContactLevel*(.117*Grain+.16*Steel);
    }

    double Render(const Frame& F,int At)
    {
        const double Metal=Ring(F,At)+(F.Grind ? Grinding(F,At) : 0.);
        double Strike=0.;
        if (!At)
        {
            Strike=.49*F.Bang+.25*F.Snap;
            Burst+=F.Bang+.31*F.Snap;
            Rubber+=F.Snap*.57;
            if (F.Hiss>0.) Tail=Rate/5;
        }
        for (int I=0;I<F.Taps;++I)
            if (const auto& Flap=F.Flaps[I]; At==Flap.At && Flap.Level>0.)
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
        if (!Tail) return Metal;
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
        return Metal+Shock-.20*Return+(Low-Base)*(.95*Burst+1.17*Rubber)+
               (Mid-Low)*(.58*Burst+.23*Rubber)+(High-Mid)*(.24*Burst+.40*Hiss);
    }
};
}
