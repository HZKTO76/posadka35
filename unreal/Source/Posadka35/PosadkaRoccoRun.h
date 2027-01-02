// №87. Утюг и Рокко. Удар салюта мешает псу расслышать команду.
#pragma once
#include "PosadkaRoccoCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string_view>

namespace PosadkaRocco
{
using PosadkaChapters::Reading;
struct Order
{
    Phase Now=Phase::Idle;
    int Pick=0;
    bool Matched=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=87 || !Active() || Now>Phase::Review || (Matched && Now<Phase::After)) return false;
        return Now<Phase::Source ? Pick==0 : Pick>=1 && Pick<=B.OptionsNow().Count();
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        // Семь байт сверх 121. При попадании сохраняем строчную букву этапа.
        return std::string("K87/")+char((Matched ? 'a':'A')+int(Now)-1)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("K87/"))
        {
            Reading R;
            if (S.size()<=7 || S[6]!='/' || S[5]<'0' || S[5]>'3' || !R.Decode(S.substr(7))) return false;
            const bool Won=S[4]>='a';
            const int Stage=S[4]-(Won ? 'a':'A')+1;
            if (Stage<1 || Stage>int(Phase::Review)) return false;
            Next={Phase(Stage),S[5]-'0',Won};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;return true;
    }
};
struct Take : Order
{
    int Signal=0;
    // Положение в предыдущем дубле, только для короткого сведения поз.
    double RetryAt=-1.,RetryHit=-1.;
    bool Repeated=false,Retried=false,Missed=false;
    double T=0.,Clock=0.,Hit=-1.,Second=-1.,Early=0.;
    bool Waiting() const {return Now==Phase::Choice || Ready();}
    static constexpr int WashSeconds=6;
    int WashCycle() const {return Waiting() ? int(std::fmod(T,600.)/WashSeconds):0;}
    int Parts() const {return Now==Phase::Source ? 3:Now==Phase::After || Now==Phase::Entry ? 4:0;}
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const {return Cue(Now,I,Signal,Pick,Matched);}
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Active();}
    bool Pair() const {return Pick==3;}
    bool Again() const {return Pair() && Hit>=0.;}
    double First() const {return Again() ? 3.30:2.20;}
    double Last() const {return Again() ? 4.10:3.;}
    bool Window() const {return Now==Phase::Listen && !Matched && !Missed && T+1.e-6>=First() && T+1.e-6<Last();}
    bool Failed() const {return Now==Phase::Listen && !Matched && (Missed || T+1.e-6>=Last());}
    int Result() const {return Matched ? Pick:2;}
    Order Progress() const {return {Now,Pick,Now>=Phase::After && Matched};}
    void Restart(bool Blend=false)
    {
        RetryAt=Blend ? T:-1.;
        RetryHit=Blend ? Hit:-1.;
        T=Early=0.;Hit=Second=-1.;Missed=Matched=false;
    }
    void Cut(Phase P)
    {
        Now=P;T=Early=0.;Repeated=Retried=false;
        if (P<=Phase::Listen) Restart();
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=87) return;
        Signal=B.Choice[86]+4*int(B.RoofSignal);
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        else Cut(Phase::Entry);
    }
    // Пока доигрывает очередь речи, сохраняем дыхание, уши и поворот головы.
    void Playout(float Dt,float SpeechStep,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.f) return;
        Clock+=double(Dt)-SpeechStep;
        Advance(SpeechStep,Digit,E,Tab);
    }
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(4.*Seconds,Dt);
        Early=std::max(0.,Early-Step);
        Clock+=Step;
        if (Now==Phase::Listen && !Matched)
        {
            if (Tab && !Digit && !E && Failed() && !Retried)
            {
                Retried=true;Restart(true);return;
            }
            if (E && !Digit && !Tab && !Failed())
            {
                if (Window())
                {
                    if (Again()) {Second=T;Matched=true;}
                    else {Hit=T;Matched=!Pair();}
                }
                else if (T+1.e-6>=First()-.35) Missed=true;
                else Early=.46;
            }
            // Потеряли из-за зависания больше половины любого непойманного окна.
            if (!Matched && !Missed && !Repeated &&
                std::min(Last(),T+Step)-std::max(First(),T)>.400001)
            {
                Repeated=true;Restart(true);return;
            }
        }
        T+=Step;
        if (Now==Phase::Choice)
        {
            if (!Tab && !E && Digit>0 && Digit<=2+int(Signal>4)) {Pick=Digit;Cut(Phase::Source);}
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
        case Phase::Entry:Cut(Phase::Choice);break;
        case Phase::Source:Cut(Phase::Listen);break;
        case Phase::Listen:Cut(Phase::After);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
