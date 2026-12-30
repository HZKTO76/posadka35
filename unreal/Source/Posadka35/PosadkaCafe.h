// «Два коротких» и «У кофейни пусто». Путь и время дубля независимы от UE.
// Журнал содержит только завершённые действия, вплоть до выдачи машины.
#pragma once
#include "PosadkaChapters.h"

namespace PosadkaCafe
{
struct Take
{
    bool Open=false,Return=false,Paid=false,Hit=false;
    int Pick=0;
    double T=0.;
    bool Help=false;
    static constexpr double Signal=2.4,End=3.6,Switch=6.35,Duration=10.;
    bool Window() const { return T+1e-6>=Signal && T+1e-6<End && !Hit; }
    bool Missed() const { return T+1e-6>=End && !Hit; }
    int Actual() const { return !Return && Missed() ? 2:Pick; }
    bool Author() const { return T+1e-6>=Switch; }
    bool Advance(double Dt,bool Press)
    {
        if (!Open || !std::isfinite(Dt) || Dt<=0.) return false;
        const bool Lit=Window();
        T=std::min(Duration,T+std::min(.1,Dt));
        if (Press && (Lit || Window())) Hit=true;
        return T+1e-6>=Duration;
    }
    const char* Action() const
    {
        if (Return) return "E   Сверить номер на бирке";
        if (Pick==1) return "E   Передать ключ для Царёва";
        if (Pick==2) return "E   Отправить голосовое";
        return "E   Отправить два удара";
    }
    const char* Opening() const
    {
        if (Return) return Paid ? "Утюг    У нас квитанция. Куда её увезли?":"Утюг    Снова я. А где машина?";
        if (Pick==1) return "Утюг    Друг зайдёт. Зовут Царёв.";
        if (Pick==2) return "Утюг    Брат, тачка у кофейни. Я скоро.";
        return "Утюг    Слышишь? Вот с чего начни наш бит.";
    }
    const char* Closing() const
    {
        if (Return && !Paid && Hit && Help) return "Царёв    Каспер забрал аванс. Едем сразу за машиной.";
        if (Return) return Paid ? "Царёв    Я за стоянку заплатил. Поехали домой.":
            "Царёв    Закроем стоянку с аванса. Едем?";
        if (Actual()==1) return "Царёв    Ключ забрал, брат. Тебя-то когда?";
        if (Actual()==2) return "Царёв    «Я скоро»… Ты хоть письма пиши.";
        return "Царёв    Два коротких. Твоя партия готова.";
    }
    const char* Subtitle() const
    {
        if (T<.32) return "";
        if (T<2.4) return Opening();
        if (T<4.3) return "";
        if (T<Switch) return Return ? "Из окна    Забирайте на стоянке у полиции.":
            Pick==1 && Missed() ? "Утюг    Подожди. Лучше голосовое.":
            Actual()==1 ? "Из окна    А если он не придёт?":"Утюг    Если что, запасной в куртке.";
        if (T<7.25) return Return ? "У той же стойки":"После провала налёта. Утюг под арестом.";
        return T<9.85 ? Closing():"";
    }
};

// Поворот ключа у стоянки. После хранения без обслуживания мотор
// дольше не схватывает. Время попытки и нажатая клавиша не сохраняются.
struct Ignition
{
    enum class Event { None,Crank,Release,Started };
    double T=-1.;
    bool Paid=false,Missed=false;
    double Catch() const { return Paid ? .74:1.05; }
    double Limit() const { return Paid ? 1.65:1.9; }
    bool Active() const { return T>=0.; }
    bool Window() const { return T+1e-6>=Catch() && T+1e-6<Limit(); }
    Event Tick(double Dt,bool Safe,bool Press,bool Held,bool Receipt)
    {
        if (!Safe)
        {
            const bool Stop=Active();
            *this={};
            return Stop ? Event::Release:Event::None;
        }
        if (!Active())
        {
            if (!Press) return Event::None;
            T=0.;
            Paid=Receipt;
            Missed=false;
            return Event::Crank;
        }
        // Release corresponds to the last frame the player saw.
        if (!Held)
        {
            Missed=!Window();
            T=-1.;
            return Missed ? Event::Release:Event::Started;
        }
        if (std::isfinite(Dt) && Dt>0.) T+=std::min(Dt,.1);
        if (T+1e-6<Limit()) return Event::None;
        T=-1.;
        Missed=true;
        return Event::Release;
    }
};

enum class Stop { None,Advance,Lot,Square };
struct Trip
{
    Stop Next=Stop::None;
    bool Active() const { return Next!=Stop::None; }
    const char* Point() const
    {
        switch (Next)
        {
        case Stop::Advance: return "запчасти";
        case Stop::Lot: return "полиция";
        case Stop::Square: return "площадь";
        default: return nullptr;
        }
    }
    const char* Aim() const
    {
        if (Next==Stop::Advance) return "Запчасти · забрать аванс за концерт";
        if (Next==Stop::Lot) return "Стоянка у полиции · получить Читырку";
        return "Площадь · первый выезд вдвоём";
    }
    bool WantsFriend() const { return Next==Stop::Lot; }
    void Start(const PosadkaChapters::Reading& R,bool Matched)
    {
        // Каспер помнит номер. При сверке успевает забрать у звукача
        // аванс за друзей. Деньги за стоянку списываются и в этом случае.
        Next=R.LotPaid() || (Matched && R.Choice[2]!=2) ? Stop::Lot:Stop::Advance;
    }
    bool Arrive(PosadkaChapters::Reading& R,bool Friend,double Metres)
    {
        if (!Active() || R.Page!=9 || WantsFriend()!=Friend || !(Metres>=0 && Metres<=35)) return false;
        if (Next==Stop::Square)
        {
            if (!R.Record(1,false)) return false;
            Next=Stop::None;
        }
        else Next=Next==Stop::Advance ? Stop::Lot:Stop::Square;
        return true;
    }
    std::string Save(const PosadkaChapters::Reading& R) const
    {
        if (!Active()) return R.Encode();
        return std::string("K1/")+char('0'+int(Next))+"/"+R.Encode();
    }
    bool Load(std::string_view S,PosadkaChapters::Reading& R)
    {
        Stop Dest=Stop::None;
        if (S.starts_with("K1/"))
        {
            if (S.size()<5 || S[3]<'1' || S[3]>'3' || S[4]!='/') return false;
            Dest=static_cast<Stop>(S[3]-'0');
            S.remove_prefix(5);
        }
        PosadkaChapters::Reading Trial;
        if (!Trial.Decode(S)) return false;
        if (Dest!=Stop::None && (Trial.Page!=9 || (Dest==Stop::Advance && Trial.LotPaid()))) return false;
        Next=Dest;
        R=Trial;
        return true;
    }
};

inline const char* Target(const PosadkaChapters::Reading& Book,const Trip& Road)
{
    if (Road.Active()) return Road.Point();
    return Book.Page==9 ? "продукты":Book.OptionsNow().MapId;
}
}
