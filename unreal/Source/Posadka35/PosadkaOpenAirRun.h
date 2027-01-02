// №48 «Сорванный куплет». Читырка остаётся на финише выезда №47.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSoundcheckRoad.h"
#include <algorithm>
#include <cmath>

namespace PosadkaOpenAir
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSoundcheck::Road::Path[std::size(PosadkaSoundcheck::Road::Path)-1];
inline constexpr double Radius=3.5;
inline double Distance(double X,double Y){return std::hypot(Venue.X-X,Venue.Y-Y);}
enum class Phase {Idle,Entrance,Choose,Check,Drop,Answer,Miss,Play,Offer,Review};
enum class Voice {None,Tsarev,Utug,Anton,Crowd};
struct Order
{
    int Pick=0;
    bool Passed=false;
    int Deal=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Pick!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==48 && Pick>=1 && Pick<=B.OptionsNow().Count() &&
            Deal>=0 && Deal<=2 && (!Deal || Passed);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("A48/")+char('0'+Pick)+char('0'+Passed)+char('0'+Deal)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("A48/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || (S[5]!='0' && S[5]!='1') || !R.Decode(S.substr(8))) return false;
            Next={S[4]-'0',S[5]=='1',S[6]-'0'};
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
    double T=0.,Clock=0.,MissAt=-1.;
    bool Single=false,Coin=false,Tow=false,Assist=false;
    int Hits=0;
    enum class Action {None,Retry,Help,Change,Reconsider,Alternate};
    Action Pending=Action::None;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=2.;}
    bool Decision() const {return Now==Phase::Offer && T+1.e-6>=6.;}
    bool Audible() const {return Active() && Now!=Phase::Choose && Now!=Phase::Review;}
    static constexpr double Beat(int I){return 1.+2.*I;}
    bool Window() const
    {
        if (Now!=Phase::Answer || Hits>=3) return false;
        const double D=T+1.e-6-Beat(Hits);
        return D>=-.2 && D<.3;
    }
    void Cut(Phase Next)
    {
        // При ошибке руки могут быть на любой высоте, вплоть до хлопка.
        MissAt=Now==Phase::Answer && Next==Phase::Miss ? T:-1.;
        Now=Next;T=0.;Pending=Action::None;
    }
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=48) return;
        Single=B.Choice[47]==2;Tow=B.Extra(47);Coin=B.CoinTake;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        if (Passed) Hits=3;
        Cut(Deal ? Phase::Review:Passed ? Phase::Play:Pick ? Phase::Check:Phase::Entrance);
    }
    int Part() const
    {
        const int Count=Now==Phase::Play ? 4:Now==Phase::Check ? 2:
            Now==Phase::Entrance || Now==Phase::Answer || Now==Phase::Offer ? 3:1;
        return std::min(Count-1,int((T+1.e-6)*.5));
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entrance:return I==0 ? Voice::Anton:I==1 ? Voice::Utug:Voice::Tsarev;
        case Phase::Check:return I ? Voice::Utug:Voice::None;
        case Phase::Drop:case Phase::Miss:return T+1.e-6<2. ? Voice::Utug:Voice::None;
        case Phase::Review:return T+1.e-6<2. ? Voice::Tsarev:Voice::None;
        case Phase::Answer:return Voice::None;
        case Phase::Play:return I%2 ? (Single ? Voice::Crowd:Voice::Utug):Voice::Tsarev;
        case Phase::Offer:return Decision() ? Voice::None:I==1 ? Voice::Utug:Voice::Anton;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Utug:return "УТЮГ";
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Anton:return "АНТОН";
        case Voice::Crowd:return "ЗАЛ";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entrance:
            if (!I) return Tow ? "Вам бы эвакуатором работать.":Single ? "А звукач где?":"Даже звукача вернули.";
            if (I==1) return Tow ? "Стропу-то верни. Батина.":Single ? "Я вместо второго. Вон зал.":"Он с нами. Мы в расчёте?";
            return Coin ? "Помнишь пятак со двора?":"Сперва куплет. Потом дела.";
        case Phase::Choose:return Single ? "Утюг держит зал. Как дать знак?":"Как подать Утюгу вступление?";
        case Phase::Check:return !I ? "В колонках — мешап Царёва.":"Стой. Встал ноут.";
        case Phase::Drop:return Pick==2 ? "Пятак остался. На звон!" : Single ? "Я дам хлопок. Входи!":"Царь, подхвати!";
        case Phase::Answer:return Hits==3 ? "Есть! Вместе!":Assist ? "Утюг ведёт. Царёв подхватывает.":
            Pick==2 ? "Подхвати на звон.":Single ? "Подхвати на хлопок.":"Подхвати на стук.";
        case Phase::Miss:return "Погоди. Давай с моего кивка.";
        case Phase::Play:
            if (Pick==2) return I==0 ? "С нас за ворота брали мзду.":I==1 ? "Сдачу!":
                I==2 ? "Пятак на стол. И весь наш двор —":Single ? "В придачу!":"Тебе в придачу!";
            return I==0 ? "Кто здесь ниже всех летает?":I==1 ? "Харовск!":
                I==2 ? "Кто своих не забывает?":Single ? "Харовск!":"Тот, кто рядом. Слышишь, Царь?";
        case Phase::Offer:
            if (Decision()) return "Микрофон ещё включён. Кто отвечает?";
            return !I ? "Царёв. Есть работа. Тебе.":I==1 ? "А диск прочитаешь?":"Прочту. Кто из вас решает?";
        case Phase::Review:return Deal==1 ? "Я и Утюг. Слышали? Оба.":"Гаси микрофон. Поговорим втроём.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Choose && (Key==1 || (Key==2 && Coin)))
        {
            Pick=Key;Cut(Phase::Check);return;
        }
        if (Now==Phase::Answer && !Assist && E && !Key && Hits<3)
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            ++Hits;
        }
        // Пока звучит реплика, можно сменить решение. Дубль доиграет до конца.
        if (Now==Phase::Miss)
        {
            if (!Key && E) Pending=Action::Retry;
            if (Key==1) Pending=Action::Help;
            if (Key==2) Pending=Action::Change;
        }
        if (Decision() && (Key==1 || Key==2)) {Deal=Key;Cut(Phase::Review);return;}
        if (Now==Phase::Review)
        {
            if (Key==1) Pending=Action::Reconsider;
            if (Key==2 && Coin) Pending=Action::Alternate;
        }
        const double Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        const double At=T+1.e-6;
        if (At>=2. && Pending!=Action::None)
        {
            if (Pending==Action::Reconsider) {Deal=0;Cut(Phase::Offer);return;}
            Hits=0;Assist=Pending==Action::Help;
            if (Pending==Action::Alternate)
            {
                Pick=3-Pick;Passed=false;Deal=0;Cut(Phase::Check);return;
            }
            if (Pending==Action::Change) {Pick=0;Cut(Phase::Choose);return;}
            Cut(Phase::Drop);return;
        }
        if (Now==Phase::Entrance && At>=6.) Cut(Phase::Choose);
        else if (Now==Phase::Check && At>=4.) Cut(Phase::Drop);
        else if (Now==Phase::Drop && At>=2.) Cut(Phase::Answer);
        else if (Now==Phase::Answer)
        {
            if (Assist && Hits<3 && At>=Beat(Hits)) ++Hits;
            if (Hits<3 && At>=Beat(Hits)+.3) Cut(Phase::Miss);
            else if (At>=6.) {Passed=true;Cut(Phase::Play);}
        }
        else if (Now==Phase::Play && At>=8.) Cut(Phase::Offer);
    }
};
}
