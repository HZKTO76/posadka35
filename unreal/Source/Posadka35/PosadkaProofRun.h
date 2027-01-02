// №40. Записи клиентов прослушиваются целиком и в любом порядке.
// Ведёт Утюг, Царёв сдвигает дорожки по хлопку двери.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaWarmRoad.h"
#include <algorithm>
#include <cmath>

namespace PosadkaProof
{
using PosadkaChapters::Reading;
namespace Road=PosadkaWarm::Road;
inline double Distance(double X,double Y){return std::hypot(Road::Bay.X-X,Road::Bay.Y-Y);}
enum class Event {Hall,First,Second,Third,Ask,Retry,Lock,Compare,Archive,Double,Close};
enum class Phase {Idle,Hall,Deck,Play,Quiz,Wrong,Sync,Retry,Lock,Choose,Show,Consent,Close,Review};
enum class Voice {None,Utug,Tsarev,Tape};

struct Order
{
    int Heard=0,Step=0,Pick=0,Edit=0;
    bool Active() const {return Heard!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==40 && Heard>=1 && Heard<=7 && Step>=0 && Step<=2 && (!Step || Heard==7) &&
            Pick>=0 && Pick<=B.OptionsNow().Count() && (!Pick || Step==2) && Edit>=0 && Edit<=2 && (!Edit || Pick);
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("D40/")+char('0'+Heard)+char('0'+Step)+char('0'+Pick)+char('0'+Edit)+"/"+B.Encode();
    }
    template<class Prior,class... Tail>
    bool Load(std::string_view S,Reading& B,Prior& P,Tail&... Earlier)
    {
        Order Next;
        if (S.starts_with("D40/"))
        {
            Reading R;
            if (S.size()<10 || S[8]!='/' || !R.Decode(S.substr(9))) return false;
            Next={S[4]-'0',S[5]-'0',S[6]-'0',S[7]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Earlier={}),...);
        }
        else if (!P.Load(S,B,Earlier...)) return false;
        *this=Next;
        return true;
    }
    bool operator==(const Order&) const=default;
};

