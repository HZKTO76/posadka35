// №63 «Сольный выход». Касса и передача куплета — два разных решения.
#pragma once
#include "PosadkaSoloCues.h"
#include "PosadkaChapters.h"
#include "PosadkaSpotRoad.h"
#include "PosadkaStudioGuide.h"
#include "PosadkaBankYardRoad.h"
#include <array>
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaSolo
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSpot::Road::DK;
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}
// Выезд из кармана №62 на уже известный путь к ДК по Энергетиков.
inline constexpr auto Route=[]()
{
    using PosadkaStudio::Road::Node;
    constexpr auto& WayIn=PosadkaStudio::Road::Route;
    constexpr auto Start=PosadkaBankYard::Road::Fork;
    static_assert(WayIn[12].Y==-218.030249 && WayIn[std::size(WayIn)-1].X==Venue.X);
    std::array<Node,std::size(WayIn)-11> Way{};
    Way[0]={Start.X,Start.Y};
    for (std::size_t I=1;I<Way.size();++I) Way[I]=WayIn[11+I];
    return Way;
}();
inline auto Guide(double X,double Y)
{
    return PosadkaStreetGuide::Guide<PosadkaStudio::Road::Node>(Route,X,Y);
}
enum class Phase {Idle,Entry,Choose,Till,Count,Live,Miss,Retry,Verse,Call,Review};

struct Order
{
    int Pick=0;
    bool Passed=false,Shared=false,Assist=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Pick!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==63 && Pick>=1 && Pick<=B.OptionsNow().Count() &&
            (Passed ? Shared || (Pick!=3 && !Assist) : !Shared);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("S63/")+char('0'+Pick)+char('0'+Passed)+char('0'+Shared)+char('0'+Assist)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S63/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || S.substr(5,3).find_first_not_of("01")!=std::string_view::npos ||
                !R.Decode(S.substr(9))) return false;
            Next={S[4]-'0',S[5]=='1',S[6]=='1',S[7]=='1'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};

struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Hits=0;
    bool Stub=false,Told=false,Knock=false;
    bool Waiting=false,MessageSeen=false;
    static constexpr double Margin=.20;
    static constexpr double Beat(int I){return .9+Seconds*I;}
    static constexpr double LiveDuration=3.*Seconds;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Refund() const {return Stub && Told;}
    bool Window() const {return Now==Phase::Live && Hits<3 && std::abs(T-Beat(Hits))<=Margin+1.e-6;}
    Order Progress() const
    {
        Order O=*this;
        // Если прервали выступление, при загрузке снова звучит отсчёт.
        if (!Passed) O.Shared=false;
        return O;
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=63) return;
        Stub=B.TicketStub;Told=B.First(62) || B.Extra(62);Knock=B.SuiteKnock;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Hits=Passed ? 3:0;
        Cut(Passed ? Phase::Verse:Pick ? Phase::Count:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Call:return 3;
        case Phase::Till:case Phase::Count:return 2;
        case Phase::Miss:return 1;
        case Phase::Verse:return 4;
        default:return 0;
        }
    }
    bool Audible() const {return Parts()>0 && T+1.e-6<Parts()*Seconds;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return {Voice::None,"",""};
        switch (Now)
        {
        case Phase::Entry:return Sheet[I==0 ? 0:I==1 ? (Refund() ? 1:Stub ? 2:Told ? 3:4):5];
        case Phase::Till:return Sheet[6+2*(Pick-1)+I];
        case Phase::Count:return Sheet[I==0 ? (Knock ? 12:13):Assist ? 14:Pick==3 ? 15:16];
        case Phase::Miss:return Sheet[17+std::clamp(Hits,0,2)];
        case Phase::Verse:return Sheet[(Shared ? 20:24)+I];
        case Phase::Call:return Sheet[I==0 ? (Shared ? 28:29):29+I];
        default:return {Voice::None,"",""};
        }
    }
    Word Say() const {return Say(Audible() ? Part():-1);}
    void Miss()
    {
        Waiting=Hits==1 && !MessageSeen;
        MessageSeen|=Waiting;
        Cut(Phase::Miss);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        if (Now==Phase::Choose)
        {
            if (!Tab && !E && Digit>=1 && Digit<=(Refund() ? 3:2)) {Pick=Digit;Cut(Phase::Till);}
            return;
        }
        if (Now==Phase::Retry || Ready())
        {
            if (Tab || (E && Digit)) return;
            if (Digit==2)
            {
                static_cast<Order&>(*this)={};Hits=0;Cut(Phase::Choose);
            }
            else if (Digit==1 || (Now==Phase::Retry && E))
            {
                Assist=Now==Phase::Retry && Digit==1;
                Hits=0;Shared=Passed=false;Cut(Phase::Count);
            }
            return;
        }
        if (Now==Phase::Live)
        {
            const bool WasLit=Window();
            T=std::min(T+Step,LiveDuration);
            if (Hits<3)
            {
                const bool Lit=WasLit || Window();
                if (Assist)
                {
                    if (T+1.e-6>=Beat(Hits)) {if (Hits==1) Shared=true;++Hits;}
                }
                else if (E || Tab)
                {
                    // Второй акцент передаёт микрофон. Водитель остаётся Царёвым.
                    const bool Right=Hits==1 ? (Tab || (Pick!=3 && E)):E;
                    if (!Lit || !Right || E==Tab || Digit) {Miss();return;}
                    if (Hits==1) Shared=Tab;
                    ++Hits;
                }
                else if (T>Beat(Hits)+Margin+1.e-6) {Miss();return;}
            }
            if (T+1.e-6>=LiveDuration) {Passed=true;Cut(Phase::Verse);}
            return;
        }
        T=std::min(T+Step,Seconds*Parts());
        if (Audible()) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Choose);break;
        case Phase::Till:Cut(Phase::Count);break;
        case Phase::Count:Cut(Phase::Live);break;
        case Phase::Miss:Cut(Phase::Retry);break;
        case Phase::Verse:Cut(Phase::Call);break;
        case Phase::Call:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
