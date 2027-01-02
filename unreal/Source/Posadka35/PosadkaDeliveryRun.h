// №35. У дома выбирает Царёв. Руль на маршруте могут брать оба друга.
#pragma once
#include "PosadkaChapters.h"
#include "PosadkaDeliveryRoad.h"
#include "PosadkaDeliverySound.h"
#include <algorithm>
#include <cmath>

namespace PosadkaDelivery
{
using PosadkaChapters::Reading;
using Foley::Event;
enum class Phase { Idle,Offer,Strap,Miss,Drive,Repair,Receipt };

// Оцениваем горизонтальную нагрузку на крепление по изменению вектора
// скорости. Тот же фильтр реагирует на резкий поворот без торможения.
// Аналитическое обновление для постоянного ускорения между двумя замерами.
struct Cargo
{
    static constexpr double Limit=7.5,Response=.18;
    bool Primed=false;
    double VX=0.,VY=0.,AX=0.,AY=0.;
    double Accel() const {return std::hypot(AX,AY);}
    bool Shake(double Dt,double X,double Y)
    {
        if (!(Dt>0.) || Dt>.1 || !std::isfinite(X) || !std::isfinite(Y))
        {
            *this={};
            return false;
        }
        if (Primed)
        {
            const double Gain=-std::expm1(-Dt/Response);
            AX+=((X-VX)/Dt-AX)*Gain;
            AY+=((Y-VY)/Dt-AY)*Gain;
        }
        VX=X;VY=Y;Primed=true;
        return Accel()>=Limit;
    }
};

struct Trip
{
    Phase Now=Phase::Idle;
    int Plan=0,Clicks=0;
    bool Second=false,Loose=false;
    bool WarnWhenSafe=false; // только для текущей поездки, не воспроизводится при загрузке
    double T=0.;
    Cargo StrapLoad;
    bool Active() const {return Now!=Phase::Idle;}
    bool Loaded() const {return Now==Phase::Drive || Now==Phase::Receipt || Loose;}
    bool CheckLoad(double Dt,double X,double Y,bool Rolled)
    {
        if (Now!=Phase::Drive || Loose) return false;
        Loose=Rolled || StrapLoad.Shake(Dt,X,Y);
        return Loose;
    }
    bool Garage() const {return Plan==1 || Second;}
    Road::Point Target() const {return !Loaded() ? Road::Start:Garage() ? Road::Garage:Road::Shop;}
    const char* Name() const {return !Loaded() ? "Двор Ромы":Garage() ? "Гараж БПАН":"Запчасти";}
    double Distance(double X,double Y) const
    {
        const auto Goal=Target();
        return std::hypot(X-Goal.X,Y-Goal.Y);
    }
    bool Timing() const {return Now==Phase::Strap || Now==Phase::Repair;}
    bool Ready() const {return Now==Phase::Receipt && T+1.e-6>=1.;}
    Event Sound() const
    {
        if (Now==Phase::Receipt) return Garage() ? Event::Garage:Plan==3 ? Event::Pickup:Event::Shop;
        return Loose ? Event::Repair:Event::Load;
    }
    static constexpr double Radius=.18;
    double Mark() const {return .001*Foley::CueMs(Sound(),Clicks);}
    bool Lit() const {return Timing() && T+1.e-6>=Mark()-Radius && T+1.e-6<Mark()+Radius;}
    void Cut(Phase P)
    {
        T=0.;Clicks=0;StrapLoad={};WarnWhenSafe=false;Now=P;
    }
    void Interrupt()
    {
        if (!Loaded()) *this={};
        else if (Now==Phase::Drive) StrapLoad={}; // карта ставит разговор на паузу
        else {Cut(Phase::Drive);T=7.;}
    }
    // Успешно затянутый ремень — точка сохранения. Первый щелчок
    // не сбрасывает часы второго и не разрешает ехать с грузом.
    bool Belt(double Dt,bool Act)
    {
        if (!Timing() || !(Dt>0.) || !std::isfinite(Dt)) return false;
        if (Act)
        {
            if (!Lit()) {Cut(Phase::Miss);return false;}
            if (Loose || Clicks==1)
            {
                const bool Fixed=Loose;
                Loose=false;Cut(Phase::Drive);
                if (Fixed) T=7.; // не повторять договор у дома после ремонта
                return true;
            }
            ++Clicks;
        }
        T+=std::min(.1,Dt);
        if (T+1.e-6>=Mark()+Radius) Cut(Phase::Miss);
        return false;
    }
    const char* ReceiptLine() const
    {
        if (Garage()) return Second ? "Данк просил вернуть к ночи. Я сниму ваш заезд!":
            "С такими стойками я сам выйду на показ. Сниму вас!";
        return Plan==3 ? "Чек ваш. Данк оставил у кассы ещё пару. До ночи.":
            "Деньги Шалаве. Парень ждал вас до закрытия.";
    }
    const char* Talk() const
    {
        if (Second)
            return T<3. ? "УТЮГ    Данк за ту ночь с нами в расчёте.":
                   T<6. ? "ЦАРЁВ    И малой успеет к показу. Держи коробку.":nullptr;
        if (Plan==1)
            return T<3. ? "ЦАРЁВ    Отдадим малому. Магазин подождёт.":
                   T<6. ? "УТЮГ    Тогда бензин с меня. И пусть снимет заезд.":nullptr;
        if (Plan==3)
            return T<3. ? "ЦАРЁВ    Данк, помнишь ту ночь? Нужна пара стоек.":
                   T<6. ? "УТЮГ    Успеем и в магазин, и в гараж.":nullptr;
        return T<3. ? "УТЮГ    А как же малой? Он всю ночь крутил гайки.":
               T<6. ? "ЦАРЁВ    Подгоним ему машину брата. Слово даю.":nullptr;
    }

    std::string Save(const Reading& B,const std::string& Previous) const
    {
        if (B.Page!=35 || !Loaded()) return Previous;
        return std::string("D35/")+char('0'+Plan)+char('0'+Second)+char('0'+Loose)+"/"+B.Encode();
    }
    template<class Prior,class... Others>
    bool Load(std::string_view S,Reading& B,Prior& P,Others&... Rest)
    {
        Trip Next;
        if (S.starts_with("D35/"))
        {
            Reading R;
            if (S.size()<9 || S[4]<'1' || S[4]>'3' || S[5]<'0' || S[5]>'1' ||
                S[6]<'0' || S[6]>'1' || S[7]!='/' || !R.Decode(S.substr(8)) || R.Page!=35 ||
                S[4]-'0'>R.OptionsNow().Count() || (S[5]=='1' && S[4]!='3')) return false;
            Next.Plan=S[4]-'0';Next.Second=S[5]=='1';Next.Loose=S[6]=='1';
            Next.Cut(Phase::Drive);Next.T=7.;
            B=R;P={};((Rest={}),...);
        }
        else if (!P.Load(S,B,Rest...)) return false;
        *this=Next;
        return true;
    }
};
}
