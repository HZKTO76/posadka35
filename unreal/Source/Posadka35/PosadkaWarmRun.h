// №37. В журнале остаётся решение Царёва. Каждый диалог допускает
// переигровку, а после промаха друг может подстраховать без таймера.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaWarmRoad.h"
#include <algorithm>

namespace PosadkaWarm
{
using PosadkaChapters::Reading;
inline double Distance(double X,double Y){return std::hypot(Road::Bay.X-X,Road::Bay.Y-Y);}
struct Order
{
    int Pick=0;
    bool Active() const {return Pick>0 && Pick<=3;}
    std::string Save(const Reading& B,const std::string& Previous) const
    {
        if (B.Page!=37 || !Active() || Pick>B.OptionsNow().Count()) return Previous;
        return std::string("K37/")+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Order Next;
        if (S.starts_with("K37/"))
        {
            Reading R;
            if (S.size()<7 || S[4]<'1' || S[4]>'3' || S[5]!='/' ||
                !R.Decode(S.substr(6)) || R.Page!=37 || S[4]-'0'>R.OptionsNow().Count()) return false;
            Next.Pick=S[4]-'0';B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};
enum class Phase {Idle,Arrival,Debt,Choose,Wait,Miss,Reply,Sketch,Read,Review,
                  Greeting,Unbox,Ponder,Vow,Call,Squint,Edit,TakeOne,Watch};
enum class Voice {None,Tsarev,Utug,Kasper};
enum class Event {Train,Tea,Cancel,Beat,Miss,Paper,Pen,Reveal,
                  Greeting,Unbox,Vow,Call,Squint,TakeOne,Erase,Watch};
struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.;
    int Pick=0,Hits=0,Past=0,Poster=0;
    bool Assist=false;
    // Не записываем решение, пока не закончился просмотр. В старом
    // слоте K37 затем останется та же задача, что при прямом выборе.
    int Draft=0;
    bool Filming() const {return Now>=Phase::Greeting && Now<=Phase::Watch;}
    float SpeechTime() const
    {
        const double Start=Now==Phase::Unbox && T>=2.6 ? 2.6:Now==Phase::Ponder ? .55:
            Now==Phase::Call ? 1.10:.08;
        return float(T-Start);
    }
    float SpeechLength() const
    {
        return Now==Phase::Unbox ? 2.4f:Now==Phase::Call ? 1.98f:
            Now==Phase::Vow ? 3.f:Now==Phase::TakeOne ? 3.52f:3.12f;
    }
    bool Active() const {return Now!=Phase::Idle;}
    bool CanJoin() const {return Past!=2;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.85;}
    int Need() const {return Pick==3 ? 2:1;}
    double Centre() const {return Pick==1 ? 2.7:Pick==2 ? 1.2:Hits==0 ? 1.:2.5;}
    double Radius() const {return Pick==1 ? .9:Pick==2 ? .4:.25;}
    bool Window() const
    {
        return Now==Phase::Wait && Hits<Need() &&
            (Assist || (T+1.e-6>=Centre()-Radius() && T+1.e-6<Centre()+Radius()));
    }
    bool Audible() const
    {
        if (Filming()) return Now!=Phase::Ponder && Now!=Phase::Edit;
        return Now==Phase::Arrival || Now==Phase::Wait || Now==Phase::Miss ||
            Now==Phase::Reply || Now==Phase::Sketch || Now==Phase::Read;
    }
    Event Sound() const
    {
        if (Now==Phase::Greeting) return Event::Greeting;
        if (Now==Phase::Unbox) return Event::Unbox;
        if (Now==Phase::Vow) return Event::Vow;
        if (Now==Phase::Call) return Event::Call;
        if (Now==Phase::Squint) return Event::Squint;
        if (Now==Phase::TakeOne) return Draft==1 ? Event::Erase:Event::TakeOne;
        if (Now==Phase::Watch) return Event::Watch;
        if (Now==Phase::Wait) return Pick==1 ? Event::Tea:Pick==2 ? Event::Cancel:Event::Beat;
        if (Now==Phase::Miss) return Event::Miss;
        if (Now==Phase::Reply) return Event::Paper;
        if (Now==Phase::Sketch) return Event::Pen;
        if (Now==Phase::Read) return Event::Reveal;
        return Event::Train;
    }
    void Cut(Phase Next){Now=Next;T=0.;}
    void Start(int Choice,bool Help=false)
    {
        if (Choice<0 || Choice>(CanJoin() ? 3:2)) return;
        Pick=Choice;Hits=0;Assist=Help;
        Cut(Pick ? Phase::Wait:Phase::Choose);
    }
    void Begin(const Reading& B,const Order& O)
    {
        *this={};
        if (B.Page!=37) return;
        Past=B.Choice[2];Poster=!B.First(36) ? 2:B.Choice[35]==2 ? 3:1;
        if (O.Active() && O.Pick<=B.OptionsNow().Count()) Start(O.Pick);
        else Cut(Phase::Arrival);
    }
    Voice Speaker() const
    {
        switch (Now)
        {
        case Phase::Greeting:case Phase::Ponder:case Phase::TakeOne:return Voice::Tsarev;
        case Phase::Unbox:return T<2.6 ? Voice::Tsarev:Voice::Utug;
        case Phase::Vow:case Phase::Call:return Voice::Utug;
        case Phase::Arrival:case Phase::Choose:return Voice::Tsarev;
        case Phase::Debt:case Phase::Reply:case Phase::Sketch:return Voice::Kasper;
        case Phase::Miss:case Phase::Read:return Voice::Utug;
        case Phase::Review:return Voice::Tsarev;
        default:return Voice::None;
        }
    }
    bool KasperSpeaks() const {return Speaker()==Voice::Kasper;}
    const char* Who() const
    {
        if (Now==Phase::Watch) return T>=.12 && T<2.9 ? "БПАН":"";
        if (Now==Phase::Edit) return "МОНТАЖ";
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Kasper:return "КАСПЕР";
        default:return "";
        }
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Greeting:return "Охаёшечки, даттебаёшечки!";
        case Phase::Unbox:return T<2.6 ? "Мразота моя, опять заела?" : "Я ж тебе корочку берегла…";
        case Phase::Ponder:return "Высокая кухня. А посадка низкая.";
        case Phase::Vow:return "За грязнульками в клуб? Никогда!";
        case Phase::Call:return "Ань, везу ромашки!";
        case Phase::Squint:return "";
        case Phase::Edit:return "Звонок попал в дубль. Что оставить?";
        case Phase::TakeOne:return Draft==1 ? "Всё стёр. Каспер, ставь чайник.":
            Draft==2 ? "В возврат идёт только брак корзины.":
            "Только шумы. Каспер, запишем бит?";
        case Phase::Watch:return T<.12 ? "" : T<1.48 ? "Почём ромашки?" :
            T<2.90 ? "Сообщение удалено" : "";
        case Phase::Arrival:return Poster==2 ? "Каспер, ты зачем на нашей афише меню написал?":
            Poster==3 ? "Ищу на фото тачку. А там ты у ларька.":
            "Бпанчик выиграл съёмку. А в кадре ты с шаурмой.";
        case Phase::Debt:return Past==2 ? "Опять за долгом? Я тут уже восемь тысяч должен.":
            Past==3 ? "Слышишь гудок? Восемь тысяч я тут уже проел.":
            "Ты меня прикрыл. А я опять в долг. Восемь тысяч.";
        case Phase::Choose:return "Этот заказ ещё можно снять. Решать тебе.";
        case Phase::Wait:return Assist ? "Утюг держит очередь. Действуй, когда готов.":
            Pick==1 ? "Дождись тишины и предложи чаю":
            Pick==2 ? "Сними заказ до второго звонка":
            Hits ? "На втором хлопке включи запись":"Поймай первый хлопок";
        case Phase::Miss:return "Я попрошу подождать. Давай вместе, брат.";
        case Phase::Reply:return Pick==1 ? "Чаю. Тут за ним хозяйка с рынка ходит. С термосом.":
            Pick==2 ? "Отменили. А это чей возврат? Халифакс… Знакомо.":
            "Писать звуки для твоих треков? Я с вами.";
        case Phase::Sketch:return "Птичка с вашей бронзы! У них такая над дверью.";
        case Phase::Read:return Pick==1 ? "Пускай хозяйка сама скажет, где видела птицу.":
            Pick==2 ? "Оставь оба чека. И наш, и того эксперта.":
            "Каспер, запиши, как у рынка автобус тормозит.";
        case Phase::Review:return Pick==3 ? "Завтра на рынок. Микрофон тебе, ключи Утюгу.":
            "Бери чай, пока тёплый. До рынка подбросим.";
        default:return "";
        }
    }
    static double Duration(Phase P)
    {
        switch (P)
        {
        case Phase::Greeting:return 3.6;
        case Phase::Unbox:return 5.2;
        case Phase::Ponder:case Phase::TakeOne:return 3.8;
        case Phase::Vow:case Phase::Call:return 3.2;
        case Phase::Squint:return 2.35;
        case Phase::Watch:return 4.6;
        default:return 0.;
        }
    }
    void Advance(double Dt,int Choice,bool E)
    {
        if (!Active() || !std::isfinite(Dt) || Dt<=0.) return;
        if (Now==Phase::Choose && E && !Choice) {Draft=0;Cut(Phase::Greeting);return;}
        if (Now==Phase::Edit)
        {
            if (!E && Choice>0 && Choice<=(CanJoin() ? 3:2))
            {
                Draft=Choice;Cut(Phase::TakeOne);return;
            }
        }
        if (Now==Phase::Choose && Choice) {Start(Choice);return;}
        if (Now==Phase::Miss || Now==Phase::Review)
        {
            if (Choice==1) {Start(0);return;}
            if (Now==Phase::Miss && (Choice==2 || E)) {Start(Pick,Choice==2);return;}
        }
        if (Now==Phase::Wait && E)
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            if (++Hits==Need()) {Cut(Phase::Reply);return;}
        }
        const auto Step=std::min(.1,Dt);
        T+=Step;Clock+=Step;
        if (Filming())
        {
            // Кнопки во время съёмки не могут пройти в следующее окно E.
            const double Span=Duration(Now);
            if (Span>0. && T+1.e-6>=Span)
            {
                if (Now==Phase::Watch) Start(Draft);
                else Cut(Phase(int(Now)+1));
            }
            return;
        }
        if (Now==Phase::Arrival && T+1.e-6>=3.2) Cut(Phase::Debt);
        else if (Now==Phase::Debt && T+1.e-6>=3.4) Cut(Phase::Choose);
        else if (Now==Phase::Wait && !Assist && T+1.e-6>=Centre()+Radius()) Cut(Phase::Miss);
        else if (Now==Phase::Reply && T+1.e-6>=3.2) Cut(Phase::Sketch);
        else if (Now==Phase::Sketch && T+1.e-6>=3.2) Cut(Phase::Read);
        else if (Now==Phase::Read && T+1.e-6>=3.) Cut(Phase::Review);
    }
};
}
