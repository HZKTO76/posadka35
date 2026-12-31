// №70 «Заявки до полуночи». Оба должны услышать заявку и заглянуть в кассу.
// Переключение героя подтверждает игровой режим только после смены пилота.
#pragma once
#include "PosadkaMidnightGuide.h"
#include "PosadkaMidnightCues.h"
#include "PosadkaChapters.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace PosadkaMidnight
{
using PosadkaChapters::Reading;
enum class Phase {Idle,Entry,Desk,Inspect,Switch,Debate,Choose,Count,Miss,Broadcast,Review};
struct Order
{
    int Seen=0,Item=1,Pick=0;
    bool Tsarev=false,Missed=false;
    int Sent=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen!=0;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=70 || Seen<1 || Seen>3 || Item<1 || Item>2 || !(Seen&Item)) return false;
        if (Tsarev && Seen!=3) return false;
        if (Pick<0 || Pick>2 || (Pick && !Tsarev)) return false;
        if ((Missed || Sent) && !Pick) return false;
        return Sent>=0 && Sent<=3 && (Sent!=2 || Missed);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("M70/")+char('0'+Seen)+char('0'+Item)+char('0'+Pick)+
            char('0'+Tsarev)+char('0'+Missed)+char('0'+Sent)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("M70/"))
        {
            Reading R;
            if (S.size()<=11 || S[10]!='/' || S.substr(4,6).find_first_not_of("0123")!=S.npos ||
                S[7]>'1' || S[8]>'1' || !R.Decode(S.substr(11))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]-'0',S[7]=='1',S[8]=='1',S[9]-'0'};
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
    int Club=1;
    bool Told=false,Warned=false,Stub=false,Auto=false;
    double T=0.,Clock=0.;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review;}
    bool CanRetry() const {return Now==Phase::Miss && T+1.e-6>=Seconds;}
    double Target() const {return 1.5;}
    bool Window() const {return Now==Phase::Count && std::abs(T-Target())<=.200001;}
    Order Progress() const
    {
        if (!Seen) return {};
        Order Saved=*this;
        // Во время второго осмотра текущий предмет ещё не стал контрольной точкой.
        if (Seen!=3) Saved.Item=Seen;
        return Saved;
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=70) return;
        Club=B.Choice[59];Told=B.First(66);Warned=B.First(69);Stub=B.FlightStub;
        if (O.Valid(B)) static_cast<Order&>(*this)=O;
        Cut(!Seen ? Phase::Entry:Seen<3 ? Phase::Desk:!Tsarev ? Phase::Switch:
            !Pick ? Phase::Debate:Sent ? Phase::Broadcast:Missed ? Phase::Miss:Phase::Count);
    }
    int Parts() const
    {
        switch (Now)
        {
        case Phase::Entry:return 4;
        case Phase::Inspect:case Phase::Debate:return 3;
        case Phase::Miss:return 1;
        case Phase::Broadcast:return 5;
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
            if (I<2) return Sheet[!I ? 0:Stub ? 1:2];
            if (I==2) return Sheet[Told ? 3:6];
            return Sheet[Told ? (Warned ? 4:5):Warned ? 7:8];
        case Phase::Inspect:
            if (Item==1) return Sheet[9+I];
            return Sheet[!I ? 12:I==1 ? (Club==1 ? 13:14):Club!=1 ? 17:Warned ? 15:16];
        case Phase::Debate:return Sheet[18+I];
        case Phase::Miss:return CanRetry() ? Quiet:Sheet[21];
        case Phase::Broadcast:
            if (!I) return Sent==3 ? RecordTone:Live;
            if (I==1) return Sheet[Sent==2 ? 31:Sent==3 ? 23:22];
            if (I==2) return Sheet[Pick==2 ? 26:Club==1 ? 24:25];
            if (I==3) return Sheet[Sent==3 ? (Pick==1 ? 32:33):Pick==1 ? 27:29];
            return Sheet[Pick==1 ? 28:30];
        default:return Quiet;
        }
    }
    Word Say() const {return Say(Part());}
    bool Audible() const {return !Say().Silent;}
    void Send(int Method){Sent=Method;Auto=false;Cut(Phase::Broadcast);}
    void Advance(double Dt,int Digit,bool E,bool Tab=false)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const bool Lit=Window(),Retry=CanRetry();
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const bool SoloTab=Tab && !Digit && !E,Act=E && !Digit && !Tab;
        const int N=E || Tab ? 0:Digit;
        switch (Now)
        {
        case Phase::Desk:
            if (N==1 || N==2) {Item=N;Cut(Phase::Inspect);}
            return;
        case Phase::Switch:
            if (SoloTab) {Tsarev=true;Cut(Phase::Debate);}
            return;
        case Phase::Choose:
            if (N==1 || N==2) {Pick=N;Cut(Phase::Count);}
            return;
        case Phase::Count:
            if (SoloTab) Send(3);
            else if (Auto && T+1.e-6>=Target()) Send(2);
            else if (!Auto && Act && (Lit || Window())) Send(1);
            else if ((!Auto && Act) || T+1.e-6>=3.) {Missed=true;Cut(Phase::Miss);}
            return;
        case Phase::Miss:
            T=std::min(T,Seconds);
            if (Retry)
            {
                if (SoloTab) Send(3);
                else if (Act || N==3) {Auto=N==3;Cut(Phase::Count);}
            }
            return;
        case Phase::Review:
            if (SoloTab) {Pick=Sent=0;Missed=false;Cut(Phase::Choose);}
            return;
        default:break;
        }
        if (T+1.e-6<Seconds*Parts()) return;
        switch (Now)
        {
        case Phase::Entry:Cut(Phase::Desk);break;
        case Phase::Inspect:Seen|=Item;Cut(Seen==3 ? Phase::Switch:Phase::Desk);break;
        case Phase::Debate:Cut(Phase::Choose);break;
        case Phase::Broadcast:Cut(Phase::Review);break;
        default:break;
        }
    }
};
}
