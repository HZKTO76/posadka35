// №56. Утюг держит пожарную штору на площадке банка.
#pragma once
#include "PosadkaBusStopRun.h"

namespace PosadkaBrace
{
using PosadkaChapters::Reading;
using PosadkaBusStop::Venue;
using PosadkaBusStop::Distance;
using PosadkaBusStop::Radius;

enum class Voice {None,Tsarev,Utug,Anton,Guard,Bpanchik,Cashier,Elder};
enum class Phase {Idle,Entry,Ready,Fall,Result,Lift,Choose,First,Next,Second,Exit,Review};

struct Order
{
    Phase Resume=Phase::Idle;
    int Pick=0,Priority=0,Quarter=0;
    bool Active() const {return Resume!=Phase::Idle;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        if (B.Page!=56 || Priority<0 || Priority>2 || Quarter<0 || Quarter>3) return false;
        if (Resume!=Phase::Lift && Quarter) return false;
        switch (Resume)
        {
        case Phase::Ready:return !Pick && !Priority;
        case Phase::Lift:return Pick==2 && !B.First(36) && !Priority;
        case Phase::Result:case Phase::Choose:return (Pick==1 || Pick==2) && !Priority;
        case Phase::First:case Phase::Next:case Phase::Second:case Phase::Exit:case Phase::Review:
            return (Pick==1 || Pick==2) && Priority>0;
        default:return false;
        }
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("P56/")+char('A'+int(Resume))+char('0'+Pick)+char('0'+(Resume==Phase::Lift ? Quarter:Priority))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("P56/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || S[4]<'A' || S[4]>'L' || !R.Decode(S.substr(8))) return false;
            Next={Phase(S[4]-'A'),S[5]-'0',S[6]-'0'};
            if (Next.Resume==Phase::Lift) {Next.Quarter=Next.Priority;Next.Priority=0;}
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
};

struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Pick=0,Priority=0;
    bool Buddy=false,GuardHelp=false;
    double Held=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Assisted() const {return Pick==2 && Buddy;}
    bool Lost() const {return Pick==2 && !Buddy;}
    bool Senior() const {return Priority==(Now==Phase::Second ? 1:2);}
    int DurationMs() const
    {
        switch (Now)
        {
        case Phase::Entry:return 6000;
        case Phase::Fall:case Phase::Result:case Phase::First:case Phase::Second:case Phase::Exit:return 4000;
        default:return 0;
        }
    }
    int Part() const {return std::min(2,int((T+1.e-6)*.5));}
    bool Audible() const {return DurationMs()>0;}
    double Open() const {return .55;}
    double Close() const {return 1.65;}
    bool Focus() const {return Now==Phase::Fall && !Pick && T+1.e-6>=Open() && T<=Close()+1.e-6;}
    double Height() const
    {
        if (Now<Phase::Fall) return 228.;
        if (Now==Phase::Fall)
        {
            if (T<=2.4) return 228.-43.*(T/2.4)*(T/2.4);
            if (Pick==1) return 185.;
            const double S=std::min(Assisted() ? .43:.75,T-2.4);
            return Assisted() ? 185.-15.*S/.43:185.-36.*S-112.*(S/.75)*(S/.75);
        }
        if (Assisted()) return 170.;
        if (Lost() && (Now==Phase::Result || Now==Phase::Lift))
        {
            const double U=Held*.5;
            return 46.+139.*U*U*(3.-2.*U);
        }
        return 185.;
    }
    int Detent() const {return std::min(4,int(2.*Held+1.e-6));}
    Order Progress() const
    {
        if (Now==Phase::Entry || !Active()) return {};
        if (Now==Phase::Fall) return {Pick ? Phase::Result:Phase::Ready,Pick,0};
        // Защёлка держит створку. Пишем три отсечки подъёма, а не каждый кадр.
        if (Now==Phase::Lift) return {Now,Pick,0,Detent()};
        return {Now,Pick,Priority};
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=56) return;
        Buddy=B.First(36);GuardHelp=B.GuardStatement();
        if (Saved.Valid(B)){Pick=Saved.Pick;Priority=Saved.Priority;Held=.5*Saved.Quarter;Cut(Saved.Resume);}
        else Cut(Phase::Entry);
    }
    struct Word {Voice Actor;const char* Id;const char* Text;};
    Word Say() const
    {
        using enum Voice;
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I) return GuardHelp ? Word{Guard,"m56_warn","Парень! Штора идёт!"}:
                Word{Utug,"m56_motor","Слышишь мотор?"};
            if (I==1) return {Tsarev,"m56_two","Там ещё двое!"};
            return {Utug,"m56_mine","Я подхвачу."};
        case Phase::Ready:return {None,"","Встань под ручки. Жди сигнала."};
        case Phase::Fall:
            if (Pick && T<2.4) return {None,"",Pick==1 ? "Тянись к ручкам!":"Не успел!"};
            return {None,"",Pick ? (Pick==1 ? "Поймал ручки.":"Ручки ушли вниз."):
            Focus() ? "Лови!":"Створка пошла вниз."};
        case Phase::Result:
            if (Assisted()) return !I ? Word{Bpanchik,"m56_show","Узнал? Мы с показа!"}:
                Word{Utug,"m56_together","Левый край держи!"};
            if (Lost()) return !I ? Word{Anton,"m56_bag","Всё, сумку бросаю!"}:
                Word{Utug,"m56_jam","Снизу подниму."};
            if (!I) return {Utug,"m56_grip","Держу! Зови их!"};
            return {Tsarev,"m56_line","Сюда! По одному!"};
        case Phase::Lift:return {None,"","Подними створку за нижнюю рейку."};
        case Phase::Choose:return {None,"","Они уступают друг другу. Кого позвать?"};
        case Phase::First:case Phase::Second:
            if (!I) return Senior() ? Word{Tsarev,"m56_bend","Отец, пригнись!"}:
                Word{Utug,"m56_counter","Девушка, ко мне!"};
            if (Now==Phase::First) return Senior() ? Word{Elder,"m56_walk","Сам, я сам."}:
                Word{Cashier,"m56_heel","Каблук застрял!"};
            return Senior() ? Word{Elder,"m56_out","Всё, вышел."}:
                Word{Cashier,"m56_clear","За мной никого."};
        case Phase::Next:return {None,"",Senior() ? "Старик прошёл. Позови кассира.":"Кассир прошла. Позови старика."};
        case Phase::Exit:
            if (!I) return {Tsarev,"m56_hand","Дай ладонь. Цела?"};
            return {Utug,"m56_count","Пальцы есть. Считай."};
        case Phase::Review:return {None,"",Lost() ? "Оба снаружи. Антон бросил сумку.":
            Assisted() ? "Оба снаружи. Бпанчик выручил.":"Оба снаружи. Сумки целы."};
        default:return {None,"",""};
        }
    }
    Voice Speaker() const {return Say().Actor;}
    const char* Key() const {return Say().Id;}
    const char* Line() const {return Say().Text;}
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Anton:return "АНТОН";
        case Voice::Guard:return "СТОРОЖ";
        case Voice::Bpanchik:return "БПАНЧИК";
        case Voice::Cashier:return "КАССИР";
        case Voice::Elder:return "СТАРИК";
        default:return "";
        }
    }
    void Advance(double Dt,int Option,bool Act,bool Down=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Dt,.1);
        Clock+=Step;
        switch (Now)
        {
        case Phase::Ready:if (Act) Cut(Phase::Fall);return;
        case Phase::Lift:
            if (Down) Held=std::min(2.,Held+Step);
            if (Held+1.e-6>=2.) Cut(Phase::Choose);
            return;
        case Phase::Choose:
            if (Option==1 || Option==2) {Priority=Option;Cut(Phase::First);}
            return;
        case Phase::Next:if (Act) Cut(Phase::Second);return;
        case Phase::Fall:
            if (!Pick && Act) Pick=Focus() ? 1:2;
            if (!Pick && T+Step>Close()+1.e-6) Pick=2;
            break;
        default:break;
        }
        if (!Audible()) return;
        T+=Step;
        if (T+1.e-6<DurationMs()*.001) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Ready);break;
        case Phase::Fall:Cut(Phase::Result);break;
        case Phase::Result:Cut(Lost() ? Phase::Lift:Phase::Choose);break;
        case Phase::First:Cut(Phase::Next);break;
        case Phase::Second:Cut(Phase::Exit);break;
        case Phase::Exit:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
