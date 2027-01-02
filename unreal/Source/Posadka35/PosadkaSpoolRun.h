// №78. Утюг выбирает источник, ставит метку в просвете между составами.
#pragma once
#include "PosadkaSpoolCues.h"
#include "PosadkaSpoolRoad.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaSpool
{
using PosadkaChapters::Reading;
struct Order
{
    bool Entered=false,Done=false,Caught=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return Entered && B.Page==78 && Pick>=0 && Pick<=B.OptionsNow().Count() &&
               (!Done || Pick) && (!Caught || Done);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("SP78/")+char('0'+Pick)+char('0'+Done)+char('0'+Caught)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("SP78/"))
        {
            Reading R;
            if (S.size()<=9 || S[8]!='/' || S[5]<'0' || S[5]>'3' || S[6]<'0' || S[6]>'1' ||
                S[7]<'0' || S[7]>'1' || !R.Decode(S.substr(9))) return false;
            Next={true,S[6]=='1',S[7]=='1',S[5]-'0'};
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
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    bool Recorded=false,Engineer=false,Repeated=false;
    static constexpr double FirstGap=1.5,LastGap=2.2,ListenSeconds=4.;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Window() const {return Now==Phase::Listen && !Caught && T+1.e-6>=FirstGap && T+1.e-6<LastGap;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 3;
        case Phase::Source:return 2;
        case Phase::After:return 5;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Recorded,Caught,Pick);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    Order Progress() const {return {Entered,Done,Done && Caught,Pick};}
    // Угол в момент решения. Войти в меню и сразу нажать цифру можно
    // до того, как друзья успеют перевести взгляд с собеседника на деку.
    static constexpr float LookTime=.72f;
    float ChoiceFrom=.94f,SourceFrom=.23f,LookRate=0.f;
    float ChoiceDown() const
    {
        const float U=std::clamp(float(T)/LookTime,0.f,1.f);
        return ChoiceFrom+(.94f-ChoiceFrom)*U*U*(3.f-2.f*U);
    }
    void Cut(Phase P)
    {
        if (P==Phase::Choice)
            ChoiceFrom=Now==Phase::Entry ? .33f:Now==Phase::Review ? .19f:.94f;
        if (P==Phase::Source && Now==Phase::Choice)
        {
            SourceFrom=ChoiceDown();
            const float U=std::clamp(float(T)/LookTime,0.f,1.f);
            LookRate=(.94f-ChoiceFrom)*6.f*U*(1.f-U)/LookTime;
        }
        Now=P;T=0.;
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=78) return;
        Recorded=B.First(77);Engineer=B.Extra(46);
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Entered ? Phase::Entry:!Pick ? Phase::Choice:Done ? Phase::After:Phase::Source);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(5.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        if (Now==Phase::Listen)
        {
            if (E && !Tab && !Digit && !Caught)
            {
                if (Window()) {Caught=true;Hit=T;Early=0.;}
                else if (T<FirstGap) Early=.48;
            }
            // Если зависание съело большую часть паузы, повторить звук и метку один раз.
            const double Lost=std::min(LastGap,T+Step)-std::max(FirstGap,T);
            if (!Caught && !Repeated && Lost>(LastGap-FirstGap)*.5+1.e-6)
            {
                Repeated=true;T=Early=0.;return;
            }
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && Digit>=1 && Digit<=(Engineer ? 3:2))
            {
                Pick=Digit;Cut(Phase::Source);
            }
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E)
            {
                Pick=0;Done=Caught=Repeated=false;Hit=-1.;Early=0.;Cut(Phase::Choice);
            }
            return;
        }
        if (T+1.e-6<(Now==Phase::Listen ? ListenSeconds:Seconds*Parts())) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Choice);break;
        case Phase::Source:Cut(Phase::Listen);break;
        case Phase::Listen:Done=true;Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
