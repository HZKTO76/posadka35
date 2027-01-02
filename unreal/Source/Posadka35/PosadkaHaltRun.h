// №79. Врач с дороги, два человека поднимают Антона с пола у койки.
#pragma once
#include "PosadkaHaltCues.h"
#include "PosadkaHaltSteps.h"
#include "PosadkaHaltCall.h"
#include "PosadkaHaltRoad.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaHalt
{
using PosadkaChapters::Reading;
inline constexpr double CallDistance=75.;
struct Order
{
    bool Called=false,Done=false,Caught=false;
    int Pick=0;
    bool Partner=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Called || Done;}
    bool Valid(const Reading& B) const
    {
        return Active() && B.Page==79 && Pick>=0 && Pick<=B.OptionsNow().Count() &&
               (Called==(Pick==3)) && (Done || !Caught);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("HT79/")+char('0'+Pick)+char('0'+Done)+char('0'+Caught)+char('0'+Partner)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("HT79/"))
        {
            Reading R;
            if (S.size()<=10 || S[9]!='/' || S[8]<'0' || S[8]>'1' || S[5]<'0' || S[5]>'3' || S[6]<'0' || S[6]>'1' ||
                S[7]<'0' || S[7]>'1' || !R.Decode(S.substr(10))) return false;
            Next={S[5]=='3',S[6]=='1',S[7]=='1',S[5]-'0',S[8]=='1'};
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
    SpeakerCall Speaker;
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Hit=-1.,Early=0.;
    bool Repeated=false;
    // При пересмотре решения поза возвращается из финальной паузы.
    // Часы сцены продолжают идти и при немедленном выборе нового ответа.
    double ReturnAt=-2.;
    static constexpr double FirstGap=1.,LastGap=1.7;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    double Pause() const {return ListenSeconds+(Pick==1 ? Exit::ExtraMs*.001:0.);}
    bool Ready() const {return Now==Phase::Review;}
    bool Window() const {return Now==Phase::Lift && !Caught && T+1.e-6>=FirstGap && T+1.e-6<LastGap;}
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Source:return 3;
        case Phase::After:return 4;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Called,Caught,Pick);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    // Выход продолжается через смену субтитров без перезапуска шагов.
    bool WalkQueue() const {return Pick==1 && Now==Phase::Source;}
    Order Progress() const {return {Called,Done,Done && Caught,Pick,Partner};}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=79) return;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Done ? Phase::Entry:!Pick ? Phase::Choice:Phase::Source);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(4.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        if (Now==Phase::Lift)
        {
            if (E && !Tab && !Digit && !Caught)
            {
                if (Window()) {Caught=true;Hit=T;Early=0.;}
                else if (T<FirstGap) Early=.42;
            }
            const double Lost=std::min(LastGap,T+Step)-std::max(FirstGap,T);
            if (!Caught && !Repeated && Lost>(LastGap-FirstGap)*.5+1.e-6)
            {
                Repeated=true;T=Early=0.;return;
            }
        }
        Clock+=Step;T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && (Digit==1 || Digit==2))
            {
                Pick=Digit;Cut(Phase::Source);
            }
            return;
        }
        if (Ready())
        {
            if (Tab && !Digit && !E && !Called) {ReturnAt=Clock;Pick=0;Cut(Phase::Choice);}
            return;
        }
        if (T+1.e-6<(Now==Phase::Lift ? LiftSeconds:Now==Phase::Listen ? Pause():Seconds*Parts())) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Lift);break;
        case Phase::Lift:Done=true;Cut(Called ? Phase::Source:Phase::Choice);break;
        case Phase::Source:
        {
            const double Over=WalkQueue() ? std::max(0.,T-Seconds*Parts()):0.;
            Cut(Phase::Listen);
            T=Over;
            break;
        }
        case Phase::Listen:Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
