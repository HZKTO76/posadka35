// №75. На воде остаётся только попытка. В журнал попадают паузы между действиями.
#pragma once
#include "PosadkaPierCues.h"
#include "PosadkaChapters.h"
#include "PosadkaRelayGuide.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaPier
{
using PosadkaChapters::Reading;
using PosadkaRelay::Venue;
using PosadkaRelay::Radius;
using PosadkaRelay::Distance;
using PosadkaRelay::Guide;
using PosadkaRelay::Route;
enum class Phase {Idle,Entry,Cast,Grip,Boat,Pull,After,Review};
struct Order
{
    bool Entered=false,Secured=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=75 || !Entered || Pick<0 || Pick>2 || (Pick==2 && !B.RopeAtPier())) return false;
        return B.First(74) ? !Secured:(!Pick || Secured);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("P75/1")+char('0'+Secured)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("P75/"))
        {
            Reading R;
            if (!S.starts_with("P75/1") || S.size()<=8 || S[7]!='/' ||
                S[5]<'0' || S[5]>'1' || S[6]<'0' || S[6]>'2' || !R.Decode(S.substr(8))) return false;
            Next={true,S[5]=='1',S[6]-'0'};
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
    PosadkaLifebuoy::Cast Ring;
    bool Hurt=false,Mechanic=false,LastCall=false,Rope=false,UnderDeck=false;
    double T=0.,Clock=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=75) return;
        Hurt=!B.First(74);Mechanic=B.First(72);LastCall=B.LastCall;
        Rope=B.RopeAtPier();UnderDeck=B.TowStrap==2;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Secured)
        {
            Ring.Now=PosadkaLifebuoy::Phase::Held;
            Ring.RangeM=Ring.Target(Mechanic);
        }
        Cut(!Entered ? Phase::Entry:Pick ? Phase::Pull:!Hurt ? Phase::Boat:Secured ? Phase::Grip:Phase::Cast);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Pull:case Phase::After:return 3;
        case Phase::Grip:return 1;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        return Cue(int(Now),I,Hurt,Mechanic,LastCall,Pick,UnderDeck);
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    static constexpr int WashSeconds=6;
    bool Waiting() const {return Now==Phase::Cast || Now==Phase::Boat || Ready();}
    bool HasSound() const {return Parts()>0 || Waiting();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(.1,Dt);
        const bool Act=E && !Tab && !Digit;
        T+=Step;Clock+=Step;
        switch (Now)
        {
        case Phase::Cast:
            Ring.Advance(Step,Act,Mechanic);
            if (Ring.Caught()) {Secured=true;Cut(Phase::Grip);}
            return;
        case Phase::Boat:
            if (Rope ? !E && !Tab && (Digit==1 || Digit==2):Act)
            {
                Pick=Rope ? Digit:1;
                Cut(Phase::Pull);
            }
            return;
        case Phase::Review:
            if (Tab && !E && !Digit) {Pick=0;Cut(Phase::Boat);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Hurt ? Phase::Cast:Phase::Boat);break;
        case Phase::Grip:Cut(Phase::Boat);break;
        case Phase::Pull:Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
