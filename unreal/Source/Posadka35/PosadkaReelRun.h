// №80. Контрольная точка у второго кресла. Оба окна можно пропустить.
#pragma once
#include "PosadkaReelCues.h"
#include "PosadkaReelRoad.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaReel
{
using PosadkaChapters::Reading;
struct Order
{
    bool Done=false,Caught=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Done;}
    bool Valid(const Reading& B) const
    {
        return Done && B.Page==80 && Pick>=0 && Pick<=B.OptionsNow().Count();
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("RL80/")+char('0'+Pick)+char('0'+Caught)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("RL80/"))
        {
            Reading R;
            if (S.size()<=8 || S[7]!='/' || S[5]<'0' || S[5]>'3' || S[6]<'0' || S[6]>'1' ||
                !R.Decode(S.substr(8))) return false;
            Next={true,S[6]=='1',S[5]-'0'};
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
    bool Stub=false,Shot=false,Repeated=false;
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    static constexpr double FirstGap=1.,LastGap=1.8,FirstFlash=1.2,LastFlash=2.;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const {return Now==Phase::After ? 4:Now==Phase::Entry || Now==Phase::Source ? 3:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Stub,Caught,Pick,Shot);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    Order Progress() const {return {Done,Done && Caught,Pick};}
    bool Showing() const {return Now==Phase::Flash && T+1.e-6>=FirstFlash && T+1.e-6<LastFlash;}
    bool Window() const
    {
        return Now==Phase::Search ? !Caught && T+1.e-6>=FirstGap && T+1.e-6<LastGap:Showing() && !Shot;
    }
    void Cut(Phase P)
    {
        Now=P;T=Early=0.;Hit=-1.;Repeated=false;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=80) return;
        Stub=B.SteadyLift;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Done ? Phase::Entry:!Pick ? Phase::Choice:Phase::Source);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(4.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        const bool Find=Now==Phase::Search;
        if (Find || Now==Phase::Flash)
        {
            const double Start=Find ? FirstGap:FirstFlash,End=Find ? LastGap:LastFlash;
            bool& Taken=Find ? Caught:Shot;
            if (!Taken && E && !Tab && !Digit)
            {
                if (Window()) {Taken=true;Hit=T;Early=0.;}
                else if (T<Start) Early=.42;
            }
            const double Lost=std::min(End,T+Step)-std::max(Start,T);
            if (!Taken && !Repeated && Lost>(End-Start)*.5+1.e-6)
            {
                Repeated=true;T=Early=0.;return;
            }
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && Digit>0 && Digit<=(Stub ? 3:2))
            {
                Pick=Digit;Shot=false;Cut(Phase::Source);
            }
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E) {Pick=0;Shot=false;Cut(Phase::Choice);}
            return;
        }
        if (T+1.e-6<(Find ? SearchSeconds:Now==Phase::Flash ? FlashSeconds:Seconds*Parts())) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Search);break;
        case Phase::Search:Done=true;Cut(Phase::Choice);break;
        case Phase::Source:Cut(Phase::Flash);break;
        case Phase::Flash:Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
