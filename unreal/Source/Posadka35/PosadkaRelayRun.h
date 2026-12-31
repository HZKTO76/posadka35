// №71 «Слишком громко». Код передатчика зависит от №66 и площадки №70.
#pragma once
#include "PosadkaRelayCues.h"
#include "PosadkaRelayGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaRelay
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Dial,Listen,Miss,Find,Choose,Answer,Review};
struct Order
{
    bool Entered=false,Missed=false,Locked=false,Assisted=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==71 && Entered && Pick>=0 && Pick<=2 && (!Pick || Locked) &&
            (!Assisted || (Missed && Locked));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("R71/1")+char('0'+Missed)+char('0'+Locked)+char('0'+Assisted)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("R71/"))
        {
            Reading R;
            if (S.size()<=10 || S[9]!='/' || S.substr(4,4).find_first_not_of("01")!=S.npos ||
                S[8]<'0' || S[8]>'2' || !R.Decode(S.substr(10))) return false;
            Next={S[4]=='1',S[5]=='1',S[6]=='1',S[7]=='1',S[8]-'0'};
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
    int Code=1,Band=2,LastBand=2,Notice=0;
    bool Told=false,City=false,Warned=false,Stub=false,Auto=false;
    double T=0.,Clock=0.,Heard=3.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool CanRetry() const {return Now==Phase::Miss && T+1.e-6>=Seconds;}
    bool Window() const {return Now==Phase::Listen && Band==Code && std::abs(T-1.8)<=.200001;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=71) return;
        Told=B.First(66);City=B.First(70);Warned=B.First(69);Stub=B.FlightStub;Notice=B.ShowNotice;
        Code=1+int(!City)+int(!Told);
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Locked) LastBand=Band=Code;
        Cut(!Entered ? Phase::Entry:Pick ? Phase::Answer:Locked ? Phase::Find:Missed ? Phase::Miss:Phase::Dial);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 4;
        case Phase::Miss:return 1;
        case Phase::Find:return 5;
        case Phase::Answer:return 6;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        switch (Now)
        {
        case Phase::Entry:
            if (I==0) return Sheet[City ? 0:1];
            if (I==1) return Sheet[City ? (Warned ? 24:2):Notice==2 ? 26:Notice==1 ? 3:27];
            if (I==2) return Sheet[Told ? 4:5];
            return Sheet[6];
        case Phase::Miss:return CanRetry() ? Quiet:Sheet[7];
        case Phase::Find:
            if (I==0) return Sheet[Assisted ? 25:Stub ? 23:8];
            return Sheet[8+I];
        case Phase::Answer:
            if (I==0) return Pick==1 ? Call:Tape;
            return Sheet[(Pick==1 ? 12:17)+I];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    void Tune(int Channel,bool Help)
    {
        LastBand=Band;Band=Channel;Auto=Help;Cut(Phase::Listen);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const bool Lit=Window(),Retry=CanRetry();
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const bool SoloTab=Tab && !Digit && !E,Act=E && !Digit && !Tab;
        const int N=E || Tab ? 0:Digit;
        switch (Now)
        {
        case Phase::Dial:
            if (N>=1 && N<=3) Tune(N,false);
            return;
        case Phase::Listen:
            if ((Auto && T+1.e-6>=1.8) || (!Auto && Act && (Lit || Window())))
            {
                Locked=true;Assisted=Auto;Heard=T;Auto=false;Cut(Phase::Find);
            }
            else if ((!Auto && Act) || T+1.e-6>=3.) {Heard=T;Missed=true;Cut(Phase::Miss);}
            return;
        case Phase::Miss:
            T=std::min(T,Seconds);
            if (Retry && Act) Cut(Phase::Dial);
            else if (Retry && SoloTab) Tune(Code,true);
            return;
        case Phase::Choose:
            if (N==1 || N==2) {Pick=N;Cut(Phase::Answer);}
            return;
        case Phase::Review:
            if (SoloTab) {Pick=0;Cut(Phase::Choose);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Dial);break;
        case Phase::Find:Cut(Phase::Choose);break;
        case Phase::Answer:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
