// №42 «Мам, это я». Утюг действует сам. Царёв не отвечает за друга.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaRetryLine.h"
#include "PosadkaLetterRoad.h"
#include "PosadkaLetterTiming.h"
#include <algorithm>
#include <cmath>

namespace PosadkaMothersYard
{
using PosadkaChapters::Reading;
using Foley::Event;
inline double Distance(double X,double Y){return std::hypot(Road::Yard.X-X,Road::Yard.Y-Y);}
enum class Phase {Idle,Arrival,Lift,Pin,Miss,Open,Ask,Choose,Talk,Key,Leave,Review};
enum class Voice {None,Utug,Tsarev,Mother};
struct Order
{
    int Pick=0,Done=0;
    bool Active() const {return Done!=0;}
    bool Valid(const Reading& B) const
    {
        return B.Page==42 && Done>=1 && Done<=2 && Pick>=0 && Pick<=B.OptionsNow().Count() &&
            (!Pick || Done==2);
    }
    bool operator==(const Order&) const=default;
    std::string Save(const Reading& B,const std::string& Prior) const
    {
        if (!Valid(B)) return Prior;
        return std::string("Y42/")+char('0'+Done)+char('0'+Pick)+"/"+B.Encode();
    }
    template<class Prior,class... Rest>
    bool Load(std::string_view S,Reading& B,Prior& P,Rest&... Older)
    {
        Order Next;
        if (S.starts_with("Y42/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || !R.Decode(S.substr(7))) return false;
            Next={S[5]-'0',S[4]-'0'};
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
    PosadkaChapters::RetryLine Retry;
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Pressed=0.;
    bool Assist=false,Hit=false,Fire=false,Joint=false,Foyer=false;
    int Methods=0;
    Order Progress() const {return *this;}
    bool Active() const {return Now!=Phase::Idle;}
    bool Ready() const {return Now==Phase::Review && T+1.e-6>=.8;}
    bool Fixing() const {return Now==Phase::Lift || Now==Phase::Pin;}
    Event Sound() const
    {
        switch (Now)
        {
        case Phase::Lift:return Event::Lift;
        case Phase::Pin:return Event::Pin;
        case Phase::Miss:return Event::Miss;
        case Phase::Open:return Event::Open;
        case Phase::Ask:return Event::Ask;
        case Phase::Talk:return Pick==3 ? Event::Read:Pick==2 ? Event::Shift:Event::Truth;
        case Phase::Key:return Event::Key;
        case Phase::Leave:return Event::Leave;
        default:return Event::Arrival;
        }
    }
    bool Audible() const {return Active() && Now!=Phase::Choose && Now!=Phase::Review;}
    double CueTime() const {return Foley::CueMs(Sound())*.001;}
    bool Window() const
    {
        const double D=T+1.e-6-CueTime();
        return Fixing() && !Hit && (Assist || (D>=-.25 && D<.35));
    }
    void Cut(Phase P){Now=P;T=0.;Hit=false;Pressed=0.;}
    void Begin(const Reading& B,const Order& Saved)
    {
        *this={};
        if (B.Page!=42) return;
        Joint=B.JointCall;Foyer=B.First(41);Fire=B.Extra(34);
        Methods=B.OptionsNow().Count();
        if (Saved.Valid(B)) static_cast<Order&>(*this)=Saved;
        Cut(Pick ? Phase::Talk:Done==2 ? Phase::Open:Done==1 ? Phase::Pin:Phase::Arrival);
    }
    const char* Method(int I) const
    {
        if (I==1) return "Сказать правду о колонии";
        if (I==2) return "Сослаться на вахту";
        return Joint && I==3 ? "Прочитать письмо вместе с Царёвым":"";
    }
    int Part() const
    {
        if (Now==Phase::Talk) return std::min(Pick==3 ? 3:2,int((T+1.e-6)/2.));
        if (Now==Phase::Arrival || Now==Phase::Key) return T+1.e-6>=2.;
        if (Now==Phase::Open || Now==Phase::Leave) return T+1.e-6>=1.6;
        return 0;
    }
    Voice Speaker() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return I ? Voice::Utug:Voice::Tsarev;
        case Phase::Miss:case Phase::Ask:return Voice::Mother;
        case Phase::Open:return I ? Voice::Utug:Voice::Tsarev;
        case Phase::Talk:
            if (Pick==3) return !I ? Voice::Tsarev:I==3 ? Voice::Mother:Voice::Utug;
            return I==1 ? Voice::Mother:Voice::Utug;
        case Phase::Key:return I && Fire && Pick==3 ? Voice::Tsarev:Voice::Mother;
        case Phase::Leave:return I ? Voice::Tsarev:Voice::Utug;
        default:return Voice::None;
        }
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Voice::Tsarev:return "ЦАРЁВ";
        case Voice::Utug:return "УТЮГ";
        case Voice::Mother:return "МАМА";
        default:return "";
        }
    }
    const char* Line() const
    {
        const int I=Part();
        switch (Now)
        {
        case Phase::Arrival:return !I ? (Joint ? "Обещал привезти. Привёз.":"Два коротких. Как дома.") :
            Foyer ? "Мам! Мы к тебе на чай.":"Мам, это я. Слышала нас?";
        case Phase::Lift:return Hit ? "Держу. Давай вторую." : "Приподними калитку за скобу";
        case Phase::Pin:return Hit ? "Сел на место." : "Вставь палец в верхнюю петлю";
        case Phase::Miss:return "Опять один тянешь. Скажи, когда держать.";
        case Phase::Open:return I ? "Царь, это не на трек.":"Петля как малый барабан.";
        case Phase::Ask:return "Я не спрашиваю, где был. Почему мне не сказал?";
        case Phase::Choose:return "Мама положила на стол письма.";
        case Phase::Talk:
            if (Pick==1) return !I ? "Мам, я сидел.":I==1 ? "Я знаю, сын. С первого дня.":"Стыдно было, мам.";
            if (Pick==2) return !I ? "На вахте был. Связи нет.":I==1 ? "На вахте штамп колонии ставят?":"Мам, ну зачем ты их хранишь?";
            return !I ? "Харовск. До востребования.":I==1 ? "«Мам, калитку не меняй.":I==2 ?
                "Я её сам поправлю».":"Я потому и не меняла.";
        case Phase::Key:
            if (!I) return "Это от бокса. Вайпер унёс связку.";
            return Fire && Pick==3 ? "На конверте 035. Кто привозил почту?":"А от ворот? В шесть первая машина.";
        case Phase::Leave:return !I ? "К смене откроем, мам.":Pick==2 ? "Письма забери. Я у машины.":"У бокса постою. Послушаю.";
        case Phase::Review:return Pick==3 ? "Царёв прочёл адрес. Остальное Утюг сказал сам.":
            Pick==2 ? "Мама не поверила в вахту.":"Утюг рассказал Маме правду.";
        default:return "";
        }
    }
    void Advance(double Dt,int Key,bool E)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Fixing() && !Hit && E)
        {
            if (!Window()) {Cut(Phase::Miss);return;}
            Hit=true;Pressed=T;
        }
        const auto DtStep=std::min(.1,Dt);
        if (Now==Phase::Miss)
        {
            using Action=PosadkaChapters::RetryLine::Action;
            const auto Next=Retry.Read(T+DtStep,Key,E,false);
            if (Next!=Action::None)
            {
                Assist=Next==Action::Assist;
                Cut(Done ? Phase::Pin:Phase::Lift);return;
            }
        }
        if (Now==Phase::Choose && Key>=1 && Key<=Methods)
        {
            Pick=Key;Cut(Phase::Talk);return;
        }
        if (Now==Phase::Review && Key==1) {Pick=0;Cut(Phase::Choose);return;}
        T+=DtStep;Clock+=DtStep;
        const double At=T+1.e-6;
        if (Now==Phase::Arrival && At>=4.) Cut(Phase::Lift);
        else if (Fixing())
        {
            if (!Hit && !Assist && At>=CueTime()+.35) Cut(Phase::Miss);
            else if (Hit && At>=Pressed+.75 && (Assist || At>=CueTime()+1.1))
            {
                ++Done;Cut(Done==1 ? Phase::Pin:Phase::Open);
            }
        }
        else if (Now==Phase::Open && At>=3.2) Cut(Phase::Ask);
        else if (Now==Phase::Ask && At>=3.6) Cut(Phase::Choose);
        else if (Now==Phase::Talk && At>=(Pick==3 ? 8.:6.)) Cut(Phase::Key);
        else if (Now==Phase::Key && At>=4.) Cut(Phase::Leave);
        else if (Now==Phase::Leave && At>=3.2) Cut(Phase::Review);
    }
};
}
