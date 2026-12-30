// №30. Бис в «Дилайтс». Время в секундах, общая сетка с №29 и аудиоплеером.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaStepsTiming.h"

namespace PosadkaDelights
{
enum class Phase { Closed,Doors,Friend,Case,Ready,Show,Answer,Slide,Choose,Pay,Reply,Review };
struct Input {bool Act=false;int Pick=0;};
struct Take
{
    Phase Now=Phase::Closed;
    int Mix=0,Choice=0;
    unsigned Late=0,Tried=0,Hits=0;
    bool Together=false,Fight=false,Replay=false;
    double Clock=0.,T=0.,Spare=0.;
    bool Active() const {return Now!=Phase::Closed;}
    bool Review() const {return Now==Phase::Review && Choice>0;}
    bool Marked() const {return (Hits&32u) && std::popcount(Hits)>=4;}
    bool Solo() const {return Together && Marked();}
    bool Ticket() const {return Marked() && (Choice==1 || Choice==3);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const PosadkaChapters::Reading& B)
    {
        *this={};
        if (B.Page!=30 || B.Choice[29]<1 || B.Choice[29]>3) return;
        Mix=B.Choice[29];Late=B.StepsLate;
        Together=B.StepsTogether;Fight=B.Choice[26]==2;
        Cut(Phase::Doors);
    }
    double Duration() const
    {
        switch (Now)
        {
        case Phase::Doors:case Phase::Friend:return 2.5;
        case Phase::Case:case Phase::Answer:return 2.;
        case Phase::Show:return 6.;
        case Phase::Slide:return 1.5;
        case Phase::Pay:case Phase::Reply:return 3.;
        default:return 0.;
        }
    }
    double Beat(int I) const {return .001*PosadkaSteps::FootMs(I,Late);}
    int Next() const
    {
        for (int I=0;I<6;++I) if (T<Beat(I)+.22-1.e-7) return I;
        return 6;
    }
    // Одна попытка на вспышку. Слишком ранний двойной удар не должен
    // засчитать следующую долю, долгий зажим не считается нажатием.
    bool Lit(int I) const {return I>=0 && I<6 && T>=Beat(I)-.22-1.e-7 && T<Beat(I)+.22-1.e-7;}
    void Press(Input K)
    {
        if ((Now==Phase::Ready || Now==Phase::Choose) && K.Act && K.Pick==0)
        {
            Replay=Now==Phase::Choose;
            Tried=Hits=0;
            Cut(Phase::Show);
        }
        else if (Now==Phase::Show && K.Act)
        {
            const int I=Next();
            if (I>=6 || T<Beat(I)-.35-1.e-7 || (Tried&(1u<<I))) return;
            Tried|=1u<<I;
            if (Lit(I)) Hits|=1u<<I;
        }
        else if (Now==Phase::Choose && !K.Act && K.Pick>=1 && K.Pick<=(Solo() ? 3:2))
        {
            Choice=K.Pick;
            Cut(Phase::Pay);
        }
    }
    void Advance(double Dt,Input K={})
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        Press(K);
        constexpr double Tick=1./120.;
        Spare+=std::min(Dt,.1);
        while (Spare>=Tick-1.e-8)
        {
            Clock+=Tick;T+=Tick;Spare-=Tick;
            if (Duration()>0. && T>=Duration()-1.e-7) Cut(Phase(int(Now)+1));
        }
    }
};
inline const char* Speaker(const Take& V)
{
    if (V.Now==Phase::Friend || V.Now==Phase::Slide || V.Now==Phase::Pay) return "УТЮГ";
    if (V.Now==Phase::Answer || (V.Now==Phase::Reply && V.Ticket())) return "ЛЕРА";
    return "ВИКИ";
}
inline const char* Line(const Take& V)
{
    switch (V.Now)
    {
    case Phase::Doors:return V.Fight ? "В этот раз без кулаков. Я открыла кассу.":"Касса открыта. Он опять не заплатил Лере.";
    case Phase::Friend:return V.Mix==2 ? "Слышишь? Царёв снова у микрофона.":
        "Это мы с Царёвым. Он заново учился ходить.";
    case Phase::Case:return "Вся выручка тут. Лерин конверт у него.";
    case Phase::Answer:return V.Solo() ? "Вики, я его отвлеку. Выход на бис!":
        V.Marked() ? "Спасибо. Я думала, зал пустой.":"Потеряла свет. Ещё раз?";
    case Phase::Slide:return "Долю делим на двоих?";
    case Phase::Pay:return V.Choice==1 ? "Мою долю Лере. Она своё отработала.":
        V.Choice==2 ? "Всё забираем. Я за швы друга должен.":
        "Бис, Лера! Вики, забери у него зарплату.";
    case Phase::Reply:return V.Ticket() ? "Мама в прачечной «Старлета». Скажу про вас.":
        V.Choice==2 ? "Она тоже на лекарства копила.":
        V.Fight ? "Лере отдам. Дальше езжай без меня.":"Лера получила деньги. Жду вас на ярмарке.";
    default:return "";
    }
}
}
