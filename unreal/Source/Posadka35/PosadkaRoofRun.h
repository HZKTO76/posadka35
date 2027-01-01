// №86. Ключи у двоих, ветер должен заглушить защёлку.
#pragma once
#include "PosadkaRoofCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace PosadkaRoof
{
using PosadkaChapters::Reading;
struct Order
{
    bool Started=false,Partner=false,Chosen=false,Heard=false,Matched=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Started;}
    bool Valid(const Reading& B) const
    {
        return B.Page==86 && Started && Pick>=0 && Pick<=B.OptionsNow().Count() &&
               (!Heard || Chosen) && (!Matched || Heard) && (!Pick || Heard);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        // Перед №86 осталось восемь байт. A..P кодируют четыре флага без удлинения старого файла.
        const int Mask=int(Partner)+2*int(Chosen)+4*int(Heard)+8*int(Matched);
        return std::string("RF86/")+char('A'+Mask)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("RF86/"))
        {
            Reading R;
            if (S.size()<=8 || S[7]!='/' || S[5]<'A' || S[5]>'P' ||
                S[6]<'0' || S[6]>'3' || !R.Decode(S.substr(8))) return false;
            const int Mask=S[5]-'A';
            Next={true,bool(Mask&1),bool(Mask&2),bool(Mask&4),bool(Mask&8),S[6]-'0'};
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
    bool Repeated=false,Retried=false;
    int Signal=0;
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    static constexpr double Arm=2.8,Release=4.20;
    static constexpr double First(){return 3.30;}
    static constexpr double Last(){return 4.10;}
    bool CanRetry() const {return Now==Phase::Listen && !Matched && !Retried && (Hit>=0. || T+1.e-6>=Last());}
    double Wind() const
    {
        if (Now!=Phase::Listen) return .05+.04*std::sin(Clock*2.);
        const auto Ease=[](double A){A=std::clamp(A,0.,1.);return A*A*(3.-2.*A);};
        return .05+.04*std::sin(Clock*2.)+.91*Ease((T-2.45)/.85)*Ease((4.84-T)/.74);
    }
    double RibbonAngle() const {return -28.+33.*Wind();}
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const {return Now==Phase::Source ? 5:Now==Phase::After ? 4:Now==Phase::Entry ? 6:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Signal,Pick,Matched);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    Order Progress() const {return {Started,Partner,Chosen,Heard,Heard && Matched,Pick};}
    bool Window() const {return Now==Phase::Listen && Hit<0. && T+1.e-6>=First() && T+1.e-6<Last();}
    void Cut(Phase P)
    {
        Now=P;T=Early=0.;Hit=-1.;Repeated=Retried=false;
    }
    void Begin(const Reading& B,const Order& O,bool Friend=false)
    {
        *this={};
        if (B.Page!=86) return;
        Started=true;Partner=Friend;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Signal=int(B.GraceTape)+2*int(Partner);
        Cut(!Chosen ? Phase::Entry:!Heard ? Phase::Listen:!Pick ? Phase::After:Phase::Source);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(6.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        if (Now==Phase::Listen && !Matched)
        {
            if (Tab && !Digit && !E && CanRetry())
            {
                Retried=true;T=Early=0.;Hit=-1.;return;
            }
            if (E && !Digit && !Tab && Hit<0.)
            {
                if (T+1.e-6>=Arm && T+1.e-6<Release) {Matched=Window();Hit=T;Early=0.;}
                else if (T<Arm) Early=.48;
            }
            if (Hit<0. && !Repeated && std::min(Last(),T+Step)-std::max(First(),T)>.4+1.e-6)
            {
                Repeated=true;T=Early=0.;return;
            }
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && Digit>0 && Digit<=2+(Signal&1)) {Pick=Digit;Cut(Phase::Source);}
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E) {Pick=0;Cut(Phase::Choice);}
            return;
        }
        if (T+1.e-6<(Now==Phase::Listen ? ListenSeconds:Seconds*Parts())) return;
        switch (Now)
        {
        case Phase::Entry:Chosen=true;Cut(Phase::Listen);break;
        case Phase::Listen:Heard=true;Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Choice);break;
        case Phase::Source:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
