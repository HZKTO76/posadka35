// №69 «Без посадочного». В машине работают дорожные органы управления.
// Первый сохранённый рубеж — пассажир уже в салоне. Второй — разговор закончен.
#pragma once
#include "PosadkaAirliftCues.h"
#include "PosadkaAirliftGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaAirlift
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Board,Ride,Entry,Sweep,Miss,Proof,Choose,Answer,Review};

struct Order
{
    bool Aboard=false,Heard=false,Entered=false,Missed=false,Printed=false,Copy=false,Assist=false;
    int Pick=0;
    bool Active() const {return Aboard;}
    bool Valid(const Reading& B) const
    {
        if (!Aboard || B.Page!=69 || Pick<0 || Pick>2) return false;
        if (Entered && !Heard) return false;
        if (!Entered && (Missed || Printed)) return false;
        if (!Printed && (Copy || Pick)) return false;
        return !Assist || (Copy && Missed);
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("A69/")+char('0'+Heard)+char('0'+Entered)+char('0'+Missed)+
            char('0'+Printed)+char('0'+Copy)+char('0'+Assist)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("A69/"))
        {
            Reading R;
            if (S.size()<=12 || S[11]!='/' || S.substr(4,6).find_first_not_of("01")!=S.npos ||
                S[10]<'0' || S[10]>'2' || !R.Decode(S.substr(12))) return false;
            Next={true,S[4]=='1',S[5]=='1',S[6]=='1',S[7]=='1',S[8]=='1',S[9]=='1',S[10]-'0'};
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
    int Code=1,Memory=0;
    bool Told=false,Rent=false,Auto=false;
    double T=0.,Clock=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Road() const {return Now==Phase::Board || Now==Phase::Ride;}
    bool Ready() const {return Now==Phase::Review;}
    Order Progress() const {return *this;}
    void Cut(Phase P){Now=P;T=0.;}
    int Lit() const {return Now==Phase::Sweep ? std::clamp(int(T+1.e-6)+1,1,3):0;}
    double Target() const {return Code-.5;}
    bool Window() const {return Lit()==Code && std::abs(T-Target())<=.200001;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=69) return;
        Code=B.Choice[67];Told=B.First(66);Rent=B.First(59);
        Memory=B.First(68) ? 0:!B.Extra(68) ? 1:B.UsedGate() ? 3:2;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(!Aboard ? Phase::Board:!Heard ? Phase::Ride:!Entered ? Phase::Entry:
            Pick ? Phase::Answer:Printed ? Phase::Proof:Missed ? Phase::Miss:Phase::Sweep);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Board:case Phase::Ride:case Phase::Proof:return 3;
        case Phase::Entry:return 4;
        case Phase::Miss:return 1;
        case Phase::Answer:return 5;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        switch (Now)
        {
        case Phase::Board:return Sheet[I ? 3+I:Memory];
        case Phase::Ride:return Sheet[I ? 8+I:5+Code];
        case Phase::Entry:return Sheet[11+I];
        case Phase::Miss:return T+1.e-6>=Seconds ? Quiet:Sheet[15];
        case Phase::Proof:return !I ? (Copy ? Punch:Paper):Sheet[I==2 ? 18:Copy ? 16:17];
        case Phase::Answer:
            if (Pick==1)
                return Sheet[!I ? (Copy ? 19:20):I<=2 ? 20+I:I==3 ? (Told ? 23:24):Rent ? 25:26];
            return Sheet[!I ? (Copy ? 27:28):I==4 ? (Told ? 32:33):28+I];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    void Stamp(bool Have)
    {
        Printed=true;Copy=Have;Assist=Auto && Have;Auto=false;Cut(Phase::Proof);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const bool WasLit=Window(),CanRetry=Now==Phase::Miss && T+1.e-6>=Seconds;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const bool Back=Tab && !E && !Digit,Ok=E && !Tab && !Digit;
        const int N=!E && !Tab ? Digit:0;
        switch (Now)
        {
        case Phase::Sweep:
            if (Back) Stamp(false);
            else if ((Auto && T+1.e-6>=Target()) || (!Auto && Ok && (Window() || WasLit))) Stamp(true);
            else if ((!Auto && Ok) || T+1.e-6>=3.) {Missed=true;Cut(Phase::Miss);}
            return;
        case Phase::Miss:
            T=std::min(T,Seconds);
            if (CanRetry)
            {
                if (Back) Stamp(false);
                else if (Ok || N==3) {Auto=N==3;Cut(Phase::Sweep);}
            }
            return;
        case Phase::Choose:
            if (N==1 || N==2) {Pick=N;Cut(Phase::Answer);}
            return;
        case Phase::Review:
            if (Back) {Pick=0;Cut(Phase::Choose);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Board:Aboard=true;Cut(Phase::Idle);break;
        case Phase::Ride:Heard=true;Cut(Phase::Idle);break;
        case Phase::Entry:Entered=true;Cut(Phase::Sweep);break;
        case Phase::Proof:Cut(Phase::Choose);break;
        case Phase::Answer:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
