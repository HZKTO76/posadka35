// №45. Связку Маме, запасной ключ от бокса — по решению Утюга.
// Царёв предлагает поймать звон сдачи в отдельный дубль.
#pragma once
#include "PosadkaLatchRun.h"
#include "PosadkaSpareTiming.h"

namespace PosadkaSpare
{
using PosadkaChapters::Reading;
using Foley::Event;
namespace Road=PosadkaMothersYard::Road;
using PosadkaMothersYard::Distance;
enum class Phase {Idle,Arrival,Table,Inspect,Return,Offer,Roll,Miss,Listen,Choose,Hand,Exit,Review};
enum class Voice {None,Utug,Tsarev,Mother};
struct Order
{
    int Item=0,Step=0,Pick=0;
    bool Active() const {return Item!=0 || Step!=0;}
    bool Recorded() const {return Step==2;}
    bool Valid(const Reading& B) const
    {
        if (B.Page!=45 || Step<0 || Step>3) return false;
        if (!Step) return Item>=1 && Item<=3 && Pick==0;
        return !Item && Pick>=0 && Pick<=(Step==1 ? 0:B.OptionsNow().Count());
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("S45/")+char('0'+Item)+char('0'+Step)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("S45/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || !R.Decode(S.substr(8))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]-'0'};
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
    PosadkaChapters::RetryLine Retry;
    double T=0.,Clock=0.;
    bool Assist=false,Marked=false,Jammed=false,Share=false,Wrong=false;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    static constexpr double Hit=.001*Foley::CueMs(Event::Roll);
    bool Window() const {return Now==Phase::Roll && T+1.e-6>=Hit-.2 && T+1.e-6<Hit+.2;}
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Inspect:return Item==1 ? Event::Spare:Item==2 ? Event::Ring:Event::Coin;
        case Phase::Return:return Event::Return;
        case Phase::Roll:return Event::Roll;
        case Phase::Miss:return Event::Miss;
        case Phase::Listen:return Event::Listen;
        case Phase::Hand:return Pick==1 ? Event::Friend:Pick==2 ? Event::Glove:Event::Crew;
        case Phase::Exit:return Event::Exit;
        default:return Event::Arrival;
        }
    }
    bool Audible() const
    {
        return Now==Phase::Arrival || Now==Phase::Inspect || Now==Phase::Return || Now==Phase::Roll ||
            Now==Phase::Miss || Now==Phase::Listen || Now==Phase::Hand || Now==Phase::Exit;
    }
    void Cut(Phase P){Now=P;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=45) return;
        Jammed=B.Choice[44]==2;Share=B.MayShareKey();
        if (!Saved.Valid(B)) {Cut(Phase::Arrival);return;}
        static_cast<Order&>(*this)=Saved;
        Cut(!Step ? Phase::Table:Step==1 ? Phase::Offer:Pick ? Phase::Hand:Phase::Choose);
    }
    int Part() const
    {
        if (Now==Phase::Arrival || Now==Phase::Hand) return std::min(2,int((T+1.e-6)/2.));
        if (Now==Phase::Return || Now==Phase::Roll || Now==Phase::Listen || Now==Phase::Exit) return T+1.e-6>=2.;
        return 0;
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return I==0 ? Voice::Mother:I==1 ? Voice::Utug:Voice::Tsarev;
        case Phase::Inspect:return Item==3 ? Voice::Tsarev:Voice::Utug;
        case Phase::Return:return I ? Voice::Tsarev:Voice::Mother;
        case Phase::Miss:return Voice::Tsarev;
        case Phase::Listen:return I ? Voice::Utug:Voice::Tsarev;
        case Phase::Hand:return I==1 ? (Pick==3 ? Voice::Mother:Voice::Tsarev):Voice::Utug;
        case Phase::Exit:return I ? Voice::Tsarev:Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Utug:return "УТЮГ";
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Mother:return "МАМА";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return !I ? (Jammed ? "Замок под замену. Дай связку.":"Сын, мне к смене. Где связка?"):
            I==1 ? "Мам, а синий тоже тебе?":"Помнишь, как мы его точили?";
        case Phase::Table:return Wrong ? (Item==1 ? "Этот от бокса. Маме нужны ворота.":Item==3 ?
            "Мама ждёт ключи, сдачу оставь.":"Сначала осмотри вещи."):"Найди связку от ворот.";
        case Phase::Inspect:return Item==1 ? "Бокс. Второй экземпляр.":
            Item==2 ? "Ворота. Все три на месте.":"Пятак. Вайпер ещё и сдачу дал?";
        case Phase::Return:return I ? "Крутани пятак. Я бит сниму.":
            Jammed ? "Старый сдам. Синий оставь.":Share ? "Ваши пусть тоже дежурят.":"От бокса вам. Смену я открою.";
        case Phase::Offer:return "Поставь метку в момент удара монеты о стол.";
        case Phase::Roll:return Marked ? "Пишем. Дай ему докрутиться.":Assist ? "Царёв ловит первый удар.":"Поймай первый удар.";
        case Phase::Miss:return "Мимо. Давай я на записи?";
        case Phase::Listen:return I ? "Тогда назовём «Сдача».":"Слышишь? В конце наши два.";
        case Phase::Choose:return "Кому оставить запасной от бокса?";
        case Phase::Hand:
            if (Pick==1) return !I ? "Держи. Твой ещё с восьмого.":
                I==1 ? "Ты же сказал, потерял.":"Мамка нашла. В твоей колонке.";
            if (Pick==2) return !I ? "Пусть пока в Читырке лежит.":
                I==1 ? "Мне опять в окошко стучать?":"Я сам тебе открою. Обещаю.";
            return !I ? "Впиши нас на субботу.":
                I==1 ? "И кто за ключ отвечает?":"Оба, мам. Тут две подписи.";
        case Phase::Exit:return I ? (Recorded() ? "Зал сам подхватит. Поехали.":"Сначала Дюше. Пусть ответит."):
            Recorded() ? "А под куплет что оставим?":"Ему всю запись дашь?";
        case Phase::Review:return Pick==1 ? "Свой ключ у Царёва.":Pick==2 ?
            "Ключ в бардачке. Царёв остался без копии.":"Ключ в журнале смен БПАН.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Table)
        {
            if (Key>=1 && Key<=3) {Item=Key;Wrong=false;Cut(Phase::Inspect);return;}
            if (!Key && E)
            {
                if (Item!=2) {Wrong=true;return;}
                Item=0;Step=1;Cut(Phase::Return);return;
            }
        }
        if (Now==Phase::Offer)
        {
            if (Key==2) {Step=3;Cut(Phase::Choose);return;}
            if (Key==1) {Assist=Marked=false;Cut(Phase::Roll);return;}
        }
        if (Now==Phase::Miss)
        {
            using Line=PosadkaChapters::RetryLine;
            const auto Next=Retry.Read(T+std::min(.1,Dt),Key,E,true,Line::WorkshopMs);
            if (Next==Line::Action::Change) {Step=3;Cut(Phase::Choose);return;}
            if (Next!=Line::Action::None)
            {
                Assist=Next==Line::Action::Assist;Marked=false;Cut(Phase::Roll);return;
            }
        }
        if (Now==Phase::Roll && !Marked && !Assist && !Key && E)
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            Marked=true;
        }
        if (Now==Phase::Choose)
        {
            if (Key>=1 && Key<=2+Share) {Pick=Key;Cut(Phase::Hand);return;}
            if (!Key && E && Recorded()) {Cut(Phase::Listen);return;}
        }
        if (Now==Phase::Review && Key==1) {Pick=0;Cut(Phase::Choose);return;}
        const double Delta=std::min(.1,Dt);
        T+=Delta;Clock+=Delta;
        const double At=T+1.e-6;
        if (Now==Phase::Arrival && At>=6.) Cut(Phase::Table);
        else if (Now==Phase::Inspect && At>=2.) Cut(Phase::Table);
        else if (Now==Phase::Return && At>=4.) Cut(Phase::Offer);
        else if (Now==Phase::Roll)
        {
            if (Assist && At>=Hit) Marked=true;
            if (!Marked && At>=Hit+.2) Cut(Phase::Miss);
            else if (At>=4.) {Step=2;Cut(Phase::Listen);}
        }
        else if (Now==Phase::Listen && At>=4.) Cut(Phase::Choose);
        else if (Now==Phase::Hand && At>=6.) Cut(Phase::Exit);
        else if (Now==Phase::Exit && At>=4.) Cut(Phase::Review);
    }
};
}
