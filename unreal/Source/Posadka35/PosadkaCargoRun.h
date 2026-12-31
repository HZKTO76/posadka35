// №72 «Чемодан на двоих». Утюг входит через проходную «Сосен» после №71.
#pragma once
#include "PosadkaCargoCues.h"
#include "PosadkaRelayGuide.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaCargo
{
using PosadkaChapters::Reading;
using PosadkaRelay::Venue;
using PosadkaRelay::Guide;
using PosadkaRelay::Route;
using PosadkaRelay::Radius;
using PosadkaRelay::Distance;
enum class Phase {Idle,Entry,Choose,Close,Locks,Latch,Alarm,Standby,Call,After,Review};

struct Order
{
    bool Entered=false;
    int Strap=0,Mask=0;
    bool Armed=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Entered;}
    bool Valid(const Reading& B) const
    {
        return B.Page==72 && Entered && Strap>=0 && Strap<=2 && Mask>=0 && Mask<=3 &&
            (!Mask || Strap) && (!Armed || Mask==3) && Pick>=0 && Pick<=2 && (!Pick || Armed);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("C72/1")+char('0'+Strap)+char('0'+Mask)+char('0'+Armed)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("C72/"))
        {
            Reading R;
            if (S.size()<=10 || S[9]!='/' || S[4]!='1' || S[5]<'0' || S[5]>'2' ||
                S[6]<'0' || S[6]>'3' || S[7]<'0' || S[7]>'1' || S[8]<'0' || S[8]>'2' ||
                !R.Decode(S.substr(10))) return false;
            Next={true,S[5]-'0',S[6]-'0',S[7]=='1',S[8]-'0'};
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
    int Side=0;
    bool CarryClick=false; // Успел на первом кадре до вывода лампы.
    bool Stub=false,Tuned=false,Tape=false,City=false,Warned=false;
    double T=0.,Clock=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    double Start() const {return PosadkaChapters::CallStart(Stub,Tuned);}
    bool Window() const {return Now==Phase::Call && PosadkaChapters::OnCue(T,Start());}
    Order Progress() const {return static_cast<const Order&>(*this);}
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=72) return;
        Stub=B.FlightStub;Tuned=B.RadioMark;Tape=B.Choice[71]==2;City=B.First(70);Warned=B.First(69);
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Entered ? Phase::Entry:!Strap ? Phase::Choose:!Mask ? Phase::Close:Mask!=3 ?
            Phase::Locks:!Armed ? Phase::Alarm:!Pick ? Phase::Standby:Phase::After);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 4;
        case Phase::Close:case Phase::Alarm:return 3;
        case Phase::After:return 6;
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
            if (I<2) return Sheet[2*I+int(Tape)];
            if (I==2) return Sheet[Warned ? 22:4];
            return Sheet[5];
        case Phase::Close:return !I ? Lid:Sheet[I==1 ? 5+Strap:8];
        case Phase::Alarm:return Sheet[I==0 ? 9:I==1 ? (City ? 11:10):12];
        case Phase::After:
            if (I==0) return Sheet[Pick==2 ? 14:Stub ? 23:Tuned ? 24:13];
            if (I==1) return ShotNoise;
            if (I==2) return Sheet[Pick==2 ? 17:Strap==1 ? 15:16];
            if (I<5) return Sheet[15+I];
            return Sheet[City ? 20:21];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    bool HasSound() const {return Parts() || Now==Phase::Latch || Now==Phase::Call;}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const bool Lit=Window(),Act=E && !Tab && !Digit;
        const int N=E || Tab || (Digit!=1 && Digit!=2) ? 0:Digit;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        switch (Now)
        {
        case Phase::Choose:
            if (N) {Strap=N;Cut(Phase::Close);}
            return;
        case Phase::Locks:
            if (N && !(Mask&N)) {Side=N;Cut(Phase::Latch);}
            return;
        case Phase::Latch:
            if (T+1.e-6>=1.2)
            {
                Mask|=Side;Side=0;Cut(Mask==3 ? Phase::Alarm:Phase::Locks);
            }
            return;
        case Phase::Standby:
            if (Act) {CarryClick=false;Cut(Phase::Call);}
            return;
        case Phase::Call:
            // То же окно и тот же последний видимый кадр, что в читке.
            if (Act && (Lit || Window())) {Pick=1;CarryClick=!Lit;}
            else if (T>=PosadkaChapters::CueEnd-1.e-6) Pick=2;
            if (Pick) Cut(Phase::After);
            return;
        case Phase::Review:
            if (Tab && !E && !Digit) {Pick=0;Cut(Phase::Standby);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Entered=true;Cut(Phase::Choose);break;
        case Phase::Close:Cut(Phase::Locks);break;
        case Phase::Alarm:Armed=true;Cut(Phase::Standby);break;
        case Phase::After:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
