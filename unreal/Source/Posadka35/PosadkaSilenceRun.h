// №76. Черновой микс на двух каналах. На диск уходит только завершённая работа.
#pragma once
#include "PosadkaSilenceCues.h"
#include "PosadkaChapters.h"
#include "PosadkaSilenceGuide.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaSilence
{
using PosadkaChapters::Reading;
struct Order
{
    bool Entered=false,Muted=false;
    int Pick=0;
    bool Marked=false,PrivateWords=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==76 && Entered && Pick>=0 && Pick<=B.OptionsNow().Count() && (!Pick || Muted) &&
               (!PrivateWords || (Pick==3 && B.BothTakes()));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string(Marked ? "S76/2":"S76/1")+char('0'+Muted)+(PrivateWords ? 'P':char('0'+Pick))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S76/"))
        {
            Reading R;
            if ((!S.starts_with("S76/1") && !S.starts_with("S76/2")) || S.size()<=8 || S[7]!='/' ||
                S[5]<'0' || S[5]>'1' || (S[6]!='P' && (S[6]<'0' || S[6]>'3')) || !R.Decode(S.substr(8))) return false;
            Next={true,S[5]=='1',S[6]=='P' ? 3:S[6]-'0',S[4]=='2',S[6]=='P'};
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
    bool Hurt=false,Towed=false,LastCall=false,Mechanic=false,Family=false;
    int Monitor=0,PreviousMonitor=0,Motor=1;
    double Fade=0.,Warning=0.,T=0.,Clock=0.;
    double Miss=0.;
    static constexpr int ThirdMs=1560;
    static constexpr double Hold=.90;
    static constexpr int WashSeconds=6;
    bool Active() const {return Now!=Phase::Idle;}
    bool MixWithFather() const {return Family && !PrivateWords;}
    bool Ready() const {return Now==Phase::Review;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=76) return;
        Hurt=!B.First(74);Towed=B.Choice[75]==2;LastCall=B.LastCall;
        Mechanic=B.First(72);Family=B.FamilyTake();
        Motor=Towed ? 2:1;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        if (Muted) {Monitor=Motor;Fade=1.;}
        Cut(!Entered ? Phase::Entry:!Muted ? Phase::Listen:Pick ? Phase::After:Phase::Choice);
    }
    int Parts() const
    {
        if (Now==Phase::After) return 4;
        return Now==Phase::Entry || Now==Phase::Quiet ? 3:0;
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return Quiet;
        return Cue(Now,I,Hurt,Towed,LastCall,Mechanic,MixWithFather(),Pick);
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool Waiting() const {return Now==Phase::Listen || Now==Phase::Choice || Ready();}
    int WashCycle() const {return Waiting() ? int(T/WashSeconds):0;}
    bool HasSound() const {return Parts()>0 || Waiting();}
    bool MarkWindow() const
    {
        if (Now!=Phase::Listen || !Monitor || Monitor==Motor || Marked) return false;
        const int Millis=int(std::fmod(T,double(WashSeconds))*1000.+1.e-5);
        return Millis>=ThirdMs && Millis<ThirdMs+370;
    }
    float Gain() const {return float(1.-.98*Fade*Fade*(3.-2.*Fade));}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(.1,Dt);
        // Ввод относится к индикатору последнего показанного кадра.
        const bool Third=Digit==3 && MarkWindow();
        T+=Step;Clock+=Step;
        Miss=Miss>Step+1.e-6 ? Miss-Step:0.;
        Warning=Warning>Step+1.e-6 ? Warning-Step:0.;
        switch (Now)
        {
        case Phase::Listen:
            if (Digit && !E && !Tab)
            {
                if (Digit==3 && Monitor && Monitor!=Motor && !Marked)
                {
                    Marked=Third;Miss=Third ? 0.:.82;Warning=0.;
                }
                if ((Digit==1 || Digit==2) && Digit!=Monitor)
                {
                    PreviousMonitor=Monitor;Monitor=Digit;
                    Fade=0.;Miss=0.;Warning=0.;T=0.;
                }
                return;
            }
            if (!E || Tab || Digit)
            {
                Fade=std::max(0.,Fade-2.*Step/Hold);
                return;
            }
            if (Monitor!=Motor)
            {
                if (Warning<=0.) Warning=1.2;
                return;
            }
            Fade=std::min(1.,Fade+Step/Hold);
            if (Fade>=1.-1.e-6)
            {
                Fade=1.;Muted=true;Cut(Phase::Quiet);
            }
            return;
        case Phase::Choice:
            // Развести личное сообщение и разрешение семьи на трек.
            // Цифра 3 при двух записях сохраняет прежний исход.
            if (E && !Tab && !Digit && Family && LastCall)
            {
                PrivateWords=true;Pick=3;Cut(Phase::After);
            }
            else if (!E && !Tab && Digit>=1 && Digit<=((Family || LastCall) ? 3:2))
            {
                Pick=Digit;Cut(Phase::After);
            }
            return;
        case Phase::Review:
            if (Tab && !E && !Digit) {PrivateWords=false;Pick=0;Cut(Phase::Choice);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Listen);break;
        case Phase::Quiet:Cut(Phase::Choice);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
