// №52. У верстака Царёв отвечает за аванс, Утюг решает, чем рискует.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSpotRoad.h"
#include "PosadkaAdvanceGuide.h"
#include <algorithm>
#include <cmath>

namespace PosadkaAdvance
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSpot::Road::Garage;
inline constexpr double Radius=PosadkaSpot::Road::Radius;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

enum class Phase {Idle,Entry,Bench,Inspect,Choose,Tune,Trial,Live,Answer,Review};
inline constexpr int SlideMs=3940,SlideDurationMs=950;
enum class Voice {None,Tsarev,Utug,Victoria};
enum class Feed {None,Box,Van,Hall,Coin};

inline Feed From(const Reading& B)
{
    if (!B.CrewCredit()) return Feed::None;
    if (B.HonestWithMom()) return Feed::Box;
    if (B.Extra(47)) return Feed::Van;
    if (B.HallOffer()) return B.CoinMix() ? Feed::Coin:Feed::Hall;
    return Feed::None;
}
inline int Level(Feed F){return F==Feed::Van ? 1:F==Feed::Hall ? 3:2;}

struct Order
{
    int Seen=0,Item=1,Pick=0,Gain=2;
    bool Tuned=false;
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen!=0;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=52 || Seen<1 || Seen>3 || Item<1 || Item>2 || Gain<1 || Gain>3 ||
            Pick<0 || Pick>B.OptionsNow().Count() || (Pick && Seen!=3)) return false;
        if (Pick!=3) return !Tuned && Gain==2;
        const auto F=From(B);
        return F!=Feed::None && (!Tuned || Gain==Level(F));
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("A52/")+char('0'+Seen)+char('0'+Item)+char('0'+Pick)+
            char('0'+Gain)+char('0'+Tuned)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("A52/"))
        {
            Reading R;
            if (S.size()<11 || S[9]!='/' || (S[8]!='0' && S[8]!='1') || !R.Decode(S.substr(10))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]-'0',S[7]-'0',S[8]=='1'};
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
    Feed Source=Feed::None;
    bool Sorry=false,Solo=false;
    // Пока Виктория говорит, не меняем проверяемый вход, субтитр и A52.
    int NextGain=0;
    bool Reconsider=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=4.;}
    bool Audible() const {return Active() && Now!=Phase::Bench && Now!=Phase::Choose && Now!=Phase::Tune;}
    int Need() const {return Level(Source);}
    int Peak() const {return -6+(Gain-Need())*8;}
    int Part() const {return std::min(2,int((std::min(6.,T)+1.e-6)*.5));}
    Order Progress() const {return Seen ? static_cast<const Order&>(*this):Order{};}
    void Cut(Phase P){Now=P;T=0.;NextGain=0;Reconsider=false;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=52) return;
        Source=From(B);Sorry=B.Extra(51);Solo=!B.CrewCredit();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Tuned ? Phase::Live:Pick==3 ? Phase::Tune:Pick ? Phase::Answer:
            Seen==3 ? Phase::Choose:Seen ? Phase::Bench:Phase::Entry);
    }
    const char* Place() const
    {
        switch (Source)
        {
        case Feed::Box:return "Бокс Мамы";
        case Feed::Van:return "Фургон Бпанчика";
        case Feed::Hall:return "Заявки в ДК";
        case Feed::Coin:return "«Сдача» в ДК";
        default:return Solo ? "Ты оставил в титрах одно имя. Гараж не выйдет в эфир.":
            "Нет свободной площадки. На кого записать долг?";
        }
    }
    struct Word {Voice Actor;const char* Id;const char* Text;};
    Word Say() const
    {
        using enum Voice;
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:
            if (!I) return {Victoria,"m52_cash","До утра нужен аванс."};
            if (I==1) return {Tsarev,"m52_after","Антон платит после дела."};
            return Sorry ? Word{Utug,"m52_sorry","Ты извинился. Я остался."}:
                Solo ? Word{Utug,"m52_name","Своё имя заложи."}:Word{Utug,"m52_left","Глянь, что осталось."};
        case Phase::Bench:return {None,"",Item==1 ? "Сабвуфер Царёва":"Ящик Утюга"};
        case Phase::Inspect:
            if (Item==1) return !I ? Word{Tsarev,"m52_sub","Я сам мотал катушку."}:
                Word{Utug,"m52_show","Без баса показ сорвём."};
            return !I ? Word{Utug,"m52_kit","Отец метил каждый ключ."}:
                Word{Tsarev,"m52_shift","А завтра две машины…"};
        case Phase::Choose:return {None,"","Чем рассчитаемся с Викторией?"};
        case Phase::Tune:return {None,"",Place()};
        case Phase::Trial:
            if (!I) return {None,"","Проба линии"};
            if (Gain<Need()) return {Victoria,"m52_low","Голос тонет в шуме."};
            if (Gain>Need()) return {Victoria,"m52_high","Хрипит. Убавь вход."};
            return {Victoria,"m52_ok","Чисто. Даю эфир."};
        case Phase::Live:
            if (!I) return {None,"",Place()};
            if (I==2) return {Victoria,"m52_paid","Хватит. Закрываю сбор."};
            if (Source==Feed::Box) return {Utug,"m52_box","Мам, весь бокс поёт!"};
            if (Source==Feed::Van) return {Utug,"m52_van","С фургона вся улица слышит!"};
            if (Source==Feed::Coin) return {Tsarev,"m52_coin","Пятак звенит. Это наш!"};
            return {Tsarev,"m52_hall","Двор, чья заявка первая?"};
        case Phase::Answer:
            if (Pick==1)
            {
                if (!I) return {Tsarev,"m52_sell","Снимай. Я уже продал."};
                if (I==1) return {Utug,"m52_empty","Чем заполним дыру?"};
                return {Tsarev,"m52_rap","Своим голосом."};
            }
            if (!I) return {Tsarev,"m52_pawn","Дай ящик. До зарплаты."};
            if (I==1) return {Utug,"m52_ring","Сам клиентам позвони."};
            return {Tsarev,"m52_call","Я им и деньги верну."};
        case Phase::Review:
            if (Ready()) return {None,"",Pick==1 ? "Показ отменён. Инструмент остался.":
                Pick==2 ? "Ящик в залоге. Заказы встали.":Source==Feed::Hall || Source==Feed::Coin ?
                "Обе вещи на месте. Бокс Мамы пока закрыт.":"Обе вещи на месте. Бокс снова работает."};
            if (!I) return {Victoria,"m52_disk","Аванс пришёл. Несите диск."};
            return {Tsarev,"m52_keys","Утюг, теперь ты за руль."};
        default:return {None,"",""};
        }
    }
    Voice Speaker() const {return Say().Actor;}
    const char* Key() const {return Say().Id;}
    const char* Line() const {return Say().Text;}
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Victoria:return "ВИКТОРИЯ";
        default:return "";
        }
    }
    void Advance(double Dt,int KeyNumber,bool E,bool Switch=false,bool AudioHold=false)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        if (Now==Phase::Bench || Now==Phase::Choose || Now==Phase::Tune) Clock+=std::min(.1,Dt);
        if (Now==Phase::Bench)
        {
            if (Switch) Item=3-Item;
            else if (KeyNumber==1 && Seen==3) Cut(Phase::Choose);
            else if (E) Cut(Phase::Inspect);
            return;
        }
        if (Now==Phase::Choose)
        {
            if (KeyNumber==1 || KeyNumber==2) {Pick=KeyNumber;Cut(Phase::Answer);}
            else if (KeyNumber==3 && Source!=Feed::None) {Pick=3;Cut(Phase::Tune);}
            else if (E) Cut(Phase::Bench);
            return;
        }
        if (Now==Phase::Tune)
        {
            if (Switch) {Gain=2;Pick=0;Cut(Phase::Choose);}
            else if (KeyNumber>=1 && KeyNumber<=3) Gain=KeyNumber;
            else if (E) Cut(Phase::Trial);
            return;
        }
        if (Now==Phase::Trial && Gain!=Need() && T>=2.-1.e-6 && KeyNumber>=1 && KeyNumber<=3)
            NextGain=KeyNumber;
        if (Now==Phase::Review && KeyNumber==1) Reconsider=true;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Entry && At>=6.) Cut(Phase::Bench);
        else if (Now==Phase::Inspect && At>=4.)
        {
            Seen|=Item;
            if (Seen!=3) Item=3-Item;
            Cut(Seen==3 ? Phase::Choose:Phase::Bench);
        }
        else if (Now==Phase::Trial && At>=4.)
        {
            Tuned=Gain==Need();
            if (!Tuned && NextGain) Gain=NextGain;
            Cut(Tuned ? Phase::Live:Phase::Tune);
        }
        else if (Ready() && Reconsider)
        {
            Gain=2;Pick=0;Tuned=false;Cut(Phase::Choose);
        }
        else if ((Now==Phase::Answer || Now==Phase::Live) && At>=6.) Cut(Phase::Review);
    }
};
}
