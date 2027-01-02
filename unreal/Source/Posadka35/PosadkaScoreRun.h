// №66 «Старые счёты». Утюг осматривает две улики в любом порядке.
#pragma once
#include "PosadkaScoreCues.h"
#include "PosadkaScoreGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaScore
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Desk,Pass,Sweep,Miss,Joint,Plan,Choose,Answer,Review};

struct Order
{
    int Seen=0,Pick=0;
    bool Missed=false,Help=false;
    bool Active() const {return Seen!=0 || Missed;}
    bool Valid(const Reading& B) const
    {
        return B.Page==66 && Active() && Seen>=0 && Seen<=3 &&
            (!Pick || (Seen==3 && (Pick==1 || Pick==2))) &&
            (!Missed || !(Seen&2)) && (!Help || (Seen&2));
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("S66/")+char('0'+Seen)+char('0'+Pick)+char('0'+Missed)+
            char('0'+Help)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S66/"))
        {
            Reading R;
            if (S.size()<=9 || S[8]!='/' || S.substr(4,4).find_first_not_of("0123")!=S.npos ||
                S[6]>'1' || S[7]>'1' || !R.Decode(S.substr(9))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]=='1',S[7]=='1'};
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
    double T=0.,Clock=0.,Lock=-1.;
    int Copy=0;
    bool Waiver=false,Hit=false,Pressed=false,Assist=false;
    static constexpr double Margin=.25;
    static constexpr double Beat(){return Seconds;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Window() const {return Now==Phase::Sweep && !Pressed && std::abs(T-Beat())<=Margin+1.e-6;}
    Order Progress() const {return *this;}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=66) return;
        Copy=B.First(65) ? 1:B.Extra(65) ? 3:2;
        Waiver=B.Waiver;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Answer:Seen==3 ? Phase::Plan:Order::Active() ? Phase::Desk:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Plan:case Phase::Answer:return 4;
        case Phase::Pass:case Phase::Joint:return 3;
        case Phase::Sweep:return 2;
        case Phase::Miss:return 1;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        constexpr Word None{Voice::None,"","",true};
        if (I<0 || I>=Parts()) return None;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I==0 ? std::clamp(Copy,1,3)-1:I==1 ? 3:I==2 ? 4+int(Waiver):6];
        case Phase::Pass:return Sheet[I==2 && (Seen&2) ? 27:7+I];
        case Phase::Miss:return Sheet[10];
        case Phase::Joint:return Sheet[I==2 && !(Seen&1) ? 26:11+I];
        case Phase::Plan:return Sheet[14+I];
        case Phase::Answer:return Pick==1 || Pick==2 ? Sheet[18+4*(Pick-1)+I]:None;
        default:return None;
        }
    }
    bool Audible() const {return T+1.e-6<Seconds*Parts() && Say(Part()).Actor!=Voice::None;}
    Word Say() const {return Say(Audible() ? Part():-1);}

    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        const bool Back=Tab && !Digit && !E;
        if (Ready())
        {
            if (Back) {Pick=0;Cut(Phase::Choose);}
            return;
        }
        if (Now==Phase::Choose)
        {
            if (Back) Cut(Phase::Desk);
            else if (!Tab && !E && (Digit==1 || Digit==2)) {Pick=Digit;Cut(Phase::Answer);}
            return;
        }
        if (Now==Phase::Desk)
        {
            if (Back && Seen==3) Cut(Phase::Choose);
            if (Tab || E) return;
            if (Digit==1) Cut(Phase::Pass);
            if (Digit==2 || (Digit==3 && Missed))
            {
                Assist=Digit==3;Hit=Pressed=false;Lock=-1.;Cut(Phase::Sweep);
            }
            return;
        }
        const bool Lit=Window();
        T=std::min(T+Step,Seconds*Parts());
        if (Now==Phase::Sweep && !Pressed)
        {
            if (Assist && T+1.e-6>=Beat()) {Hit=Pressed=true;Lock=Beat();}
            else if (!Assist && E && !Tab && !Digit)
            {
                // Сверяем ввод с уже показанной меткой. Звук стартует на текущем тике.
                Hit=Lit;Pressed=true;
                if (Hit) Lock=T;
            }
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:case Phase::Miss:Cut(Phase::Desk);break;
        case Phase::Sweep:
            if (!Hit && !(Seen&2)) Missed=true;
            Cut(Hit ? Phase::Joint:Phase::Miss);
            break;
        case Phase::Pass:case Phase::Joint:
            if (Now==Phase::Joint) {Seen|=2;Help=Assist;Missed=false;}
            else Seen|=1;
            Cut(Seen==3 ? Phase::Plan:Phase::Desk);
            break;
        case Phase::Plan:Cut(Phase::Choose);break;
        case Phase::Answer:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
