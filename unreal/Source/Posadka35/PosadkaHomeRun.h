// №34 «Не глуши». Место первой остановки задано звонком из №19.
// В журнале сохраняется только состоявшийся запуск. Встречу можно переиграть.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaHomeRoad.h"
#include "PosadkaHomeTiming.h"
#include <algorithm>

namespace PosadkaHome
{
using PosadkaChapters::Reading;
using Foley::Event;
constexpr double Radius=.22;
inline bool Lit(double T,Event E)
{
    const double At=.001*Foley::CueMs(E);
    return At>0. && T+1.e-6>=At-Radius && T+1.e-6<At+Radius;
}

struct Drive
{
    int Fired=0; // 1 самостоятельно, 2 после передачи руля другу
    bool Turning=false,Stalled=false;
    double T=0.;
    bool Active() const {return Fired || Turning || Stalled;}
    bool Ash(const Reading& B) const {return !Fired && !B.First(19);}
    Road::Point Target(const Reading& B) const {return Ash(B) ? Road::Ash:Road::Roma;}
    const char* Name(const Reading& B) const {return Ash(B) ? "Пепелище":"Двор Ромы";}
    double Distance(const Reading& B,double X,double Y) const
    {
        const auto P=Target(B);
        return std::hypot(P.X-X,P.Y-Y);
    }
    void Begin(){Turning=true;Stalled=false;T=0.;}
    void Turn(double Dt,bool Act)
    {
        if (!Turning || !std::isfinite(Dt) || Dt<=0.) return;
        if (!Act) T+=std::min(.1,Dt);
        if (Act || T+1.e-6>=.001*Foley::CueMs(Event::Start)+Radius)
        {
            Turning=false;
            Fired=Act && Lit(T,Event::Start) ? 1:0;
            Stalled=!Fired;T=0.;
        }
    }
    std::string Save(const Reading& B,const std::string& Previous) const
    {
        return B.Page==34 && Fired ? std::string("H34/")+char('0'+Fired)+"/"+B.Encode():Previous;
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Drive Next;
        if (S.starts_with("H34/"))
        {
            Reading R;
            if (S.size()<7 || (S[4]!='1' && S[4]!='2') || S[5]!='/' ||
                !R.Decode(S.substr(6)) || R.Page!=34) return false;
            Next.Fired=S[4]-'0';B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};

enum class Phase { Idle,Arrival,Reply,Keys,Plan,Listen,Miss,Match,Report,Welcome,Review };
enum class Role { Tsarev,Utug,Roma,Host };
struct Scene
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Debt=0.;
    int Choice=0;
    bool Help=false,Rescue=false,Voice=false,Found=false,Wrong=false;
    // Подсказка к предложению Данка в №35. При перезапуске читаем те же
    // два решения, что открывают третью доставку, без нового поля в книге.
    bool Pair=false,Rethink=false;
    bool Active() const {return Now!=Phase::Idle;}
    void Cut(Phase P){Now=P;Debt=T=0.;}
    void Begin(const Reading& B,int Fired)
    {
        *this={};
        if (B.Page!=34 || (Fired!=1 && Fired!=2)) return;
        Help=Fired==2;Rescue=B.Extra(20);Voice=B.FireLead();Found=B.First(19);
        Pair=B.Relay32 && B.Extra(33);
        Cut(Phase::Arrival);
    }
    Event Cue() const
    {
        if (Now==Phase::Keys) return Event::Keys;
        if (Now==Phase::Listen) return Choice==1 ? Event::Demo:Choice==2 ? Event::Neighbor:Event::Tape;
        if (Now==Phase::Miss) return Event::Miss;
        if (Now==Phase::Welcome) return Event::Sofa;
        return Event::Arrival;
    }
    bool Audible() const
    {
        return Now==Phase::Arrival || Now==Phase::Keys || Now==Phase::Listen ||
               Now==Phase::Miss || Now==Phase::Welcome;
    }
    bool Window() const {return Now==Phase::Listen && Lit(T,Cue());}
    Role Speaker() const
    {
        if (Now==Phase::Welcome) return Role::Host;
        if (Now==Phase::Review) return Role::Roma;
        if (Now==Phase::Reply || Now==Phase::Plan || Now==Phase::Miss ||
            (Now==Phase::Report && Choice==1)) return Role::Utug;
        return Role::Tsarev;
    }
    const char* Who() const
    {
        switch (Speaker())
        {
        case Role::Host:return "ШАЛАВА";
        case Role::Roma:return "РОМА";
        case Role::Utug:return "УТЮГ";
        default:return "ЦАРЁВ";
        }
    }
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Arrival:return Found ? "Рома даже дворники поднял. Как я просил.":
            "Вся в золе. А под козырьком твоя демка.";
        case Phase::Reply:return Help ? "Вдвоём завели. Теперь, брат, не глуши.":
            "Не глуши. Она твой голос с пол-оборота узнаёт.";
        case Phase::Keys:return Pair ? "Синие Данку. Помнишь, как стучал?":
            "Синие Данку. Наши с цифрой 35. Помнишь?";
        case Phase::Plan:return Rethink ? "Ладно, брат. Давай по-другому.":
            Pair ? "Два его, третий наш. Спрошу у него про стойки.":
            "Ты сам выбил. На первой сходке у ДК.";
        case Phase::Listen:return Choice==1 ? "Убавь верх. Сейчас Рома узнает бас.":
            Choice==2 ? "У соседки свет. Верну ей запасной.":
            "Сними бит. Между дублями кто-то крикнул.";
        case Phase::Miss:return Wrong ? "На чеке другие цифры. Прокрути ещё раз.":
            Choice==1 ? "Мимо бочки. Давай я отсчитаю.":Choice==2 ? "Звонок заедает. Ещё раз.":"За шумом не слышно. Перемотай.";
        case Phase::Match:return "Слышу «Катись, Вайпер». Теперь номер с чека.";
        case Phase::Report:return Choice==1 ? "Смотри, шторы ходуном. Он бас прибавил!":
            Choice==2 ? (Rescue ? "Она видела фургон. Готова сказать при всех.":"Наша табличка с двери. Она её сберегла."):
            "Ноль три пять. И голос есть. Сохрани оригинал.";
        case Phase::Welcome:return "Диван разложила. Чай на кухне. И обувь сними!";
        case Phase::Review:return "Утром развезёте стойки? За бензин я плачу.";
        default:return "";
        }
    }
    bool Confirm() const {return Now==Phase::Review && T+1.e-6>=1.;}
    void Step(double Dt,int Pick,bool Act)
    {
        if (!Active() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Now==Phase::Plan && Pick>0 && Pick<=(Voice ? 3:2))
        {
            Choice=Pick;Wrong=false;Cut(Phase::Listen);return;
        }
        if (Now==Phase::Listen && Act)
        {
            Cut(Window() ? (Choice==3 ? Phase::Match:Phase::Report):Phase::Miss);
            return;
        }
        if (Now==Phase::Match && Pick>=1 && Pick<=3)
        {
            Wrong=Pick!=2;
            Cut(Wrong ? Phase::Miss:Phase::Report);return;
        }
        if (Now==Phase::Miss && Act) {Wrong=false;Cut(Phase::Listen);return;}
        if ((Now==Phase::Miss || Now==Phase::Review) && Pick==1)
        {
            Choice=0;Wrong=false;Rethink=true;Cut(Phase::Plan);return;
        }
        constexpr double Tick=1./120.;
        Debt+=std::min(.1,Dt);
        while (Debt+1.e-8>=Tick)
        {
            Debt-=Tick;T+=Tick;Clock+=Tick;
            if (Now==Phase::Arrival && T+1.e-7>=2.4) Cut(Phase::Reply);
            else if (Now==Phase::Reply && T+1.e-7>=2.6) Cut(Phase::Keys);
            else if (Now==Phase::Keys && T+1.e-7>=2.1) Cut(Phase::Plan);
            else if (Now==Phase::Listen && T+1.e-7>=.001*Foley::CueMs(Cue())+Radius) Cut(Phase::Miss);
            else if (Now==Phase::Report && T+1.e-7>=2.8) Cut(Phase::Welcome);
            else if (Now==Phase::Welcome && T+1.e-7>=2.8) Cut(Phase::Review);
        }
    }
};
}
