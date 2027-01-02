// №41. Друзья выбирают, где встретиться с Халифаксом и как ответить Маме.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaRetryLine.h"
#include "PosadkaSpotRoad.h"
#include "PosadkaDuetTiming.h"
#include <algorithm>
#include <cmath>

namespace PosadkaDuet
{
using PosadkaChapters::Reading;
namespace Road=PosadkaSpot::Road;
using Foley::Event;
inline double Distance(double X,double Y){return std::hypot(Road::DK.X-X,Road::DK.Y-Y);}
enum class Phase {Idle,Arrival,Choose,Brief,Start,Miss,Play,Call,Close,Review};
enum class Voice {None,Tsarev,Utug,Expert,Mother,Cashier};
struct Order
{
    int Pick=0;
    bool Passed=false;
    int Edit=0;
    bool Active() const {return Pick!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==41 && Pick>=1 && Pick<=B.OptionsNow().Count() && Edit>=0 && Edit<=2 && (!Edit || Passed);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("H41/")+char('0'+Pick)+char('0'+Passed)+char('0'+Edit)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("H41/"))
        {
            Reading R;
            if (S.size()<9 || S[7]!='/' || (S[5]!='0' && S[5]!='1') || !R.Decode(S.substr(8))) return false;
            Next={S[4]-'0',S[5]=='1',S[6]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Older={}),...);
        }
        else if (!P.Load(S,B,Older...)) return false;
        *this=Next;
        return true;
    }
    bool operator==(const Order&) const=default;
};
struct Take : Order
{
    PosadkaChapters::RetryLine Retry;
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    // В помощи принимаем любой темп. Быстрый ввод ставит жесты в очередь.
    static constexpr double Stroke=.9;
    double Press[3]={-1.,-1.,-1.};
    int GestureIndex() const
    {
        int I=0;
        while (I+1<Hits && T+1.e-6>=Press[I+1]) ++I;
        return I;
    }
    bool Partner=false,Masked=false,Receipt=false,Mark=false,Chime=false,Assist=false;
    int Methods=0,Hits=0;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Private() const {return Pick==1;}
    bool Window() const
    {
        if (Now!=Phase::Start || Hits>=3) return false;
        const double D=T+1.e-6-Foley::CueMs(Hits)*.001;
        return Assist || (D>=-.20 && D<.30);
    }
    Order Progress() const {return *this;}
    void Cut(Phase Next){Now=Next;T=0.;for (double& V:Press) V=-1.;}
    void Begin(const Reading& B,const Order& Saved,bool Utug)
    {
        *this={};
        if (B.Page!=41) return;
        Partner=Utug;Masked=B.MaskedVoices;Receipt=B.Choice[37]==2;Chime=B.Extra(38);
        Mark=B.Extra(40) || (B.First(38) && B.Choice[40]==2);
        Methods=B.OptionsNow().Count();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Hits=Passed && !Private() ? 3:0;
        Cut(Edit ? Phase::Close:Passed ? Phase::Play:Pick ? Phase::Brief:Phase::Arrival);
    }
    const char* Method(int I) const
    {
        if (I==1) return "За закрытыми дверями в фойе";
        if (I==2) return "Включить мешап Царёва на сцене";
        if (Receipt) return Masked ? "Сверить возврат. Имена не называть":"Проверить возврат Халифакса в кассе";
        if (Masked) return "Прочитать показания вдвоём";
        return Mark ? "Отдать оттиск на проверку залу":Chime ? "Дать залу сверить звон":"Развернуть три копии на сцене";
    }
    Event Ending() const
    {
        if (Private()) return Event::Deal;
        if (Pick==2) return Event::Remix;
        if (Receipt) return Event::Refund;
        return Masked ? Event::Read:Event::Receipts;
    }
    bool Audible() const
    {
        return Active() && Now!=Phase::Choose && Now!=Phase::Review;
    }
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Brief:return Private() ? Event::Foyer:Event::Stage;
        case Phase::Start:return Event::Start;
        case Phase::Miss:return Event::Miss;
        case Phase::Play:return Ending();
        case Phase::Call:return Event::Call;
        case Phase::Close:return Event::Close;
        default:return Event::Arrival;
        }
    }
    // В фойе Бенедикт за стеклом. На сцене его реплика взята с записи.
    int Part() const
    {
        if (Now==Phase::Play) return std::min(3,int((T+1.e-6)/(Private() ? 1.6:2.)));
        return 0;
    }
    Voice Speaker() const
    {
        const auto Lead=Partner ? Voice::Utug:Voice::Tsarev;
        switch (Now)
        {
        case Phase::Arrival:return Lead;
        case Phase::Brief:return Partner ? Voice::Tsarev:Voice::Utug;
        case Phase::Miss:return Partner ? Voice::Tsarev:Voice::Utug;
        case Phase::Play:
            if (!Part()) return Voice::Tsarev;
            if (Part()==1) return Ending()==Event::Read ? Voice::Utug:Ending()==Event::Refund ? Voice::Cashier:Voice::Expert;
            if (Part()==2) return Ending()==Event::Read ? Voice::Tsarev:Voice::Utug;
            return Private() ? Voice::Expert:Voice::Cashier;
        case Phase::Call:return T+1.e-6<3.2 ? Voice::Mother:Voice::None;
        case Phase::Close:return Edit==1 ? Voice::Tsarev:Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Utug:return "УТЮГ";
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Expert:return Private() ? "ХАЛИФАКС":"ЗАПИСЬ";
        case Voice::Cashier:return "КАССА";
        case Voice::Mother:return "МАМА";
        default:return "";
        }
    }
    const char* Act() const
    {
        const int N=Part();
        switch (Ending())
        {
        case Event::Deal:
            return !N ? "Бенедикт, верни авансы.":
                N==1 ? "И сотрёте запись?":N==2 ? "Нет. Но в зал не понесём.":"Перевёл. Все три.";
        case Event::Read:
            return !N ? "«Продал диски. Думал, хватит».":
                N==1 ? "«Мне тоже велел ждать».":
                N==2 ? "«А я ждал до пенсии»." : "Три перевода. Все получили.";
        case Event::Refund:
            return !N ? "Вот второй чек. Куда ушёл возврат?":
                N==1 ? "Ушёл на карту оценщика.":
                N==2 ? (Masked ? "Без имён. Слово хозяйке.":"Хозяйка, микрофон ваш."):"Возврат отменён. Авансы у людей.";
        case Event::Receipts:
            return !N ? (Mark ? "У кого ещё акт 3714?":Chime ? "Тихо. Сейчас дверь скрипнет.":"Разверните копии.") :
                N==1 ? "Штучная работа. Второй нет.":
                N==2 ? (Chime && !Mark ? "И дверь скрипит в один такт.":"Один номер на весь зал."):"Деньги у всех троих.";
        default:
            return !N ? "Диск. Микрофон. Часы.":
                N==1 ? "Штучная работа. Второй нет.":
                N==2 ? "А третий дубль откуда, Беня?":"Он вернул все три аванса.";
        }
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Arrival:return Partner ? "Царь, Беня у кассы. Дашь мне первый такт?":
            "Брат, мы в этом ДК первый рэп писали. Помнишь?";
        case Phase::Choose:return Masked ? "Уговор в силе. Голоса клиентов не включаем.":"У кассы Халифакс. В зале люди ждут ответа.";
        case Phase::Brief:
            if (Private()) return "Закрой дверь. Мы за деньгами, не за овациями.";
            if (Ending()==Event::Read) return "Имена убрали. Прочитаем за них сами.";
            if (Ending()==Event::Refund) return "На чеке из киоска его фамилия. Давай сюда.";
            return Partner ? "Я ставлю минус. Ты сводишь по трём щелчкам.":"Твой мешап, брат. Весь БПАН услышит.";
        case Phase::Start:return Hits>=3 ? "Есть. Открывай канал.":"Введи три сигнала с пульта.";
        case Phase::Miss:return "Поймаем вместе. Давай с начала.";
        case Phase::Play:return Act();
        case Phase::Call:return T+1.e-6<3.2 ? (Private() ? "Сынок, из кассы звонили. Ты дома?":"Узнала тебя. Ты всё так же тянешь паузу.") :
            "Мама на линии. Как ответим?";
        case Phase::Close:return Edit==1 ? "Мы оба тут. Я его домой привезу, обещаю." : "Мам, это я. Можно к тебе?";
        case Phase::Review:return Edit==1 ? "Царёв пообещал привезти друга домой.":"Царёв отошёл от микрофона. Брату надо поговорить.";
        default:return "";
        }
    }
    void Choose()
    {
        static_cast<Order&>(*this)={};Hits=0;Assist=false;
        Cut(Phase::Choose);
    }
    void Go(){Passed=true;Cut(Phase::Play);}
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        const double Delta=std::min(.1,Dt);
        switch (Now)
        {
        case Phase::Choose:
            if (Key>=1 && Key<=Methods) {Pick=Key;Cut(Phase::Brief);return;}
            break;
        case Phase::Start:
            if (Hits<3 && E)
            {
                if (!Window()) {Cut(Phase::Miss);return;}
                if (Assist) Press[Hits]=Hits ? std::max(T,Press[Hits-1]+Stroke):T;
                ++Hits;
            }
            break;
        case Phase::Miss:
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Next=Retry.Read(T+Delta,Key,E,true);
            if (Next==Action::Change) {Choose();return;}
            if (Next!=Action::None) {Hits=0;Assist=Next==Action::Assist;Cut(Phase::Start);return;}
            break;
        }
        case Phase::Call:
            if (T+1.e-6>=3.2 && (Key==1 || Key==2)) {Edit=Key;Cut(Phase::Close);return;}
            break;
        case Phase::Review:
            if (Key==1) {Choose();return;}
            break;
        default:break;
        }
        T+=Delta;Clock+=Delta;
        const double At=T+1.e-6;
        if (Now==Phase::Arrival && At>=3.2) Choose();
        else if (Now==Phase::Brief && At>=3.2) {if (Private()) Go();else Cut(Phase::Start);}
        else if (Now==Phase::Start && Assist && Hits==3 && At>=Press[2]+Stroke) Go();
        else if (Now==Phase::Start && !Assist)
        {
            if (Hits<3 && At>=Foley::CueMs(Hits)*.001+.30) Cut(Phase::Miss);
            else if (Hits==3 && At>=4.8) Go();
        }
        else if (Now==Phase::Play && At>=(Private() ? 6.4:8.)) Cut(Phase::Call);
        else if (Now==Phase::Close && At>=3.2) Cut(Phase::Review);
    }
};
}
