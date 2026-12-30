// №36. Утюг ведёт показ. В журнал попадает выбранный участник,
// но не результат отдельного нажатия. Финальный кадр надо подтвердить.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSpotRoad.h"
#include "PosadkaSpotTiming.h"
#include <algorithm>
#include <cmath>

namespace PosadkaSpot
{
using PosadkaChapters::Reading;
using Foley::Event;

inline double Distance(double X,double Y){return std::hypot(Road::DK.X-X,Road::DK.Y-Y);}
inline bool OwnKit(const Reading& B){return B.First(35) || B.Extra(35);}
struct Order
{
    int Pick=0;
    bool Active() const {return Pick==1 || Pick==2;}
    std::string Save(const Reading& B,const std::string& Previous) const
    {
        if (B.Page!=36 || !Active()) return Previous;
        return std::string("S36/")+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Order Next;
        if (S.starts_with("S36/"))
        {
            Reading R;
            if (S.size()<7 || (S[4]!='1' && S[4]!='2') || S[5]!='/' ||
                !R.Decode(S.substr(6)) || R.Page!=36) return false;
            Next.Pick=S[4]-'0';B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};
enum class Phase { Idle,Opening,Reply,Choose,Run,Miss,Applause,Last,Review };
struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Pick=0,Hits=0;
    bool Kit=false,Loan=false,Assist=false,StaticCar=false;
    double HitTime[3]={};
    bool Active() const {return Now!=Phase::Idle;}
    bool Guest() const {return Pick==1;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.6;}
    static constexpr double Radius=.20;
    double Mark() const {return .001*Foley::CueMs(Hits);}
    bool Window() const
    {
        return Now==Phase::Run && Hits<3 && T+1.e-6>=Mark()-Radius && T+1.e-6<Mark()+Radius;
    }
    Event Sound() const
    {
        if (Now==Phase::Run) return Event::Run;
        if (Now==Phase::Miss) return Event::Miss;
        if (Now==Phase::Applause) return Guest() ? Event::Guest:Event::Owner;
        return Event::Arrival;
    }
    bool Audible() const {return Now==Phase::Opening || Now==Phase::Run || Now==Phase::Miss || Now==Phase::Applause;}
    void Cut(Phase Next){Now=Next;T=0.;}
    void Start(int Choice,bool Help=false)
    {
        Hits=0;Pick=Choice;Assist=Help;
        for (auto& Sec:HitTime) Sec=0.;
        Cut(Choice ? Phase::Run:Phase::Choose);
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=36) return;
        Kit=OwnKit(B);Loan=B.Extra(35);
        if (O.Active()) Start(O.Pick);
        else Cut(Phase::Opening);
    }
    const char* Who() const
    {
        if (Now==Phase::Run || Now==Phase::Applause) return "";
        return Now==Phase::Reply || Now==Phase::Miss || Now==Phase::Last ? "ЦАРЁВ":"УТЮГ";
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Opening:return Loan ? "На Данковых стойках. Ещё успеем вернуть?":
            Kit ? "Он всё-таки успел. Сам поставил, за одну ночь.":"Не обманул ты его. Вон, на братовой приехал.";
        case Phase::Reply:return "Помнишь наш первый выезд? Нам тоже уступили.";
        case Phase::Choose:return "Один прожектор. Кого ставим в центр?";
        case Phase::Run:return Hits==3 ? "Держим свет":Assist && Hits==1 ? "Царёв берёт второй удар":
            Hits==0 ? "Открой свет":Hits==1 ? (StaticCar ? "Крупно возьми арку":"Дай сигнал опустить кузов"):"Поймай кадр для афиши";
        case Phase::Miss:return "Слышишь? Я могу взять второй. Ты лови вспышку.";
        case Phase::Applause:return Guest() ? "Площадь встречает Бпанчика":"Читырка в свете софитов";
        case Phase::Last:return Guest() ? (Kit ? "Дай ему мой номер. Вдруг на выезде застрянем.":
            "Смотри, брату звонит. На громкую. Дай им послушать."):"Я на обложке один? Иди сюда, брат. Снимемся вдвоём.";
        case Phase::Review:return Guest() ? "Пусть запомнит этот вечер. Как мы с тобой.":"Давай второй кадр. Только теперь ты держи свет.";
        default:return "";
        }
    }
    void Advance(double Dt,int Choice,bool Act)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        if (Now==Phase::Choose && (Choice==1 || Choice==2)) {Start(Choice);return;}
        if (Now==Phase::Miss || Now==Phase::Review)
        {
            if (Choice==1) {Start(0);return;}
            if (Now==Phase::Miss && (Choice==2 || Act)) {Start(Pick,Choice==2);return;}
        }
        if (Now==Phase::Run && Hits<3 && Act && !(Assist && Hits==1))
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            HitTime[Hits++]=T;
        }
        const double Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        if (Now==Phase::Run)
        {
            if (Assist && Hits==1 && T+1.e-6>=Mark()) {HitTime[1]=Mark();++Hits;}
            if (Hits<3 && T+1.e-6>=Mark()+Radius) Cut(Phase::Miss);
            else if (Hits==3 && T+1.e-6>=5.5) Cut(Phase::Applause);
        }
        else if (Now==Phase::Opening && T+1.e-6>=2.8) Cut(Phase::Reply);
        else if (Now==Phase::Reply && T+1.e-6>=2.8) Cut(Phase::Choose);
        else if (Now==Phase::Applause && T+1.e-6>=3.4) Cut(Phase::Last);
        else if (Now==Phase::Last && T+1.e-6>=2.9) Cut(Phase::Review);
    }
};
}
