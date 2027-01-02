// №38 «По чеку». Игровое время. Промах не засчитывает договорённость.
// Битовая маска хранит только осмотренные вывески. Позиция камеры не сохраняется.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaMarketRoad.h"
#include <algorithm>

namespace PosadkaMarket
{
using PosadkaChapters::Reading;
inline double Distance(double X,double Y){return std::hypot(Road::Bay.X-X,Road::Bay.Y-Y);}
enum class Event {Market,Thermos,Till,Bus,Fish,Bird,Anchor,Wrong,Buzzer,Knock,Line,Stamp,Ident,Promise};
enum class Phase {Idle,Arrival,Clue,Search,Inspect,Wrong,Choose,Buzzer,Miss,Knock,Request,Line,Deal,Review};
enum class Voice {None,Tsarev,Utug,Owner};
struct Order
{
    int Seen=0,Pick=0;
    bool Active() const {return Seen>0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==38 && Seen>0 && Seen<=7 && Pick>=0 && Pick<=B.OptionsNow().Count() &&
            (!Pick || (Seen&2)) && (Pick!=3 || Seen==7);
    }
    std::string Save(const Reading& B,const std::string& Previous) const
    {
        return Valid(B) ? std::string("M38/")+char('0'+Seen)+char('0'+Pick)+"/"+B.Encode():Previous;
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Order Next;
        if (S.starts_with("M38/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || !R.Decode(S.substr(7))) return false;
            Next={S[4]-'0',S[5]-'0'};
            if (!Next.Valid(R)) return false;
            B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};
struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,SignAt=0.;
    int Seen=0,Focus=0,Pick=0,Clue=0;
    bool Partner=false,Assist=false,GuestPoster=false,ReplaySign=false;
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.85;}
    bool Window() const {return Now==Phase::Buzzer && (Assist || (T+1.e-6>=2.1 && T+1.e-6<3.5));}
    bool Has(int N) const {return N>=1 && N<=3 && (Seen&(1<<(N-1)))!=0;}
    bool Trio() const {return Seen==7 && Clue==3;}
    bool Inspected() const {return Now==Phase::Inspect && T+1.e-6>=.60;}
    // Сначала даём отзвучать всем 1800 мс из Foley::Detail::Sign.
    // Повтор не прерывает осмотр и не отправляет камеру обратно в начало плана.
    bool CanReplaySign() const {return Now==Phase::Inspect && T+1.e-6>=SignAt+1.8;}
    Voice Lead() const {return Partner ? Voice::Utug:Voice::Tsarev;}
    Voice Friend() const {return Partner ? Voice::Tsarev:Voice::Utug;}
    Order Progress() const {return {Seen,Pick};}
    void Cut(Phase Next){Now=Next;T=0.;}
    void Begin(const Reading& B,const Order& Saved,bool Utug)
    {
        *this={};
        if (B.Page!=38) return;
        Partner=Utug;Clue=B.Choice[37];GuestPoster=B.First(36);
        if (Saved.Valid(B)) {Seen=Saved.Seen;Pick=Saved.Pick;}
        Cut(Pick ? Phase::Buzzer:Seen ? Phase::Search:Phase::Arrival);
    }
    bool Audible() const
    {
        return Now!=Phase::Idle && Now!=Phase::Search && Now!=Phase::Choose && Now!=Phase::Review;
    }
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Clue:return Clue==1 ? Event::Thermos:Clue==2 ? Event::Till:Event::Bus;
        case Phase::Inspect:return Focus==1 ? Event::Fish:Focus==2 ? Event::Bird:Event::Anchor;
        case Phase::Wrong:case Phase::Miss:return Event::Wrong;
        case Phase::Buzzer:return Event::Buzzer;
        case Phase::Knock:return Event::Knock;
        case Phase::Line:case Phase::Request:return Event::Line;
        case Phase::Deal:return Pick==3 ? Event::Ident:Pick==2 ? Event::Stamp:Event::Promise;
        default:return Event::Market;
        }
    }
    Voice Speaker() const
    {
        switch (Now)
        {
        case Phase::Arrival:case Phase::Inspect:return Lead();
        case Phase::Clue:case Phase::Wrong:case Phase::Miss:return Friend();
        case Phase::Choose:case Phase::Deal:return Voice::Tsarev;
        case Phase::Request:case Phase::Review:return Voice::Utug;
        case Phase::Line:return Voice::Owner;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Owner:return "ХОЗЯЙКА";
        default:return "";
        }
    }
    const char* Hint() const
    {
        return Clue==1 ? "Термос с вмятиной. Она за чаем сюда ходит.":
            Clue==2 ? "На возврате Халифакса тот же номер кассы.":
            "Каспер прислал тормоза автобуса. Слышишь звон?";
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Arrival:
            if (!GuestPoster) return Partner ? "На афише мы. А лавка где, брат?" :
                "Меню на афише, птица на чеке. Каспер…";
            return Partner ? "Дай чек. Я тут три двери слышу." : "Чек выцвел. Клюв ещё видно. И волну.";
        case Phase::Clue:return Hint();
        case Phase::Search:return Partner ? "Сравни звон вывесок с подсказкой друга.":
            "Сравни вывески с рисунком Каспера.";
        case Phase::Inspect:
            if (Focus==1) return Partner ? "Дробь, как цепь по борту." : "Развилка над волной. Хвост?";
            if (Focus==3) return Partner ? "Тяжёлый гул, будто в порту." : "Кольцо и два крюка. Похоже на якорь.";
            if (Partner) return Clue==3 ? "Вот этот звон и попал на запись!" : "Тонкий звон. А над волной крылья.";
            return Clue==1 ? "Смотри, термос в окне. И клюв налево!" :
                Clue==2 ? "Под птицей касса ноль два. Наш номер." : "Клюв влево, крыло вверх. Как на бронзе.";
        case Phase::Wrong:return Focus==1 ? "Тут рыбу коптят. Пошли дальше." : "Тут снасти, брат. Ищем птицу.";
        case Phase::Choose:return "Сколько за птицу, спросишь ты. Про БПАН я сам.";
        case Phase::Buzzer:return Assist ? "Друг держит связь. Ответь в удобный момент.":
            Partner ? "Дождись чистого гудка и ответь хозяйке." : "Дай Утюгу знак после помех.";
        case Phase::Miss:return Partner ? "Не спеши. Я придержу кнопку." : "Брат, дай я сам вызов подержу.";
        case Phase::Knock:return "Связь есть";
        case Phase::Request:return Pick==1 ? "У нас зимородок из бронзы. До скольких вы?" :
            Pick==2 ? "Птица как у вас. Дадите оценку на бумаге?" :
            "Дадите записать звон? Царёв сделает вам отбивку.";
        case Phase::Line:return Pick==2 ? "Знак судоходного дома. Выкуплю до шести. Дам копию." :
            Pick==3 ? "Записывай. Птица судоходного дома? До шести куплю." :
            "Это знак судоходного дома. До шести принесёте, куплю.";
        case Phase::Deal:return Pick==2 ? "Печать? Мы ж птицу не показали!" :
            Pick==3 ? "Три звука, один бит. Оставь мне и чистый дубль." :
            "Бронза в Читырке. До шести успеем.";
        case Phase::Review:
            if (Pick==3) return GuestPoster ? "Бпанчика сняли. Каспера в титры, брат." :
                "Мы на афише. А под битом пиши «Каспер».";
            if (Pick==2 && Clue==2) return "Сверим с возвратом Халифакса. Бери птицу.";
            return "Я подожду у двери. Давай за птицей, брат.";
        default:return "";
        }
    }
    void Advance(double Dt,int Choice,bool Act)
    {
        ReplaySign=false;
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        if (Now==Phase::Search || Now==Phase::Inspect)
        {
            if (Choice>=1 && Choice<=3 && (Now==Phase::Search || Choice!=Focus))
            {
                Focus=Choice;SignAt=0.;ReplaySign=true;Cut(Phase::Inspect);return;
            }
            if (!Act && Choice==Focus && CanReplaySign())
            {
                SignAt=T;ReplaySign=true;
            }
            if (Act && Now==Phase::Search) {Cut(Phase::Clue);return;}
            if (Act && Inspected()) {Cut(Focus==2 ? Phase::Choose:Phase::Wrong);return;}
        }
        if (Now==Phase::Choose)
        {
            if (Act) {Cut(Phase::Search);return;}
            if (Choice>=1 && Choice<=(Trio() ? 3:2))
            {
                Pick=Choice;Assist=false;Cut(Phase::Buzzer);return;
            }
        }
        if (Now==Phase::Buzzer && Act) {Cut(Window() ? Phase::Knock:Phase::Miss);return;}
        if (Now==Phase::Miss || Now==Phase::Review)
        {
            if (Choice==1) {Pick=0;Assist=false;Cut(Phase::Choose);return;}
            if (Now==Phase::Miss && (Choice==2 || Act)) {Assist=Choice==2;Cut(Phase::Buzzer);return;}
        }
        const auto Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        if (Inspected()) Seen|=1<<(Focus-1);
        if (Now==Phase::Arrival && T+1.e-6>=3.2) Cut(Phase::Clue);
        else if (Now==Phase::Clue && T+1.e-6>=2.7) Cut(Phase::Search);
        else if (Now==Phase::Wrong && T+1.e-6>=1.8) Cut(Phase::Search);
        else if (Now==Phase::Buzzer && !Assist && T+1.e-6>=3.5) Cut(Phase::Miss);
        else if (Now==Phase::Knock && T+1.e-6>=1.2) Cut(Phase::Request);
        else if (Now==Phase::Request && T+1.e-6>=3.2) Cut(Phase::Line);
        else if (Now==Phase::Line && T+1.e-6>=3.4) Cut(Phase::Deal);
        else if (Now==Phase::Deal && T+1.e-6>=2.8) Cut(Phase::Review);
    }
};
}
