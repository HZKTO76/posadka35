// №59. Обе траты видны до подписи. Баланс мастерской не участвует.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaFundCues.h"
#include "PosadkaSpotRoad.h"
#include <algorithm>
#include <cmath>
namespace PosadkaFund
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSpot::Road::Garage;
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}
enum class Phase {Idle,Entry,Bench,Inspect,Choose,Answer,Review};

struct Order
{
    int Seen=0,Item=1,Pick=0;
    bool Rally=false,Trip=false;
    int Signals=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen!=0 || Rally || Trip;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=59 || !Active() || Seen<0 || Seen>3 || Item<1 || Item>2 ||
            Pick<0 || Pick>3 || (Pick && Seen!=3) || (Pick==3 && !Rally)) return false;
        if (Trip) return !Rally && !Pick && Seen==3 && Signals>=0 && Signals<3;
        return Signals==0;
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("F59/")+char('0'+Seen)+char('0'+Item)+char('0'+Pick)+
            char('0'+(Trip ? 2+Signals:int(Rally)))+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("F59/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || S[7]<'0' || S[7]>'4' || !R.Decode(S.substr(9))) return false;
            const int Flag=S[7]-'0';
            Next={S[4]-'0',S[5]-'0',S[6]-'0',Flag==1,Flag>=2,std::max(0,Flag-2)};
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
    int Yard=0;
    bool LeftAnton=false,BagLost=false,BusPaid=false;
    // До конца реплики в журнале остаётся прежний план.
    bool Reconsider=false;
    int Amount(int Plan) const
    {
        return Reading::BankShare(Plan,BusPaid,BagLost,LeftAnton);
    }
    int Amount() const {return Amount(Pick);}
    bool Active() const {return Now!=Phase::Idle;}
    int Parts() const
    {
        if (Now==Phase::Entry || Now==Phase::Answer) return 3;
        if (Now==Phase::Inspect || Now==Phase::Review) return 2;
        return 0;
    }
    int Part() const {return std::clamp(int((T+1.e-6)/2.4),0,std::max(0,Parts()-1));}
    bool Audible() const {return Parts()>0 && T+1.e-6<Parts()*2.4;}
    bool Ready() const {return Now==Phase::Review && !Audible();}
    Order Progress() const {return Seen || Rally ? static_cast<const Order&>(*this):Order{};}
    void Cut(Phase P){Now=P;T=0.;Reconsider=false;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=59) return;
        Yard=B.ExchangeYard;BusPaid=!B.FareCovered();LeftAnton=!B.First(57);
        BagLost=!B.First(56) && !B.First(36);
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        if (!Trip) Cut(Pick ? Phase::Answer:Seen==3 ? Phase::Choose:Seen ? Phase::Bench:Phase::Entry);
    }
    Word Say(int I) const
    {
        if (I>=0 && I<Parts())
        {
            if (Now==Phase::Entry) return Sheet[I ? 2+I:Yard==1 ? 0:Yard==2 ? 1:2];
            if (Now==Phase::Inspect) return Sheet[Item==2 ? 11+I:I ? (LeftAnton ? 9:10):
                LeftAnton ? 5:BagLost ? 6:BusPaid ? 7:8];
            if (Now==Phase::Answer && Pick>=1 && Pick<=3) return Sheet[13+3*(Pick-1)+I];
            if (Now==Phase::Review) return Sheet[(Pick!=1 ? 26:Amount()>=2000000 ? 22:24)+I];
        }
        return {Voice::None,"",""};
    }
    Word Say() const {return Say(Audible() ? Part():-1);}
    void Advance(double Dt,int KeyNumber,bool E,bool Switch=false,bool AudioHold=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        const double Step=std::min(.1,Dt);
        Clock+=Step;
        if (Now==Phase::Bench)
        {
            if (Switch) Item=3-Item;
            else if (KeyNumber==1 || KeyNumber==2) Item=KeyNumber;
            else if (E) Cut(Phase::Inspect);
            return;
        }
        if (Now==Phase::Choose)
        {
            if (Switch) {Item=1;Cut(Phase::Bench);}
            else if (KeyNumber>=1 && KeyNumber<=3 && (KeyNumber!=3 || Rally))
                {Pick=KeyNumber;Cut(Phase::Answer);}
            return;
        }
        if (Now==Phase::Review && KeyNumber==1) Reconsider=true;
        T=std::min(T+Step,Parts()*2.4);
        if (Audible()) return;
        if (Ready() && Reconsider) {Pick=0;Cut(Phase::Choose);return;}
        if (Now==Phase::Entry) Cut(Phase::Bench);
        else if (Now==Phase::Inspect)
        {
            Seen|=Item;
            if (Seen!=3) Item=3-Item;
            Cut(Seen==3 ? Phase::Choose:Phase::Bench);
        }
        else if (Now==Phase::Answer) Cut(Phase::Review);
    }
};

// Место остановки Читырки из проверенного маршрута №3, ветка B.
// Эта точка лежит в 9 см от центра метки «стадион».
inline constexpr decltype(Venue) Stadium{-434.995,-54.84};
inline constexpr double MeetRadius=4.;
struct Signal
{
    double Time=0.;
    bool Live=false,Miss=false;
    static constexpr double Window=.26;
    static int Button(int N){return N==0 ? 1:N==1 ? 3:2;}
    static double Beat(int N){return N==0 ? 1.5:N==1 ? 1.2:1.8;}
    bool OnBeat(int N) const {return std::abs(Time-Beat(N))<=Window+1.e-6;}
    // Промах оставляет собранные ответы. Каждую строку можно открыть заново.
    bool Step(Order& O,double Dt,int Number,bool Act)
    {
        if (!O.Trip || O.Signals<0 || O.Signals>2 || !std::isfinite(Dt) || Dt<=0.) return false;
        if (!Live)
        {
            if (Act && !Number) {Time=0.;Live=true;Miss=false;}
            return false;
        }
        const int N=O.Signals;
        // Оцениваем уже показанный кадр индикатора, затем рисуем следующий.
        if (Number==Button(N) && OnBeat(N))
        {
            *this={};
            if (++O.Signals==3) {O.Signals=0;O.Rally=true;O.Trip=false;}
            else Live=true;
            return true;
        }
        Time+=std::min(Dt,.1);
        if (Number || Time>Beat(N)+Window+1.e-6) {Live=false;Miss=true;Time=0.;}
        return false;
    }
};
}
