// №50. На столике корешок за концерт. Вика звонит из банка напротив.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaMarketRoad.h"
#include "PosadkaWindowGuide.h"
#include <algorithm>
#include <cmath>

namespace PosadkaWindow
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaMarket::Road::Bay;
inline constexpr double Radius=3.5;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

enum class Phase {Idle,Entry,Ticket,Scan,Wrong,Proof,Choose,Answer,Review};
enum class Voice {None,Tsarev,Utug,Vika};

struct Order
{
    // Храним отложенный ответ и законченную сверку. Сдвиг рамки обратим.
    bool Checked=false,Assisted=false;
    int Pick=0;
    bool Active() const {return Checked;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        return B.Page==50 && Checked && Pick>=0 && Pick<=B.OptionsNow().Count();
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("W50/")+char('0'+Assisted)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("W50/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || (S[4]!='0' && S[4]!='1') || !R.Decode(S.substr(7))) return false;
            Next={true,S[4]=='1',S[5]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Shift=0.;
    int Deal=1,Row=2,From=2;
    bool Stamped=false;
    bool VerifyRow=false,ShowTicket=false,Reconsider=false;
    static constexpr double Travel=.16;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=4.;}
    bool Audible() const {return Active() && Now!=Phase::Choose && Now!=Phase::Scan;}
    int Target() const {return Deal==1 ? 0:Deal==2 ? 1:3;}
    static int Number(int Index){return Index==0 ? 14:Index==1 ? 35:Index==2 ? 48:71;}
    int TicketNo() const {return Number(Target());}
    bool Moving() const {return Now==Phase::Scan && From!=Row && T-Shift+1.e-6<Travel;}
    double Ruler() const
    {
        if (!Moving()) return Row;
        const double U=std::clamp((T-Shift)/Travel,0.,1.);
        return From+(Row-From)*U*U*(3.-2.*U);
    }
    int Part() const
    {
        const int Count=Now==Phase::Entry || Now==Phase::Proof || Now==Phase::Answer ? 4:
            Now==Phase::Ticket || Now==Phase::Wrong || Now==Phase::Review ? 2:1;
        return std::min(Count-1,int((T+1.e-6)*.5));
    }
    void Cut(Phase Next){Now=Next;T=0.;From=Row;Shift=0.;VerifyRow=ShowTicket=Reconsider=false;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=50) return;
        Deal=B.Choice[49];Stamped=B.Waiver;
        if (Saved.Valid(B)) {static_cast<Order&>(*this)=Saved;Row=Target();}
        Cut(Pick ? Phase::Answer:Checked ? Phase::Choose:Phase::Entry);
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:return !I ? Voice::Vika:I==2 ? Voice::Utug:Voice::Tsarev;
        case Phase::Ticket:return !I ? Voice::Vika:Voice::Utug;
        case Phase::Wrong:return !I ? Voice::Tsarev:Voice::Utug;
        case Phase::Proof:case Phase::Answer:return I==1 ? Voice::Utug:I==2 ? Voice::Vika:Voice::Tsarev;
        case Phase::Review:return Ready() ? Voice::None:I ? Voice::Utug:Voice::Vika;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Utug:return "УТЮГ";
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Vika:return "ВИКА";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I) return "Вика. Я у окна, напротив.";
            if (I==1) return Deal==2 ? "Это что за подпись, брат?":Deal==3 ? "Слышал, как зал нас назвал?":"Оба читали. В чём дело?";
            if (I==2) return Deal==2 ? "Я думал, это за звук.":Deal==3 ? "Теперь нас двое и на бумаге.":"У неё другая ведомость.";
            return Stamped ? "Печать та же. Глянь.":"Давай сверим с нашим.";
        case Phase::Ticket:
            if (I) return "Мы брали тридцать пять тысяч.";
            return Deal==1 ? "ДК. Номер четырнадцать.":Deal==2 ? "ДК. Тридцать пятый.":"ДК. Семьдесят первый.";
        case Phase::Scan:return Moving() ? "Сдвигаю рамку…":"Найди номер с корешка БПАН.";
        case Phase::Wrong:return !I ? (Row==2 ? "Сумма сходится.":"Тут тоже миллионы."):"Царь, проверь номер.";
        case Phase::Proof:
            if (!I) return "Три с половиной миллиона?";
            if (I==1) return "Два нуля дописали.";
            return I==2 ? "Деньги картеля. В «Рубеже».":"В банке за твоей спиной?";
        case Phase::Choose:return "В ведомости ваши имена. Вика ждёт ответа.";
        case Phase::Answer:
            if (!I) return Pick==1 ? "Кто ещё видел ведомость?":Pick==2 ? "Утюг, ты про деньги знал?":"В эфире скажем, сколько взяли.";
            if (I==1) return Pick==1 ? "Из наших кто-то?":Pick==2 ? "Ты меня при ней спросил?":"И назовём всех наших.";
            if (I==2) return "Виктория. Радиорубка ДК.";
            return Pick==3 ? "Тогда вживую. Без фанеры.":"Она и диск прочтёт?";
        case Phase::Review:
            if (!I) return "Решать ей. Везите запись.";
            return Pick==2 ? "Потом договорим, Царь.":Pick==3 ? "Я соберу ребят.":"Погнали, брат.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E,bool AudioHold=false)
    {
        // При доигрывании речи часы могут стоять ровно один или несколько кадров.
        // Принимаем команду в очередь, оставляя время реплики без изменений.
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        // Раннее E относится к строке назначения. Новое движение отменяет сверку.
        if (Moving())
        {
            if (E) VerifyRow=true;
            if (Key) VerifyRow=false;
        }
        else if (Now==Phase::Scan)
        {
            if (Key==3) {Assisted=true;Cut(Phase::Ticket);return;}
            if (Key==1 || Key==2)
            {
                From=Row;Row=std::clamp(Row+(Key==1 ? -1:1),0,3);Shift=T;
            }
            else if (E)
            {
                Cut(Row==Target() ? Phase::Proof:Phase::Wrong);
                return;
            }
        }
        else if (Now==Phase::Choose)
        {
            if (Key>=1 && Key<=3) {Pick=Key;Cut(Phase::Answer);return;}
            if (E) {Cut(Phase::Proof);return;}
        }
        else if (Now==Phase::Wrong && Key==3) ShowTicket=!ShowTicket;
        else if (Now==Phase::Review && Key==1) Reconsider=true;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Entry && At>=8.) Cut(Phase::Ticket);
        else if (Now==Phase::Wrong && ShowTicket && At>=4.) {Assisted=true;Cut(Phase::Ticket);}
        else if ((Now==Phase::Ticket || Now==Phase::Wrong) && At>=4.) Cut(Phase::Scan);
        else if (VerifyRow && !Moving()) Cut(Row==Target() ? Phase::Proof:Phase::Wrong);
        else if (Ready() && Reconsider) {Pick=0;Cut(Phase::Choose);}
        else if (Now==Phase::Proof && At>=8.) {Checked=true;Cut(Phase::Choose);}
        else if (Now==Phase::Answer && At>=8.) Cut(Phase::Review);
    }
};
}
