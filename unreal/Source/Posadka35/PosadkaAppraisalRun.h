// №39. При выходе журнал запоминает взвешивание, оттиск и намерение,
// но не проигрывает за игрока прерванную реплику.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaMarketRoad.h"
#include <algorithm>
#include <cmath>

namespace PosadkaAppraisal
{
using PosadkaChapters::Reading;
namespace Road=PosadkaMarket::Road;
inline double Distance(double X,double Y){return std::hypot(Road::Bay.X-X,Road::Bay.Y-Y);}
enum class Event {Shop,Lower,Weigh,Miss,Stamp,Alarm,Lift,Listen,Door,Phone,Reply,Close};
enum class Phase {Idle,Shop,Lower,Weigh,Miss,Check,Stamp,Alarm,Lift,Choose,Answer,Reply,Close,Review};
enum class Voice {None,Tsarev,Utug,Owner,Kasper};

struct Order
{
    // 1 — взвешено, 2 — оттиск, 3 — оставили на месте.
    int Step=0,Pick=0;
    bool Active() const {return Step!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==39 && Step>0 && Step<=3 && Pick>=0 && Pick<=B.OptionsNow().Count() &&
            (!Pick || Step!=1);
    }
    std::string Save(const Reading& B,const std::string& Previous) const
    {
        return Valid(B) ? std::string("W39/")+char('0'+Step)+char('0'+Pick)+"/"+B.Encode():Previous;
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Earlier)
    {
        Order Next;
        if (S.starts_with("W39/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || !R.Decode(S.substr(7))) return false;
            Next={S[4]-'0',S[5]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Earlier={}),...);
        }
        else if (!P.Load(S,B,Earlier...)) return false;
        *this=Next;
        return true;
    }
};

struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Step=0,Pick=0,Offer=0;
    bool Tea=false,Assist=false,Refund=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.85;}
    bool Window() const {return Now==Phase::Weigh && (Assist || (T+1.e-6>=2. && T+1.e-6<3.2));}
    Order Progress() const {return {Step,Pick};}
    // Сход с рукояти продолжается и после быстрого ответа. При пересмотре
    // реплики или загрузке Утюг уже отпустил лоток.
    double ReleaseEnd=0.;
    double Support() const
    {
        if (Now==Phase::Lift || (Now==Phase::Weigh && Assist)) return std::min(1.,T/.43);
        return std::clamp((ReleaseEnd-Clock)/.57,0.,1.);
    }
    void Cut(Phase Next)
    {
        if (Now==Phase::Lift || (Now==Phase::Weigh && Assist)) ReleaseEnd=Clock+.57*Support();
        Now=Next;T=0.;
    }
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=39) return;
        Tea=B.First(37);Refund=B.Choice[37]==2;Offer=B.Choice[38];
        if (Saved.Valid(B)) {Step=Saved.Step;Pick=Saved.Pick;}
        Cut(Pick ? Phase::Answer:Step==1 ? Phase::Check:Step ? Phase::Alarm:Phase::Shop);
    }
    bool Audible() const
    {
        // У помех громкой связи есть источник только при звонке Касперу.
        // Хозяйку слышно через решётку, Утюг отвечает рядом с Царёвым.
        if (Now==Phase::Reply) return Pick==3;
        return Active() && Now!=Phase::Check && Now!=Phase::Choose && Now!=Phase::Review;
    }
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Lower:return Event::Lower;
        case Phase::Weigh:return Event::Weigh;
        case Phase::Miss:return Event::Miss;
        case Phase::Stamp:return Event::Stamp;
        case Phase::Alarm:return Event::Alarm;
        case Phase::Lift:return Event::Lift;
        case Phase::Answer:return Pick==3 ? Event::Phone:Pick==2 ? Event::Door:Event::Listen;
        case Phase::Reply:return Event::Reply;
        case Phase::Close:return Event::Close;
        default:return Event::Shop;
        }
    }
    Voice Speaker() const
    {
        switch (Now)
        {
        case Phase::Shop:case Phase::Stamp:case Phase::Answer:return Voice::Tsarev;
        case Phase::Miss:case Phase::Lift:case Phase::Close:return Voice::Utug;
        case Phase::Alarm:return Voice::Owner;
        case Phase::Reply:return Pick==3 ? Voice::Kasper:Pick==1 ? Voice::Owner:Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Owner:return "ХОЗЯЙКА";
        case Voice::Kasper:return "КАСПЕР";
        default:return "";
        }
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Shop:return Offer==2 ? "У вас акт подписан. А птицу я только принёс.":
            Offer==3 ? "Отбивку скинул. Теперь гляньте на саму птицу.":"Обещал до шести. Вот он, зимородок.";
        case Phase::Lower:return "Царёв ставит бронзу на чашу.";
        case Phase::Weigh:return Assist ? "Утюг придержал весы. Сними показание.":
            "Дождись двух щелчков и остановки стрелки.";
        case Phase::Miss:return "Тише, брат. Тут пол ходуном. Давай придержу.";
        case Phase::Check:return "Под чашей продавлен номер акта. Снять оттиск?";
        case Phase::Stamp:return "Три, семь, один, четыре. Ещё один такой акт?";
        case Phase::Alarm:return "Тридцать пятая серия?! Птицу украли! Зову полицию!";
        case Phase::Lift:return "Я заберу.";
        case Phase::Choose:return "Бронза у Утюга. Хозяйка потянулась к телефону.";
        case Phase::Answer:
            if (Pick==3) return "Термос помните? Звоню Касперу.";
            if (Pick==2) return "Мы вместе. И уйдём вместе.";
            if (Refund) return "На чеке Халифакс. Он звонил?";
            if (Offer==3) return "А перед нами кому открывали?";
            if (Step==2) return "Под чашей номер. Чей это акт?";
            return "Кто сказал, что мы её украли?";
        case Phase::Reply:
            if (Pick==3) return "Они со мной! Звоните Халифаксу.";
            if (Pick==2) return "У Ромы адрес. Хочет билет в ДК.";
            return Refund ? "Он. Я ему за поиск уже заплатила!":
                Offer==3 ? "Халифаксу. Он взял аванс за поиск.":
                Step==2 ? "Халифакса. Я ему аванс отдала.":
                "Халифакс. Я ему аванс отдала.";
        case Phase::Close:
            if (Pick==3) return Step==2 ? "Каспер, найди акт 3714.":"Каспер, собери клиентов.";
            if (Pick==2) return "Мой отдам. Тебе выступать.";
            if (Refund) return "Чек побереги. Для эфира.";
            if (Offer==3) return "Скрип я без бита сохранил.";
            return Step==2 ? "Оттиск мне дай. Я сверю.":"Больше ему не платите.";
        case Phase::Review:return Step==2 ? "Оттиск у Царёва. Расследование ведёт Утюг.":
            "Бронзу не продали. За оценщиком поедет Утюг.";
        default:return "";
        }
    }
    void Advance(double Dt,int Choice,bool Act)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        if (Now==Phase::Weigh && Act)
        {
            if (Window()) {Step=1;Cut(Phase::Check);}
            else Cut(Phase::Miss);
            return;
        }
        if (Now==Phase::Miss && (Choice==2 || Act))
        {
            Assist=Choice==2;Cut(Phase::Weigh);return;
        }
        if (Now==Phase::Check && (Choice==1 || Choice==2))
        {
            if (Choice==1) Cut(Phase::Stamp);
            else {Step=3;Cut(Phase::Alarm);}
            return;
        }
        if (Now==Phase::Choose && Choice>=1 && Choice<=(Tea ? 3:2))
        {
            Pick=Choice;Cut(Phase::Answer);return;
        }
        if (Now==Phase::Review && Choice==1) {Pick=0;Cut(Phase::Choose);return;}
        const auto Delta=std::min(.1,Dt);
        T+=Delta;Clock+=Delta;
        const double At=T+1.e-6;
        if (Now==Phase::Shop && At>=3.2) Cut(Phase::Lower);
        else if (Now==Phase::Lower && At>=1.6) Cut(Phase::Weigh);
        else if (Now==Phase::Weigh && !Assist && At>=3.2) Cut(Phase::Miss);
        else if (Now==Phase::Stamp && At>=2.4) {Step=2;Cut(Phase::Alarm);}
        else if (Now==Phase::Alarm && At>=3.4) Cut(Phase::Lift);
        else if (Now==Phase::Lift && At>=1.6) Cut(Phase::Choose);
        else if (Now==Phase::Answer && At>=3.) Cut(Phase::Reply);
        else if (Now==Phase::Reply && At>=3.4) Cut(Phase::Close);
        else if (Now==Phase::Close && At>=2.6) Cut(Phase::Review);
    }
};
}
