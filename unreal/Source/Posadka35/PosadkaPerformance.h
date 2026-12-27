// Редактирование до подтверждения и планы осмотра. Никаких зависимостей от HUD или движка.
#pragma once

#include "PosadkaStyle.h"

namespace PosadkaPerf
{
enum class Shot { Motor, Filter, Boost, Intake, Exhaust, Transmission, Rear, Wheel, Top };

struct Editor
{
    Build Draft;
    int KitLevel=0;
    int Tab=0, Focus=0, First=0, Drag=-1;
    bool Active=false, Comparing=false;

    void Open(const PosadkaStyle::Catalog& C)
    {
        *this={};
        Draft=C.Performance;
        Active=true;
    }
    const Build& Visible(const PosadkaStyle::Catalog& C) const
    {
        return Active && !Comparing ? Draft : C.Performance;
    }
    bool Close(PosadkaStyle::Catalog& C,bool Accept)
    {
        const bool Apply=Active && !Comparing && Accept && Draft.Valid() && Draft!=C.Performance;
        if (Apply) C.Performance=Draft;
        *this={};
        return Apply;
    }
    int Count() const { return Tab ? int(Draft.Tune.size()) : int(Draft.Level.size()); }
    void SetTab(int New)
    {
        if (Tab==New) return;
        Tab=New;
        Focus=First=0;
        Drag=-1;
    }
    void Change(int Value)
    {
        if (Comparing || !Active) return;
        if (Tab) Draft.Adjust(Focus,Value);
        else
        {
            const int Level=std::clamp(Value,0,3);
            if (Draft.Level[Focus]!=Level) KitLevel=0;
            Draft.Level[Focus]=Level;
        }
    }
    void Step(int Direction)
    {
        Change((Tab ? Draft.Tune[Focus] : Draft.Level[Focus])+Direction);
    }
    Shot Plan() const
    {
        if (Tab)
        {
            if (Focus==1 || Focus==10 || Focus==11 || Focus==12 || Focus==14) return Shot::Wheel;
            if (Focus==2 || Focus==8 || Focus==13 || Focus==15) return Shot::Rear;
            return Shot::Top;
        }
        if (Focus==0) return Shot::Filter;
        if (Focus==4) return Shot::Boost;
        if (Focus==2 || Focus==3) return Shot::Intake;
        if (Focus==10) return Shot::Exhaust;
        if (Focus==14 || Focus==17) return Shot::Rear;
        if (Focus==11 || Focus==12) return Shot::Transmission;
        if (Focus>=13) return Shot::Wheel;
        return Shot::Motor;
    }
    bool OpenHood() const { return Active && !Tab && Focus<10; }
    int Variant() const
    {
        return !Tab && (Focus==0 || Focus==4) ? Draft.Level[Focus] : 0;
    }
    PosadkaOrbit::View View(bool Detail=false) const
    {
        switch (Plan())
        {
            case Shot::Filter:
            {
                // Перелёт между узлами длиннее, чем уточнение ракурса той же детали.
                constexpr PosadkaOrbit::View Views[]={
                    {-.81,.89,1.61,{.208,.58,1.69}},
                    {-.95,.96,1.55,{.242,.60,1.694}},
                    {-.77,1.02,1.52,{.225,.612,1.688}},
                    {-.91,1.08,1.48,{.243,.621,1.708}}
                };
                auto V=Views[Variant()];
                V.Duration=Detail ? .42 : .98;
                return V;
            }
            case Shot::Boost:
            {
                constexpr PosadkaOrbit::View Views[]={
                    {-.39,.92,1.71,{.219,.60,1.455}},
                    {-.55,.98,1.66,{.243,.641,1.413}},
                    {-.38,.83,1.58,{.241,.652,1.504}},
                    {-.54,.97,1.56,{.25,.64,1.517}}
                };
                auto V=Views[Variant()];
                V.Duration=Detail ? .45 : .72;
                return V;
            }
            case Shot::Intake: return {-.46,.86,1.68,{.10,.62,1.48},.61};
            case Shot::Exhaust: return {-2.72,.045,2.68,{.12,.245,-1.71},.92};
            case Shot::Wheel: return {-.89,.15,2.46,{.73,.26,1.27},.8};
            case Shot::Rear: return {-2.21,.16,2.64,{.69,.26,-1.15},.8};
            case Shot::Top: return {-1.12,.34,6.96,{0,.39,.06},.92};
            case Shot::Transmission: return {-.68,.11,6.36,{0,.44,.18},.84};
            default: return {-.57,.60,2.89,{0,.78,1.37},.92};
        }
    }
};

// Ось на задней кромке панели, вдоль Y. Угол отсчитывается от закрытого капота.
struct Bonnet
{
    static constexpr double PivotX=82., PivotZ=96.;
    double Progress=0;
    double Angle() const
    {
        return 64.*Progress*Progress*(3.-2.*Progress);
    }
    void Move(bool Open,double Dt)
    {
        Progress=std::clamp(Progress+std::clamp(Dt,0.,.1)*(Open ? 1./.78 : -1./.63),0.,1.);
    }
};
}
