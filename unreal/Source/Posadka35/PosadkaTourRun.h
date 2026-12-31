// №62 «Тур за один день». Утюг проверяет бумаги на завтраке в «Севере».
#pragma once
#include "PosadkaTourCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaTour
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Desk,Poster,Ledger,Phone,Match,Wrong,Reveal,Decide,Warn,Quiet,Joint,Stamp,Torn,Lost,Review};
struct Order
{
    int Seen=0,Pick=0,Slip=0;
    bool Found=false;
    bool Active() const {return Seen!=0;}
    bool operator==(const Order&) const=default;
    bool Enough() const {return (Seen&3)==3;}
    bool JointProof() const {return Seen==7;}
    bool Valid(const Reading& B) const
    {
        return B.Page==62 && Seen>0 && Seen<8 && (!(Seen&4) || B.FullReel) &&
            (!Found || Enough()) && Pick>=0 && Pick<=3 && (!Pick || Found) &&
            (Pick!=3 || JointProof()) && Slip>=0 && Slip<=2 && (!Slip || Pick);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("T62/")+char('0'+Seen)+char('0'+Found)+char('0'+Pick)+char('0'+Slip)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("T62/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || (S[5]!='0' && S[5]!='1') || !R.Decode(S.substr(9))) return false;
            Next={S[4]-'0',S[6]-'0',S[7]-'0',S[5]=='1'};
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
    double T=0.,Clock=0.;
    bool Reel=false,Yard=false,Knock=false,Pressed=false,Hit=false;
    // Пометка Утюга относится только к первой попытке, в журнал не попадает.
    bool Scribble=false,AlreadyJoked=false;
    static constexpr double Beat=.9,Window=.18,End=1.4;
    bool Active() const {return Now!=Phase::Idle;}
    bool OnBeat() const {return Now==Phase::Stamp && std::abs(T-Beat)<=Window+1.e-6;}
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Reveal:case Phase::Warn:case Phase::Quiet:case Phase::Joint:return 3;
        case Phase::Poster:case Phase::Ledger:case Phase::Phone:case Phase::Torn:case Phase::Review:return 2;
        case Phase::Wrong:case Phase::Lost:return 1;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    bool Audible() const {return Parts()>0 && T+1.e-6<Parts()*Seconds;}
    bool Ready() const {return Now==Phase::Review && !Audible();}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;Pressed=Hit=Scribble=false;}
    Phase Answer() const {return Pick==1 ? Phase::Warn:Pick==2 ? Phase::Quiet:Phase::Joint;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=62) return;
        Reel=B.FullReel;Yard=B.First(61);Knock=B.SuiteKnock;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Slip ? (Slip==1 ? Phase::Torn:Phase::Lost):Pick ? Answer():
            Found ? Phase::Decide:Seen ? Phase::Desk:Phase::Entry);
    }
    Word Say(int I) const
    {
        if (I<0 || I>=Parts()) return {Voice::None,"",""};
        switch (Now)
        {
        case Phase::Entry:return Sheet[I==2 ? 3:I==1 && !Yard ? 2:I];
        case Phase::Poster:return Sheet[4+I];
        case Phase::Ledger:return Sheet[6+I];
        case Phase::Phone:return Sheet[I ? 10:Yard ? 8:9];
        case Phase::Wrong:return Sheet[11];
        case Phase::Reveal:return Sheet[12+I];
        case Phase::Warn:return Sheet[15+I];
        case Phase::Quiet:return Sheet[18+I];
        case Phase::Joint:return Sheet[21+I];
        case Phase::Torn:return Sheet[I==0 ? 24:Pick==2 ? 26:25];
        case Phase::Lost:return Sheet[27];
        case Phase::Review:
            if (Pick==3) return Sheet[I==0 ? 32:Knock ? 33:34];
            return Sheet[(Pick==2 ? 30:28)+I];
        default:return {Voice::None,"",""};
        }
    }
    Word Say() const {return Say(Audible() ? Part():-1);}
    void Advance(double Dt,int Number,bool E,bool BackToClues=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        if (Now==Phase::Desk)
        {
            if (E && Enough()) Cut(Found ? Phase::Decide:Phase::Match);
            else if (Number==1) Cut(Phase::Poster);
            else if (Number==2) Cut(Phase::Ledger);
            else if (Number==3 && Reel) Cut(Phase::Phone);
            return;
        }
        if (Now==Phase::Match)
        {
            if (BackToClues) Cut(Phase::Desk);
            else if (Number>0 && Number<=3)
            {
                Cut(Number==2 ? Phase::Reveal:Phase::Wrong);
                Scribble=Number==1 && !AlreadyJoked;
                AlreadyJoked=true;
            }
            return;
        }
        if (Now==Phase::Decide)
        {
            if (BackToClues) Cut(Phase::Desk);
            else if (Number==1 || Number==2 || (Number==3 && JointProof()))
            {
                Pick=Number;Cut(Answer());
            }
            return;
        }
        if (Now==Phase::Stamp)
        {
            // Ввод может прийти после последнего показанного зелёного кадра.
            const bool WasLit=OnBeat();
            T=std::min(T+Step,End);
            if (E && !Pressed) {Pressed=true;Hit=WasLit || OnBeat();}
            // До конца хода пресса результат обратим только выходом из сцены.
            if (T+1.e-6>=End) {Slip=Hit ? 1:2;Cut(Hit ? Phase::Torn:Phase::Lost);}
            return;
        }
        if (Ready())
        {
            if (BackToClues) {Pick=Slip=0;Cut(Phase::Decide);}
            else if (Number==1) {Slip=0;Cut(Answer());}
            return;
        }
        T=std::min(T+Step,Parts()*Seconds);
        if (Audible()) return;
        switch (Now)
        {
        case Phase::Entry:case Phase::Wrong:Cut(Phase::Desk);break;
        case Phase::Poster:Seen|=1;Cut(Phase::Desk);break;
        case Phase::Ledger:Seen|=2;Cut(Phase::Desk);break;
        case Phase::Phone:Seen|=4;Cut(Phase::Desk);break;
        case Phase::Reveal:Found=true;Cut(Phase::Decide);break;
        case Phase::Warn:case Phase::Quiet:case Phase::Joint:Cut(Phase::Stamp);break;
        case Phase::Torn:case Phase::Lost:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
