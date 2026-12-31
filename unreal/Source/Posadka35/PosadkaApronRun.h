// №73 «Музыку выключи». Царёв на перроне «Сосен».
#pragma once
#include "PosadkaApronCues.h"
#include "PosadkaRelayGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaApron
{
using PosadkaChapters::Reading;
using PosadkaRelay::Venue;
using PosadkaRelay::Radius;
using PosadkaRelay::Distance;
using PosadkaRelay::Guide;
using PosadkaRelay::Route;
enum class Phase {Idle,Entry,Standby,Signal,Cut,Guide,Turn,Call,Choose,After,Review};
inline constexpr double LightOn=.8,LightOff=1.85;

struct Order
{
    bool Entered=false;
    int Mute=0; // 1 услышал последние слова, 2 опоздал
    bool Guided=false,Heard=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==73 && Entered && Mute>=0 && Mute<=2 && (!Guided || Mute) &&
            (!Heard || Guided) && Pick>=0 && Pick<=B.OptionsNow().Count() && (!Pick || Heard);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("A73/1")+char('0'+Mute)+char('0'+Guided)+char('0'+Heard)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("A73/"))
        {
            Reading R;
            if (S.size()<=10 || S[9]!='/' || S[4]!='1' || S[5]<'0' || S[5]>'2' ||
                S[6]<'0' || S[6]>'1' || S[7]<'0' || S[7]>'1' || S[8]<'0' || S[8]>'2' ||
                !R.Decode(S.substr(10))) return false;
            Next={true,S[5]-'0',S[6]=='1',S[7]=='1',S[8]-'0'};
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
    int Side=0,Notice=0;
    bool City=false,Mechanic=false,Tape=false,Warned=false,WasWrong=false;
    double T=0.,Clock=0.;
    double RunoutSeconds=0.; // Только при живом переходе от музыки к нажатию кнопки.
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    int Exit() const {return Mechanic ? 1:2;}
    bool Right() const {return Side==Exit();}
    bool Convoy() const {return !City && Notice!=0;}
    bool Window() const {return Now==Phase::Signal && T>=LightOn-1.e-6 && T<LightOff-1.e-6;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=73) return;
        City=B.First(70);Mechanic=B.First(72);Tape=B.Choice[71]==2;Warned=B.First(69);
        Notice=B.ShowNotice;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Guided) Side=Exit();
        Cut(!Entered ? Phase::Entry:!Mute ? Phase::Standby:!Guided ? Phase::Cut:
            !Heard ? Phase::Call:!Pick ? Phase::Choose:Phase::After);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Cut:return 3;
        case Phase::Call:return 4;
        case Phase::After:return 5;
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
            return Sheet[I==0 ? (Warned ? 23:0):I==1 ? (Mechanic ? 1:2):3];
        case Phase::Cut:
            return I==0 ? StopMusic:Sheet[I==1 ? (Mute==1 ? 4:5):(Mechanic ? 6:7)];
        case Phase::Call:
            return I==1 ? Gunfire:Sheet[I==0 ? (City ? 8:9):8+I];
        case Phase::After:
            if (I==0) return Sheet[Pick==2 ? (Notice==1 ? 14:15):(City ? 12:13)];
            if (I==1) return Sheet[Pick==2 ? 18:City ? 16:17];
            if (I==2) return Sheet[Mute==1 ? 19:20];
            if (I==3) return WindCue;
            return Sheet[Tape ? 22:21];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Parts() || Now==Phase::Turn || Now==Phase::Signal;}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const bool Lit=Window(),Act=E && !Tab && !Digit;
        const int N=E || Tab || (Digit!=1 && Digit!=2) ? 0:Digit;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        switch (Now)
        {
        case Phase::Standby:
            if (Act) Cut(Phase::Signal);
            return;
        case Phase::Signal:
            if (Act && (Lit || Window())) Mute=1;
            else if (T>=Seconds-1.e-6) Mute=2;
            if (Mute)
            {
                if (Mute==1) RunoutSeconds=T;
                Cut(Phase::Cut);
            }
            return;
        case Phase::Guide:
            if (N && Side!=N) {WasWrong=Side!=0;Side=N;Cut(Phase::Turn);}
            return;
        case Phase::Turn:
            if (T>=1.2-1.e-6)
            {
                Guided=Right();
                Cut(Guided ? Phase::Call:Phase::Guide);
            }
            return;
        case Phase::Choose:
            if (N==1 || (N==2 && Convoy()) || (Act && !Convoy()))
            {
                Pick=Act ? 1:N;
                Cut(Phase::After);
            }
            return;
        case Phase::Review:
            if (Tab && !E && !Digit) {Pick=0;Cut(Phase::Choose);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Standby);break;
        case Phase::Cut:Cut(Phase::Guide);break;
        case Phase::Call:Heard=true;Cut(Phase::Choose);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