struct Take : Order
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Clip=0,Source=0,Shop=0,Methods=0;
    bool Mark=false,Assist=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Window() const {return Now==Phase::Sync && (Assist || (T+1.e-6>=1.4 && T+1.e-6<2.2));}
    bool Bell() const {return Source==3;}
    bool HeardAll() const {return Heard==7;}
    bool Has(int I) const {return I>=1 && I<=3 && (Heard&(1<<(I-1)))!=0;}
    // Примеряем монтаж к следующей сцене. Журнал меняется только после E.
    const char* ExtraAtClub(const Reading& B) const
    {
        if (Now!=Phase::Review || !Edit || B.Page!=40) return nullptr;
        auto Next=B;
        if (!Next.Record(Pick,true)) return nullptr;
        Next.MaskedVoices=Edit==2;
        return Next.OptionsNow().C;
    }
    Order Progress() const {return *this;}
    void Cut(Phase Next){Now=Next;T=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=40) return;
        Source=B.Choice[38];Shop=B.Choice[39];Mark=B.ScaleMark;Methods=B.OptionsNow().Count();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Edit ? Phase::Close:Pick ? Phase::Show:Step==2 ? Phase::Choose:Step==1 ? Phase::Sync:
            Order::Active() ? Phase::Deck:Phase::Hall);
    }
    bool Audible() const
    {
        return Now==Phase::Hall || Now==Phase::Play || Now==Phase::Wrong || Now==Phase::Sync ||
            Now==Phase::Retry || Now==Phase::Lock || Now==Phase::Show || Now==Phase::Close;
    }
    Event Sound() const
    {
        if (Now==Phase::Play) return Clip==1 ? Event::First:Clip==2 ? Event::Second:Event::Third;
        if (Now==Phase::Show) return Pick==3 ? Event::Double:Pick==2 && !Bell() ? Event::Archive:Event::Compare;
        if (Now==Phase::Sync) return Event::Ask;
        if (Now==Phase::Wrong || Now==Phase::Retry) return Event::Retry;
        if (Now==Phase::Lock) return Event::Lock;
        if (Now==Phase::Close) return Event::Close;
        return Event::Hall;
    }
    Voice Speaker() const
    {
        switch (Now)
        {
        case Phase::Play:return Voice::Tape;
        case Phase::Wrong:case Phase::Retry:case Phase::Lock:return Voice::Tsarev;
        case Phase::Hall:case Phase::Show:case Phase::Close:return Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Tape:return "ХАЛИФАКС";
        default:return "";
        }
    }
    const char* Item(int I) const {return I==1 ? "Диск БПАН":I==2 ? "Микрофон":"Часы";}
    // Во всех записях дословно совпадает только одна фраза.
    const char* Phrase(int I) const
    {
        if (I==Shop) return "Штучная работа. Второй нет.";
        return I==Shop%3+1 ? "Целый обод. Без сварки.":"Родная сетка. Без вмятин.";
    }
    const char* Method(int I) const
    {
        if (I==1) return "Сравнить фразу на трёх записях";
        if (I==3) return Bell() ? "Найти по оттиску запись со скрипом":"Приложить оттиск к копии";
        return Source==1 ? "Сравнить оттиск с актами":Bell() ? "Совместить звон с записью из лавки":"Проверить печать на копии";
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Hall:return Shop==3 ? "Каспер собрал троих. Брат, послушай их оценки.":
            Shop==2 ? "Рома взял билет. Взамен дал три записи.":
            "Хозяйка платила за поиск. Эти трое за что?";
        case Phase::Deck:return HeardAll() ? "Три записи готовы. Что он повторяет?":"Послушай три оценки Халифакса.";
        case Phase::Play:return Clip==1 ? "Целый обод. Без сварки. Штучная работа. Второй нет.":
            Clip==2 ? "Родная сетка. Без вмятин. Штучная работа. Второй нет.":
            "Механика. С боем. Штучная работа. Второй нет.";
        case Phase::Quiz:return "Какая фраза есть во всех трёх оценках?";
        case Phase::Wrong:return "Это про одну вещь. Послушай конец каждой.";
        case Phase::Sync:return Assist ? "Царёв держит дорожки. Сведи их." : "Совмести три щелчка на дорожках.";
        case Phase::Retry:return "Мимо. Давай я подержу, а ты сведёшь?";
        case Phase::Lock:return "Слышишь дверь? Он копирует даже паузу.";
        case Phase::Choose:return "Чем докажем подмену в ДК?";
        case Phase::Show:
            if (Pick==1) return "Три разных вещи. А «второй нет» одним дублем!";
            if (Pick==3) return Bell() ? "Акт 3714. Две оценки. Один скрип двери.":
                "Смотри, брат. На копии даже клякса та же.";
            return Source==1 ? "Наш оттиск на трёх актах. Номер 3714.":
                Bell() ? "Вырезал бит. Звон совпал до скрипа.":
                "Три печати с одним серийным номером.";
        case Phase::Consent:return "Клиенты согласны на эфир. Оставим их голоса?";
        case Phase::Close:return Edit==2 ? "Брат, оставь только его. За других прочтём сами.":
            "Дай им микрофон, брат. Пусть сами расскажут.";
        case Phase::Review:return Edit==2 ? "В эфир пойдут только слова Халифакса.":"Клиенты готовы выступить в ДК.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        switch (Now)
        {
        case Phase::Deck:
            if (Key>=1 && Key<=3) {Clip=Key;Cut(Phase::Play);return;}
            if (HeardAll() && E) {Cut(Phase::Quiz);return;}
            break;
        case Phase::Quiz:
            if (E) {Cut(Phase::Deck);return;}
            if (Key>=1 && Key<=3)
            {
                if (Key==Shop) {Step=1;Cut(Phase::Sync);} else Cut(Phase::Wrong);
                return;
            }
            break;
        case Phase::Sync:
            if (E)
            {
                if (Window()) {Step=2;Cut(Phase::Lock);} else Cut(Phase::Retry);
                return;
            }
            break;
        case Phase::Retry:
            if (E || Key==2) {Assist=Key==2;Cut(Phase::Sync);return;}
            break;
        case Phase::Choose:
            if (Key>=1 && Key<=Methods) {Pick=Key;Cut(Phase::Show);return;}
            break;
        case Phase::Consent:
            if (E) {Pick=0;Cut(Phase::Choose);return;}
            if (Key==1 || Key==2) {Edit=Key;Cut(Phase::Close);return;}
            break;
        case Phase::Review:
            if (Key==1) {Edit=0;Pick=0;Cut(Phase::Choose);return;}
            if (Key==2) {Edit=0;Cut(Phase::Consent);return;}
            break;
        default:break;
        }
        const double Delta=std::min(.1,Dt);
        T+=Delta;Clock+=Delta;
        const double At=T+1.e-6;
        if (Now==Phase::Hall && At>=3.2) Cut(Phase::Deck);
        else if (Now==Phase::Play && At>=3.2) {Heard|=1<<(Clip-1);Cut(Phase::Deck);}
        else if (Now==Phase::Wrong && At>=2.4) Cut(Phase::Deck);
        else if (Now==Phase::Sync && !Assist && At>=2.2) Cut(Phase::Retry);
        else if (Now==Phase::Lock && At>=3.) Cut(Phase::Choose);
        else if (Now==Phase::Show && At>=3.2) Cut(Phase::Consent);
        else if (Now==Phase::Close && At>=3.4) Cut(Phase::Review);
    }
};
}
