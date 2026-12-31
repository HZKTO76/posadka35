// №55. На площадке банка к Утюгу переходит и решение, и управление.
#pragma once
#include "PosadkaBusStopRun.h"

namespace PosadkaCourtesy
{
using PosadkaChapters::Reading;
using PosadkaBusStop::Venue;
using PosadkaBusStop::Distance;
using PosadkaBusStop::Radius;

enum class Voice {None,Tsarev,Utug,Anton,Guard};
enum class Phase {Idle,Entry,Blackout,Switch,Listen,Choose,Grip,Slip,Help,Leave,Review};
inline bool Partner(Phase P){return P>=Phase::Listen && P<=Phase::Review;}

struct Order
{
    Phase Resume=Phase::Idle;
    int Pick=0,Misses=0;
    bool Active() const {return Resume!=Phase::Idle;}
    bool operator==(const Order&) const=default;
    bool Valid(const Reading& B) const
    {
        if (B.Page!=55 || Misses<0 || Misses>2) return false;
        switch (Resume)
        {
        case Phase::Blackout:case Phase::Switch:case Phase::Listen:return !Pick && !Misses;
        case Phase::Choose:return !Pick;
        case Phase::Grip:return Pick==1;
        case Phase::Help:return Pick==1 && !Misses;
        case Phase::Leave:return Pick==2 && !Misses;
        case Phase::Review:return (Pick==1 || Pick==2) && !Misses;
        default:return false;
        }
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("P55/")+char('A'+int(Resume))+char('0'+Pick)+char('0'+Misses)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("P55/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || S[4]<'A' || S[4]>'K' || !R.Decode(S.substr(8))) return false;
            Next={Phase(S[4]-'A'),S[5]-'0',S[6]-'0'};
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
    int Pick=0,Misses=0;
    bool Whole=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    int DurationMs() const
    {
        switch (Now)
        {
        case Phase::Entry:return 6000;
        case Phase::Blackout:case Phase::Listen:return 4000;
        case Phase::Slip:return 2000;
        case Phase::Help:case Phase::Leave:return 8000;
        default:return 0;
        }
    }
    int Part() const {return std::min(3,int((T+1.e-6)*.5));}
    bool Audible() const {return DurationMs()>0;}
    double Open() const {return .8;}
    double Close() const {return Misses==0 ? 2.:2.6;}
    bool Focus() const {return Now==Phase::Grip && (Misses>=2 || (T+1.e-6>=Open() && T<=Close()+1.e-6));}
    Order Progress() const
    {
        if (Now==Phase::Entry || !Active()) return {};
        return {Now==Phase::Slip ? Phase::Grip:Now,Pick,Misses};
    }
    // Доля протянутой руки сохраняется при раннем нажатии, отмене и
    // мгновенном повторе выбора. После загрузки начинаем с исходной позы.
    double Recoil=0.;
    double Extension() const
    {
        const auto Ease=[&](double Span)
        {
            const double U=std::clamp(T/Span,0.,1.);
            return U*U*(3.-2.*U);
        };
        if (Now==Phase::Grip) return Recoil+(1.-Recoil)*Ease(Open());
        if (Now==Phase::Help) return Recoil+(1.-Recoil)*Ease(.27);
        if (Now==Phase::Choose || Now==Phase::Slip || Now==Phase::Leave) return Recoil*(1.-Ease(.42));
        return 0.;
    }
    void Cut(Phase P)
    {
        Recoil=Now==Phase::Grip || Now==Phase::Choose ? Extension():0.;
        Now=P;T=0.;
    }
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=55) return;
        Whole=B.FareCovered();
        if (Saved.Valid(B)){Pick=Saved.Pick;Misses=Saved.Misses;Cut(Saved.Resume);}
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
            if (!I) return Whole ? Word{Anton,"m55_kept","Вы мне время продали."}:
                Word{Anton,"m55_loss","Дорого вам встала пауза."};
            if (I==1) return {Tsarev,"m55_children","Зато дети уехали."};
            return {Utug,"m55_inside","Антон, тут люди."};
        case Phase::Blackout:
            if (!I) return {None,"","Гаснет свет. На лестнице выстрел."};
            return {Tsarev,"m55_stairs","Утюг! На лестнице!"};
        case Phase::Switch:return {None,"","Сторож упал. Утюг к нему ближе."};
        case Phase::Listen:
            if (!I) return {Utug,"m55_hit","Вас задело?"};
            return {Guard,"m55_leg","Ногу подвернул."};
        case Phase::Choose:return {None,"","Антон зовёт дальше. Сторож не может встать."};
        case Phase::Grip:return {None,"",Focus() ? "Возьми его за руку.":"Дождись, пока он протянет руку."};
        case Phase::Slip:return {Utug,"m55_again","Тихо. Ещё раз."};
        case Phase::Help:
            if (!I) return {Utug,"m55_hold","За меня держитесь."};
            if (I==1) return {Guard,"m55_first","Первым ваш пальнул."};
            if (I==2) return {Tsarev,"m55_anton","Антон? Вы видели?"};
            return {Guard,"m55_tell","Приедут, им скажу."};
        case Phase::Leave:
            if (!I) return {Anton,"m55_move","За мной, живо!"};
            if (I==1) return {Guard,"m55_wait","Парень, погоди!"};
            if (I==2) return {Tsarev,"m55_really","Ты его там бросил?"};
            return {Utug,"m55_cashier","Там ещё кассирша."};
        case Phase::Review:return {None,"",Pick==1 ? "Сторож ждёт патруль у лестницы.":"Сторож остался на ступенях."};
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
        default:return "";
        }
    }
    // Switched подтверждает успешную передачу управления в игровом режиме.
    void Advance(double Dt,int Option,bool Act,bool Switched=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(Dt,.1);
        Clock+=Step;
        if (Now==Phase::Switch) {if (Switched) Cut(Phase::Listen);return;}
        if (Now==Phase::Choose)
        {
            T=std::min(.5,T+Step);
            if (Option==1) {Pick=1;Cut(Phase::Grip);}
            if (Option==2) {Pick=2;Misses=0;Cut(Phase::Leave);}
            return;
        }
        if (Now==Phase::Grip)
        {
            if (Switched) {Pick=0;Cut(Phase::Choose);return;}
            if (Act && Focus()) {Misses=0;Cut(Phase::Help);return;}
            T=std::min(4.,T+Step);
            if (Act || (Misses<2 && T>Close()+1.e-6)) {++Misses;Cut(Phase::Slip);}
            return;
        }
        if (!Audible()) return;
        T+=Step;
        if (T+1.e-6<DurationMs()*.001) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Blackout);break;
        case Phase::Blackout:Cut(Phase::Switch);break;
        case Phase::Listen:Cut(Phase::Choose);break;
        case Phase::Slip:Cut(Phase::Grip);break;
        case Phase::Help:case Phase::Leave:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
