// №33. У входа в «Старлет». Стойка и рулонная решётка служат укрытием.
// Управление доступно и без звука. Выходы определены звонком из №32.
#pragma once
#include "PosadkaFamiliar.h"
#include "PosadkaCheckoutTiming.h"
#include "PosadkaDawnRoad.h"
#include <algorithm>

namespace PosadkaCheckout
{
using PosadkaFamiliar::Exit;
using PosadkaChapters::Reading;
enum class Phase { Idle,Alarm,Shutter,Impact,Decide,Signal,Miss,Clear,Drive };

inline double Smooth(double T)
{
    T=std::clamp(T,0.,1.);
    return T*T*(3.-2.*T);
}
struct Take
{
    Phase Now=Phase::Idle;
    double T=0.,Clock=0.,Debt=0.;
    int Choice=0;
    Exit Route=Exit::Front;
    bool Jam=false;
    bool Local() const {return Now>Phase::Idle && Now<Phase::Drive;}
    void Cut(Phase P) {Now=P;T=Debt=0.;}
    void Begin(const Reading& B)
    {
        *this={};
        if (B.Page!=33) return;
        Route=PosadkaFamiliar::Way(B);
        Cut(Phase::Alarm);
    }
    double Closed() const
    {
        if (Now<Phase::Shutter) return 0.;
        if (Now==Phase::Shutter)
            return Jam ? .7-.075*std::sin(3.14159265*Smooth(T/1.1)):.7*Smooth(T/1.13);
        if (Now==Phase::Impact) return .7+.021*std::sin(49.*T)*std::exp(-4.*T);
        if (Now==Phase::Decide) return .7+.3*Smooth(T/.30);
        return 1.;
    }
    Foley::Event Sound() const
    {
        using E=Foley::Event;
        switch (Now)
        {
        case Phase::Alarm:return E::Alarm;
        case Phase::Shutter:return E::Shutter;
        case Phase::Impact:case Phase::Miss:return E::Impact;
        case Phase::Decide:return E::Bag;
        case Phase::Clear:return E::Clear;
        case Phase::Signal:
            if (Choice!=3) return E::Front;
            switch (Route)
            {
            case Exit::Bus:return E::Bus;
            case Exit::Laundry:return E::Laundry;
            case Exit::Wheels:return E::Wheels;
            case Exit::Kitchen:return E::Kitchen;
            case Exit::Ramp:return E::Ramp;
            default:return E::Front;
            }
        default:return E::Home;
        }
    }
    double Cue() const {return .001*Foley::CueMs(Sound());}
    static constexpr double Radius=.22;
    bool Timed() const {return Now==Phase::Shutter || Now==Phase::Signal;}
    bool Lit() const {return Timed() && T+1.e-7>=Cue()-Radius && T+1.e-7<Cue()+Radius;}
    bool CanChoose() const {return Now==Phase::Decide && T+1.e-7>=.3;}
    const char* Sign() const
    {
        if (Choice==1) return "Унести сумку. Данк выйдет позже";
        if (Choice==2) return "Отдать сумку Роме. Забрать Данка";
        switch (Route)
        {
        case Exit::Bus:return "Два гудка. Автобус БПАН";
        case Exit::Laundry:return "Прачечная. Фургон матери Леры";
        case Exit::Wheels:return "Стук колёс. Выйти через кухню";
        case Exit::Kitchen:return "Сирена. Выйти через кухню";
        case Exit::Ramp:return "По пандусу с Данком";
        default:return "Крыльцо";
        }
    }
    bool FriendSpeaks() const {return Now==Phase::Shutter || Now==Phase::Decide || Now==Phase::Miss || Now==Phase::Clear;}
    const char* Line() const
    {
        switch (Now)
        {
        case Phase::Alarm:return "Утюг, вниз! Опять эти в масках.";
        case Phase::Shutter:return Jam ? "Держу. Жми!":"Закрой решётку!";
        case Phase::Impact:return "Заело! Прикрой меня.";
        case Phase::Decide:return "Брат, а Данк? Он нас не бросил.";
        case Phase::Signal:return Choice==1 ? "Утюг, за мной!":Choice==2 ? "Рома, лови!":"Вики, сейчас!";
        case Phase::Miss:return "Тихо. Жди ещё раз.";
        case Phase::Clear:
            if (Choice==1) return "Царь, пообещай, что вернёмся.";
            if (Choice==2) return "Я за Данком. Заводи, брат!";
            switch (Route)
            {
            case Exit::Bus:return "Пять машин ответили! Это наши.";
            case Exit::Laundry:return "Лера сдержала слово. К фургону!";
            case Exit::Ramp:return "Данк, я за ручки. Ты за колёса!";
            default:return "Вики всех вывела. Ходом, брат!";
            }
        default:return "";
        }
    }
    void Advance(double Dt,const Reading& B,int Pick,bool Act)
    {
        if (!Local() || !(Dt>0.) || !std::isfinite(Dt)) return;
        if (Timed() && Act)
        {
            if (Now==Phase::Shutter) Cut(Lit() ? Phase::Decide:Phase::Impact);
            else Cut(Lit() ? Phase::Clear:Phase::Miss);
            return;
        }
        if (CanChoose() && Pick>0 && Pick<=B.OptionsNow().Count())
        {
            Choice=Pick;Cut(Phase::Signal);return;
        }
        if (Now==Phase::Impact && Act && T+1.e-7>=1.35)
        {
            Jam=true;Cut(Phase::Shutter);return;
        }
        if (Now==Phase::Miss)
        {
            if (Act) {Cut(Phase::Signal);return;}
            if (Pick==1) {Choice=0;Cut(Phase::Decide);T=.3;return;}
        }
        constexpr double Tick=1./120.;
        Debt+=std::min(.1,Dt);
        while (Debt>=Tick-1.e-8)
        {
            Debt-=Tick;T+=Tick;Clock+=Tick;
            if (Now==Phase::Alarm && T+1.e-7>=2.6) Cut(Phase::Shutter);
            else if (Timed() && T+1.e-7>=Cue()+Radius)
                Cut(Now==Phase::Shutter ? Phase::Impact:Phase::Miss);
            else if (Now==Phase::Clear && T+1.e-7>=2.30) Cut(Phase::Drive);
        }
    }
};

// На этапе отъезда выбор уже сделан. Отдельного постоянного флага в
// 128-байтовую книгу не добавляем. Метка нужна только до возврата в город.
struct Journey
{
    int Choice=0;
    bool Met=false;
    bool Active() const {return Choice!=0;}
    // Короткий разговор не отнимает управление. В журнал входит только
    // решение и встреча. При загрузке голоса с начала дороги не повторяем.
    double Talk=16.;
    void Listen(double Dt)
    {
        if (Dt>0. && std::isfinite(Dt)) Talk=std::min(16.,Talk+std::min(.1,Dt));
    }
    int Turn() const
    {
        const int I=int((Talk+1.e-6)/4.);
        return Active() && I<(Met ? 2:4) ? I:-1;
    }
    const char* Words(const Reading& B) const
    {
        const int I=Turn();
        if (I<0) return "";
        if (Met)
        {
            if (Choice==2) return I ? "А ты боялся. Рома даже пломбу не тронул.":"Сумку вижу. У Ромы на заднем.";
            if (PosadkaFamiliar::Way(B)==Exit::Bus)
                return I ? "Пять. Сэмпл не затирай, я там ору от счастья.":"Сколько нас на записи? Считай по гудкам.";
            return I ? "Я ж говорил, брат. У нас тут полгорода своих.":"Последние отзвонились. Все на месте.";
        }
        if (I==0) return "Тоже слышишь? Справа что-то бьёт.";
        if (I==1) return "Данк свою Читырку одолжил. В бардачке ключи.";
        if (I==2) return "А я уже родную стойку узнал. Где наша?";
        return B.First(19) ? "Рома забрал в ту ночь. У него во дворе.":"Всё там же у дома. Заберём вдвоём.";
    }
    bool Meeting() const {return Choice>=2 && !Met;}
    PosadkaDawn::Road::Point Target() const
    {
        using namespace PosadkaDawn::Road;
        return !Active() ? Motel:Meeting() ? Lift:Start;
    }
    const char* Name() const
    {
        return !Active() ? "Старлет":Meeting() ? (Choice==2 ? "Рома":"Колонна"):"Харовск · ЦРБ";
    }
    double Range(double X,double Y) const
    {
        const auto P=Target();
        return std::hypot(P.X-X,P.Y-Y);
    }
    std::string Save(const Reading& B,const std::string& Old) const
    {
        if (!Active() || B.Page!=33) return Old;
        return std::string("X33/")+char('0'+Choice)+(Met ? '1':'0')+"/"+B.Encode();
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Journey V;
        if (S.starts_with("X33/"))
        {
            Reading R;
            if (S.size()<8 || S[6]!='/' || (S[5]!='0' && S[5]!='1') || !R.Decode(S.substr(7)) ||
                R.Page!=33 || S[4]<'1' || S[4]>'0'+R.OptionsNow().Count() || (S[4]=='1' && S[5]=='1'))
                return false;
            V.Choice=S[4]-'0';V.Met=S[5]=='1';
            B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=V;
        return true;
    }
};
}
