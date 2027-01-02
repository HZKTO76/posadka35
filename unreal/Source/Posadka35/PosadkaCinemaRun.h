// №64. Две раздельные дорожки на диске из отеля.
#pragma once
#include "PosadkaCinemaCues.h"
#include "PosadkaChapters.h"
#include "PosadkaSpotRoad.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaCinema
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSpot::Road::DK;
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}
enum class Phase {Idle,Entry,Desk,Play,Found,Miss,Export,Review};

struct Order
{
    int Seen=0,Clean=0;
    bool Friend=false;
    int Pick=0,Missed=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen || Pick || Missed;}
    bool Valid(const Reading& B) const
    {
        return B.Page==64 && Active() && Seen>=0 && Seen<=3 && Clean>=0 && Clean<=3 &&
            Missed>=0 && Missed<=3 && !(Clean&~Seen) && !(Missed&Seen) &&
            (!Pick || (Seen==3 && Pick>=1 && Pick<=(Clean==3 ? 3:2)));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("C64/")+char('0'+Seen)+char('0'+Clean)+char('0'+Friend)+
            char('0'+Pick)+char('0'+Missed)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("C64/"))
        {
            Reading R;
            if (S.size()<11 || S[9]!='/' || S.substr(4,5).find_first_not_of("0123")!=S.npos ||
                S[6]>'1' || !R.Decode(S.substr(10))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]=='1',S[7]-'0',S[8]-'0'};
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
    double T=0.,Clock=0.,Lock=-1.;
    int Sale=1;
    bool Shared=false,Hit=false,Assist=false,Pressed=false,ReceiptNote=false;
    static constexpr double Margin=.22;
    double Beat() const {return Friend ? 3.6:1.2;}
    int Bit() const {return Friend ? 2:1;}
    bool Window() const {return Now==Phase::Play && !Pressed && std::abs(T-Beat())<=Margin+1.e-6;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved,bool Utug=false)
    {
        *this={};
        if (B.Page!=64) return;
        Sale=B.Choice[63];Shared=B.SharedMic || B.Extra(63);
        Friend=Utug;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Export:Seen || Missed ? Phase::Desk:Phase::Entry);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:case Phase::Export:return 3;
        case Phase::Play:case Phase::Found:return 2;
        case Phase::Miss:return 1;
        default:return 0;
        }
    }
    int Part() const {return std::clamp(int((T+1.e-6)/Seconds),0,std::max(0,Parts()-1));}
    Word Say(int I) const
    {
        constexpr Word None{Voice::None,"","",true};
        if (I<0 || I>=Parts()) return None;
        switch (Now)
        {
        case Phase::Entry:return Sheet[I ? 4+I:Sale==3 ? 4:int(Shared)*2+int(Sale==2)];
        case Phase::Play:return I==1 && (Friend ? bool(Seen&1):Hit) ? Sheet[7]:None;
        case Phase::Found:
            if (Friend) return Sheet[I ? 13:Seen&1 ? 12:11];
            return Sheet[I ? 10:Seen&2 ? 9:8];
        case Phase::Miss:return Sheet[Friend ? 15:14];
        case Phase::Export:return Sheet[16+(Pick-1)*3+I];
        default:return None;
        }
    }
    bool Audible() const
    {
        if (Now==Phase::Play && T+1.e-6>=Seconds+1.50) return false;
        return T+1.e-6<Seconds*Parts() && Say(Part()).Actor!=Voice::None;
    }
    Word Say() const {return Say(Audible() ? Part():-1);}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        if (Ready())
        {
            if (Tab && !Digit && !E) {Pick=0;Cut(Phase::Desk);}
            return;
        }
        if (Now==Phase::Desk)
        {
            if (int(E)+int(Tab)+int(Digit!=0)!=1) return;
            if (Tab) {Friend=!Friend;return;}
            if (E || (Digit==1 && (Missed&Bit())))
            {
                Assist=!E;Hit=Pressed=false;Lock=-1.;
                Cut(Phase::Play);
            }
            else if (Seen==3 && Digit>=1 && Digit<=(Clean==3 ? 3:2))
            {
                Pick=Digit;Cut(Phase::Export);
            }
            return;
        }
        // Окно относится к уже показанному положению курсора.
        // Lock задаёт начало звука на новом кадре после чтения кнопки.
        const bool Lit=Window();
        T=std::min(T+Step,Parts()*Seconds);
        if (Now==Phase::Play && !Pressed)
        {
            if (Assist && T+1.e-6>=Beat()) {Pressed=Hit=true;Lock=Beat();}
            else if (!Assist && (E || Tab))
            {
                Hit=E && !Tab && !Digit && Lit;
                Pressed=true;
                if (Hit) Lock=T;
            }
        }
        if (T+1.e-6<Parts()*Seconds) return;
        switch (Now)
        {
        case Phase::Entry:case Phase::Miss:case Phase::Found:Cut(Phase::Desk);break;
        case Phase::Play:
            ReceiptNote=!Hit && Friend && Seen==1 && !(Missed&2);
            if (Hit)
            {
                Seen|=Bit();Missed&=~Bit();
                if (!Assist) Clean|=Bit();
            }
            else if (!(Seen&Bit())) Missed|=Bit();
            Cut(Hit ? Phase::Found:Phase::Miss);
            break;
        case Phase::Export:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
