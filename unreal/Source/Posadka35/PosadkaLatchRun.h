// №44. Два коротких стука зовут друга. Промах не выбирает за игрока драку.
#pragma once
#include "PosadkaWallRun.h"
#include "PosadkaLatchTiming.h"

namespace PosadkaLatch
{
using PosadkaChapters::Reading;
using Foley::Event;
namespace Road=PosadkaMothersYard::Road;
using PosadkaMothersYard::Distance;
enum class Phase {Idle,Arrival,Choose,Replay,Warn,Wait,First,Miss,Second,Answer,Tray,Exit,Review};
enum class Voice {None,Utug,Tsarev,Viper,Neighbour,Dyusha,Mother};
struct Order
{
    // Сохраняем решение и завершённые действия. Ритмическую пару повторяем целиком.
    int Pick=0;
    bool Called=false;
    bool Active() const {return Pick!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==44 && Pick>=1 && Pick<=B.OptionsNow().Count() && (!Called || Pick==1);
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("K44/")+char('0'+Pick)+(Called ? "Y/":"N/")+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("K44/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || (S[5]!='Y' && S[5]!='N') || !R.Decode(S.substr(7))) return false;
            Next={S[4]-'0',S[5]=='Y'};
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
    bool Early=false,Assist=false,Fire=false,Neighbour=false,Edited=false,Honest=false;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Signal() const {return Now==Phase::Wait || Now==Phase::First || Now==Phase::Second;}
    bool Window() const {return Now==Phase::First && !Early && T+1.e-6>=.30 && T+1.e-6<.70;}
    bool Evidence() const {return Fire || Neighbour;}
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::First:case Phase::Second:return Event::Knock;
        case Phase::Miss:return Event::Miss;
        case Phase::Answer:return Pick==1 ? Event::Neighbours:Pick==2 ? Event::Fight:Event::Proof;
        case Phase::Tray:return Event::Tray;
        case Phase::Exit:return Event::Exit;
        default:return Event::Arrival;
        }
    }
    bool Audible() const
    {
        return Now==Phase::Arrival || Now==Phase::First || Now==Phase::Second || Now==Phase::Miss ||
            Now==Phase::Answer || Now==Phase::Tray || Now==Phase::Exit;
    }
    void Cut(Phase P){Now=P;T=0.;Early=false;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=44) return;
        Fire=B.Extra(34);Neighbour=B.NeighbourWitness();Edited=B.ShortCut;Honest=B.HonestWithMom();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(!Pick ? Phase::Arrival:Pick==1 && !Called ? Phase::Wait:Phase::Answer);
    }
    int Part() const
    {
        if (Now==Phase::Arrival || Now==Phase::Answer) return std::min(2,int((T+1.e-6)/2.));
        if (Now==Phase::Replay || Now==Phase::Tray || Now==Phase::Exit) return T+1.e-6>=2.;
        return 0;
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return !I ? Voice::Viper:I==1 ? Voice::Utug:Voice::Tsarev;
        case Phase::Replay:return !I ? Voice::Viper:Edited ? Voice::None:Voice::Dyusha;
        case Phase::Miss:return Voice::Tsarev;
        case Phase::Answer:
            if (Pick==1) return !I ? Voice::Tsarev:I==1 ? Voice::Neighbour:Voice::Viper;
            if (Pick==2) return !I ? Voice::Viper:I==1 ? Voice::Mother:Voice::Tsarev;
            return !I ? (Neighbour ? Voice::Neighbour:Voice::Utug):I==1 ? Voice::Viper:Voice::Mother;
        case Phase::Tray:return I ? Voice::Utug:Voice::Viper;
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
        case Voice::Viper:return "ВАЙПЕР";
        case Voice::Neighbour:return "СОСЕДКА";
        case Voice::Dyusha:return "ДЮША";
        case Voice::Mother:return "МАМА";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return !I ? "Ворота мои. Мать знает расценки.":
            I==1 ? "Она мне велела к смене открыть.":"Как на репе. Два коротких — зову ребят.";
        case Phase::Choose:return Evidence() ? "У Вайпера связка. У тебя есть свидетельство с пожара.":
            "У Вайпера связка от ворот. Как её вернуть?";
        case Phase::Replay:return !I ? "С неё за охрану. Потом ворота открою.":
            Edited ? "В копии на месте второго голоса пауза.":"Вайпер, я за свой бокс уже отдал.";
        case Phase::Warn:return "Мама услышит драку. Можно ещё остановиться.";
        case Phase::Wait:return Assist ? "Дай знак. Царёв поможет с ритмом.":"Два удара по металлу. Первый в любой момент.";
        case Phase::First:return "Ещё раз, в такт.";
        case Phase::Second:return "Два коротких.";
        case Phase::Miss:return "Один слышал. Давай вместе, как на саундчеке.";
        case Phase::Answer:
            if (Pick==1) return !I ? "Ребята, кто платит за эту охрану?":
                I==1 ? "Акт покажи. За что деньги взял?":"Да забирайте вы свои ключи.";
            if (Pick==2) return !I ? "Эй! Руки убрал!":I==1 ? "Сынок, хватит! Ты дома!":"Отпусти его. Мать на тебя смотрит.";
            return !I ? (Neighbour ? "Фургон твой. Вмятина с рукав.":"Ноль, три, пять. Вот твой голос на пожаре."):
                I==1 ? (Neighbour ? "Тихо. Я всё верну.":"А ну выключи. Я всё верну."):Neighbour ? "Садитесь. Чаю?":"Сын, оставь мне копию.";
        case Phase::Tray:return I ? "Красная бирка. Мамин почерк.":Pick==2 ? "На, только отойди.":"В лотке. Все три.";
        case Phase::Exit:return Pick==2 ? (I ? "Я с тобой. Погнали за замком.":"Не так я хотел вернуться."):
            I ? (Honest ? "Наш. Ты его в детстве придумал.":"Я подожду у машины."):
            Honest ? "Мама узнала твой бит.":"Зря я ей про вахту. Поговорю.";
        case Phase::Review:return Pick==2 ? "Драка. Мама меняет замок.":
            Pick==1 ? "Соседи подтвердят, что слышали.":Neighbour ? "Соседка опознала фургон.":"Мама получит копию записи.";
        default:return "";
        }
    }
    void Choose(){Pick=0;Called=Assist=false;Cut(Phase::Choose);}
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Choose)
        {
            if (Key==1) {Pick=1;Cut(Phase::Wait);return;}
            if (Key==2) {Cut(Phase::Warn);return;}
            if (Key==3 && Evidence()) {Pick=3;Cut(Phase::Answer);return;}
            if (!Key && E) {Cut(Phase::Replay);return;}
        }
        if ((Now==Phase::Warn || Now==Phase::Wait || Now==Phase::Review) && Key==1)
            {Choose();return;}
        if (Now==Phase::Warn && !Key && E && T+1.e-6>=.8) {Pick=2;Cut(Phase::Answer);return;}
        if (Now==Phase::Miss)
        {
            using Line=PosadkaChapters::RetryLine;
            const auto Next=Retry.Read(T+std::min(.1,Dt),Key,E,true,Line::WorkshopMs);
            if (Next==Line::Action::Change) {Choose();return;}
            if (Next!=Line::Action::None) {Assist=Next==Line::Action::Assist;Cut(Phase::Wait);return;}
        }
        if (Now==Phase::Wait && !Key && E) {Cut(Phase::First);return;}
        if (Now==Phase::First && !Assist && E && !Early)
        {
            if (Window()) {Called=true;Cut(Phase::Second);return;}
            // Даже быстрый двойной щелчок даёт услышать и увидеть первый удар.
            Early=true;
        }
        const double Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        const double At=T+1.e-6;
        if (Now==Phase::Arrival && At>=6.) Choose();
        else if (Now==Phase::Replay && At>=4.) Choose();
        else if (Now==Phase::First && Assist && At>=.5) {Called=true;Cut(Phase::Second);}
        else if (Now==Phase::First && (At>=.7 || (Early && At>=.30))) Cut(Phase::Miss);
        else if (Now==Phase::Second && At>=.7) Cut(Phase::Answer);
        else if (Now==Phase::Answer && At>=6.) Cut(Phase::Tray);
        else if (Now==Phase::Tray && At>=4.) Cut(Phase::Exit);
        else if (Now==Phase::Exit && At>=4.) Cut(Phase::Review);
    }
};
}
