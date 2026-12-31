// №74 «Вместо взлёта». Режиссёрская сцена над затоном, часы в секундах.
#pragma once
#include "PosadkaBackwaterCues.h"
#include "PosadkaRelayGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaBackwater
{
using PosadkaChapters::Reading;
using PosadkaRelay::Venue;
using PosadkaRelay::Radius;
using PosadkaRelay::Distance;
using PosadkaRelay::Guide;
using PosadkaRelay::Route;
enum class Phase {Idle,Entry,Course,Turn,Approach,Level,Final,Brace,Splash,After,Review};
inline constexpr double Bank=15.,Tolerance=3.,Deadline=PosadkaChapters::CueEnd;
struct Order
{
    bool Entered=false,Aimed=false,Levelled=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==74 && Entered && (!Levelled || Aimed) &&
            Pick>=0 && Pick<=2 && (!Pick || Levelled);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("B74/1")+char('0'+Aimed)+char('0'+Levelled)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("B74/"))
        {
            Reading R;
            if (!S.starts_with("B74/1") || S.size()<=9 || S[8]!='/' ||
                S[5]<'0' || S[5]>'1' || S[6]<'0' || S[6]>'1' || S[7]<'0' || S[7]>'2' ||
                !R.Decode(S.substr(9))) return false;
            Next={true,S[5]=='1',S[6]=='1',S[7]-'0'};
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
    int Side=0;
    bool Convoy=false,Mechanic=false,LastCall=false,Braced=false;
    double T=0.,Clock=0.,Roll=0.,PressAt=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    int SafeSide() const {return Mechanic ? 1:2;}
    bool Right() const {return Side==SafeSide();}
    bool Aligned() const {return std::abs(Roll)<=Tolerance+1.e-6;}
    double Start() const {return Convoy ? .45:.65;}
    bool Window() const {return Now==Phase::Brace && PosadkaChapters::OnCue(T,Start());}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=74) return;
        Convoy=B.Choice[73]==2;Mechanic=B.First(72);LastCall=B.LastCall;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Aimed) Side=SafeSide();
        if (Aimed && !Levelled) Roll=Side==1 ? -Bank:Bank;
        Braced=Pick==1;
        Cut(!Entered ? Phase::Entry:!Aimed ? Phase::Course:!Levelled ? Phase::Approach:
            !Pick ? Phase::Final:Phase::Splash);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 3;
        case Phase::Turn:case Phase::Final:return 1;
        case Phase::Approach:case Phase::Splash:return 2;
        case Phase::After:return 4;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I==0 ? 0:I==1 ? (Convoy ? 1:2):(Mechanic ? 3:4)];
        case Phase::Turn:return Sheet[Right() ? 6:5];
        case Phase::Approach:return Sheet[I==0 ? (Mechanic ? 7:8):9];
        case Phase::Final:return Sheet[10];
        case Phase::Splash:return I==0 ? Deck:Wake;
        case Phase::After:return Sheet[I==0 ? 11:I==1 ? (Pick==1 ? 12:13):
            I==2 ? (Pick==1 ? 14:15):(LastCall ? 16:17)];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Parts()>0 || Now==Phase::Brace;}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(.1,Dt);
        const bool Act=E && !Tab && !Digit;
        const int N=!E && !Tab && (Digit==1 || Digit==2) ? Digit:0;
        const bool Lit=Window();
        T+=Step;Clock+=Step;
        switch (Now)
        {
        case Phase::Course:
            if (N) {Side=N;Cut(Phase::Turn);}
            return;
        case Phase::Turn:
        {
            const double U=std::min(1.,T/Seconds),Sign=Side==1 ? -1.:1.;
            Roll=Sign*(Right() ? Bank*U*U*(3.-2.*U):6.*std::sin(U*3.141592653589793));
            if (T+1.e-6>=Seconds)
            {
                Aimed=Right();
                Roll=Aimed ? Sign*Bank:0.;
                Cut(Aimed ? Phase::Approach:Phase::Course);
            }
            return;
        }
        case Phase::Level:
            if (N) Roll=std::clamp(Roll+(N==1 ? -12.:12.)*Step,-24.,24.);
            if (Act && Aligned()) {Levelled=true;Cut(Phase::Final);}
            return;
        case Phase::Final:
            Roll=std::copysign(std::max(0.,std::abs(Roll)-Step*8.),Roll);
            break;
        case Phase::Brace:
            if (Act && !Braced && (Lit || Window())) {Braced=true;PressAt=std::min(Deadline,T);}
            if (T+1.e-6>=Deadline) {Pick=Braced ? 1:2;Cut(Phase::Splash);}
            return;
        case Phase::Review:
            if (Tab && !E && !Digit) {Pick=0;Braced=false;PressAt=0.;Cut(Phase::Final);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Course);break;
        case Phase::Approach:Cut(Phase::Level);break;
        case Phase::Final:Cut(Phase::Brace);break;
        case Phase::Splash:Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
