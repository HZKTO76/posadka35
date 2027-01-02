// №49. Антон проверяет, согласится ли друг за двоих.
// Диск уходит с героями. Печать касается только платы за ожидание.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaSoundcheckRoad.h"
#include <algorithm>
#include <cmath>

namespace PosadkaContract
{
using PosadkaChapters::Reading;
inline constexpr auto Venue=PosadkaSoundcheck::Road::Ready;
inline constexpr double Radius=3.5;
inline double Distance(double X,double Y){return std::hypot(X-Venue.X,Y-Venue.Y);}

enum class Phase {Idle,Entry,Desk,Read,Case,Tape,Stamp,Miss,Seal,Choose,Answer,Review};
enum class Voice {None,Utug,Tsarev,Anton,Playback};
struct Order
{
    // Сохраняются только досмотренные планы. Метка сама по себе ещё не оттиск.
    int Seen=0;
    bool Stamped=false;
    int Pick=0;
    bool operator==(const Order&) const=default;
    bool Active() const {return Seen!=0;}
    bool Papers() const {return (Seen&3)==3;}
    bool Heard() const {return (Seen&4)!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==49 && Seen>=1 && Seen<=7 && (!Heard() || B.BothNamed) &&
            ((!Stamped && Pick==0) || Papers()) && Pick>=0 && Pick<=B.OptionsNow().Count() &&
            (Pick!=3 || Heard());
    }
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("D49/")+char('0'+Seen)+char('0'+Stamped)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("D49/"))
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
    double T=0.,Clock=0.,Pull=0.;
    bool Public=false,Marked=false,Early=false;
    // Намерение на время звучания реплики. В D49 идут только просмотренные улики.
    Phase NextItem=Phase::Idle;
    bool Inspecting() const {return Now==Phase::Read || Now==Phase::Case || Now==Phase::Tape;}
    Phase Item(int Key) const
    {
        return Key==1 ? Phase::Read:Key==2 ? Phase::Case:Key==3 && Public ? Phase::Tape:Phase::Idle;
    }
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=2.;}
    bool Retry() const {return Now==Phase::Miss && T+1.e-6>=2.;}
    bool Pair() const
    {
        return (Pick==1 || Pick==3) && (Now==Phase::Review || (Now==Phase::Answer && T+1.e-6>=2.));
    }
    bool Audible() const {return Active() && Now!=Phase::Desk && Now!=Phase::Choose;}
    static constexpr double Start=1.65,End=2.20;
    bool Window() const {return Now==Phase::Stamp && !Marked && !Early && T+1.e-6>=Start && T+1.e-6<End;}
    int Part() const
    {
        const int Count=Now==Phase::Entry ? 3:Now==Phase::Answer ? 5:
            Now==Phase::Read || Now==Phase::Case || Now==Phase::Tape || Now==Phase::Stamp || Now==Phase::Seal ? 2:1;
        return std::min(Count-1,int((T+1.e-6)*.5));
    }
    void Cut(Phase Next)
    {
        Now=Next;T=0.;NextItem=Phase::Idle;
        if (Next==Phase::Stamp) {Marked=false;Early=false;Pull=0.;}
    }
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=49) return;
        Public=B.BothNamed;
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Answer:Seen ? Phase::Desk:Phase::Entry);
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:return I==1 ? Voice::Utug:Voice::Anton;
        case Phase::Read:return I ? Voice::Anton:Voice::Utug;
        case Phase::Case:case Phase::Seal:return I ? Voice::Utug:Voice::Anton;
        case Phase::Tape:return I ? Voice::Utug:Voice::Playback;
        case Phase::Stamp:return I ? Voice::None:Voice::Anton;
        case Phase::Miss:return Retry() ? Voice::None:Voice::Utug;
        case Phase::Answer:return I==4 ? Voice::Anton:I==1 ? (Pick==2 ? Voice::Anton:Voice::Tsarev):I==2 ? Voice::Anton:Voice::Utug;
        case Phase::Review:return Ready() ? Voice::None:Pick==2 ? Voice::Utug:Voice::Tsarev;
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
        case Voice::Playback:return "ЗАПИСЬ";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Entry:return !I ? "Утюг, закрой. Сквозит.":I==1 ? "Царь машину ставит.":"Успеешь и за него.";
        case Phase::Desk:return !Papers() ? "Проверь договор и футляр.":Stamped ? "Условие о простое у тебя.":"Лист без штрафа пока не заверен.";
        case Phase::Read:return !I ? "Простой — полтинник с нас?":"Хочешь иначе — подложи лист.";
        case Phase::Case:return !I ? "Диск оставь. Снимут копию.":"Без копии. При нас.";
        case Phase::Tape:return !I ? "Я и Утюг. Слышали? Оба.":"А тут один исполнитель.";
        case Phase::Stamp:return !I ? "Давай. Пока штамп в руке.":Marked ? "Лист под печатью.":Window() ? "Подложи лист.":"Не успел подложить лист.";
        case Phase::Miss:return "Мимо. Ещё разок?";
        case Phase::Seal:return !I ? "Ладно. Простой за мой счёт.":"Вот теперь по рукам.";
        case Phase::Choose:return "Царёв ещё во дворе. Решишь за него?";
        case Phase::Answer:
            if (!I) return Pick==1 ? "Царь! Тут и твоя подпись.":Pick==2 ? "За обоих отвечу.":"Слышал запись? Две строки.";
            if (I==1) return Pick==1 ? "Дай сначала прочту.":Pick==2 ? "Смотри. Я запомнил.":"А я думал, ты забыл.";
            if (I==2) return Stamped ? "Вика видит печать. Ноль.":"Вика вычтет за задержку.";
            if (I==4) return "После дела. В ДК прочтут.";
            return "А кто диск прочитает?";
        case Phase::Review:return Pick==2 ? "Царю я сам скажу.":"Сначала дело. Диск у нас.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E,bool AudioHold=false)
    {
        // При доигрывании речи часы могут стоять ровно один или несколько кадров.
        // Принимаем команду в очередь, оставляя время реплики без изменений.
        if (!Active() || !std::isfinite(Dt) || Dt<0. || (Dt==0. && !AudioHold)) return;
        if (Now==Phase::Desk)
        {
            if (Item(Key)!=Phase::Idle) {Cut(Item(Key));return;}
            if (!Key && E && Papers()) {Cut(Stamped ? Phase::Choose:Phase::Stamp);return;}
        }
        else if (Inspecting() && Item(Key)!=Phase::Idle)
            NextItem=Item(Key)==Now || Item(Key)==NextItem ? Phase::Idle:Item(Key);
        else if (Now==Phase::Stamp && !Key && E && !Marked && !Early)
        {
            if (Window()) {Marked=true;Pull=T;}
            else if (T<Start) Early=true;
        }
        else if (Now==Phase::Miss)
        {
            if (!Key && E) NextItem=Phase::Stamp;
            if (Key==1) NextItem=Phase::Choose;
            if (Key==2) NextItem=Phase::Desk;
        }
        else if (Now==Phase::Choose)
        {
            if (!Key && E) {Cut(Phase::Desk);return;}
            if (Key==1 || Key==2 || (Key==3 && Heard())) {Pick=Key;Cut(Phase::Answer);return;}
        }
        else if (Now==Phase::Review && Key==1) NextItem=Phase::Desk;
        const double Step=std::min(.1,Dt);
        Clock+=Step;T+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Entry && At>=6.) Cut(Phase::Desk);
        else if (Inspecting() && At>=4.)
        {
            Seen|=Now==Phase::Read ? 1:Now==Phase::Case ? 2:4;
            Cut(NextItem==Phase::Idle ? Phase::Desk:NextItem);
        }
        else if (Retry() && NextItem!=Phase::Idle) Cut(NextItem);
        else if (Ready() && NextItem==Phase::Desk) {Pick=0;Cut(Phase::Desk);}
        else if (Now==Phase::Stamp && At>=4.)
        {
            Stamped=Marked;Cut(Stamped ? Phase::Seal:Phase::Miss);
        }
        else if (Now==Phase::Seal && At>=4.) Cut(Phase::Choose);
        else if (Now==Phase::Answer && At>=10.) Cut(Phase::Review);
    }
};
}
