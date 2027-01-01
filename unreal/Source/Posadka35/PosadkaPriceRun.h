// №84. Царёв решает, что делать с Батей. Одно нажатие E открывает связь с причалом.
#pragma once
#include "PosadkaPriceCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace PosadkaPrice
{
using PosadkaChapters::Reading;
struct Order
{
    bool Chosen=false,Heard=false,Matched=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Chosen;}
    bool Valid(const Reading& B) const
    {
        return B.Page==84 && Chosen && Pick>=0 && Pick<=B.OptionsNow().Count() &&
               (!Heard || Pick) && (!Matched || Heard);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("PR84/")+char('0'+Pick)+char('0'+Heard)+char('0'+Matched)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("PR84/"))
        {
            Reading R;
            if (S.size()<=9 || S[8]!='/' || S[5]<'0' || S[5]>'2' ||
                S[6]<'0' || S[6]>'1' || S[7]<'0' || S[7]>'1' || !R.Decode(S.substr(9))) return false;
            Next={true,S[6]=='1',S[7]=='1',S[5]-'0'};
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
    bool Repeated=false;
    int Signal=0;
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    static constexpr double First=3.25,Last=4.10;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const {return Now==Phase::Source ? 4:Now==Phase::After ? 6:Now==Phase::Entry ? 6:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Signal,Pick,Matched);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    Order Progress() const {return {Chosen,Heard,Heard && Matched,Pick};}
    bool Live() const {return Matched && ((Now==Phase::Listen && T>=Hit+.12) || (Now==Phase::After && T<15.));}
    bool Window() const {return Now==Phase::Listen && !Matched && T+1.e-6>=First && T+1.e-6<Last;}
    void Cut(Phase P)
    {
        Now=P;T=Early=0.;Hit=-1.;Repeated=false;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=84) return;
        Signal=B.WharfSignal;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Chosen ? Phase::Entry:!Pick ? Phase::Choice:Heard ? Phase::After:Phase::Source);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(6.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        if (Now==Phase::Listen && !Matched)
        {
            if (E && !Digit && !Tab)
            {
                if (Window()) {Matched=true;Hit=T;Early=0.;}
                else if (T<First) Early=.48;
            }
            // Если кадр съел большую часть интервала, возвращаем игроку возможность ответить на вызов.
            if (!Matched && !Repeated && std::min(Last,T+Step)-std::max(First,T)>(Last-First)*.5+1.e-6)
            {
                Repeated=true;T=Early=0.;return;
            }
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && Digit>0 && Digit<=2)
            {
                Pick=Digit;Heard=Matched=false;Cut(Phase::Source);
            }
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E) {Pick=0;Heard=Matched=false;Cut(Phase::Choice);}
            return;
        }
        if (T+1.e-6<(Now==Phase::Listen ? ListenSeconds:Seconds*Parts())) return;
        switch (Now)
        {
        case Phase::Entry:Chosen=true;Cut(Phase::Choice);break;
        case Phase::Source:Cut(Phase::Listen);break;
        case Phase::Listen:Heard=true;Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
