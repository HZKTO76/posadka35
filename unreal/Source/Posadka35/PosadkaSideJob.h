// «Два ключа». Два необязательных поручения по дороге. До подтверждения
// намерение, таймер и вызов сменщика остаются только в текущем эпизоде.
#pragma once
#include "PosadkaStory.h"
#include <algorithm>
#include <cmath>

namespace PosadkaStory
{
struct SideJob
{
    Job Choice=Job::Missed;
    double Progress=0.;

    // Сменщик знает, что в гараже осталась исходная кассета.
    // После сделки о ней напоминает сам Гром, прислав обрезанный куплет.
    static bool AfterKeys(const Campaign& C)
    {
        return C.Place==Stop::Station && !C.SecondPass && C.Keys!=Job::Missed;
    }
    static Stop Destination(const Campaign& C)
    {
        if (C.Mode!=Phase::Travel) return Stop::End;
        if ((C.Place==Stop::Shop || AfterKeys(C)) && C.Mix==Job::Missed) return Stop::Garage;
        if (C.Place==Stop::Station && !C.SecondPass && C.Keys==Job::Missed) return Stop::Parts;
        return Stop::End;
    }
    static bool RightHero(const Campaign& C)
    {
        const auto To=Destination(C);
        return (To==Stop::Garage && C.Lead==Hero::Tsarev) || (To==Stop::Parts && C.Lead==Hero::Utyug);
    }
    static bool At(const Campaign& C,double Metres,double Kmh)
    {
        return RightHero(C) && Metres>=0. && Metres<=Campaign::Radius(Destination(C)) && Kmh>=0. && Kmh<1.;
    }
    static const char* Offer(const Campaign& C)
    {
        if (Destination(C)==Stop::Garage && AfterKeys(C))
            return C.Keys==Job::Kept ? "Царёв   ·   Проверить наводку сменщика в гараже"
                                     : "Царёв   ·   Найти в гараже ответ на монтаж Грома";
        switch (Destination(C))
        {
        case Stop::Garage: return "Царёв   ·   Заехать в гараж за записью со сходки БПАН";
        case Stop::Parts: return "Утюг   ·   Помочь звукачу у «Запчастей»";
        default: return "";
        }
    }

    bool Open() const { return Where!=Stop::End; }
    bool IsMix() const { return Where==Stop::Garage; }
    bool Waiting() const { return Where==Stop::Parts && Choice==Job::Kept && !Arrived; }

    const char* Title() const
    {
        return IsMix() ? "Гараж БПАН   /   Мастер рэп-мешапа" : "Запчасти   /   Ключи от фургона";
    }
    const char* Line() const
    {
        if (IsMix())
        {
            if (Choice==Job::Kept) return "Слышно, как вы с Утюгом пишете вторую строку.";
            if (Choice==Job::Broken) return "В отрывке только голос Царёва. «Брат меня продал».";
            if (Earlier==Job::Kept) return "Сменщик прав. На стороне Б мы читаем вдвоём.";
            if (Earlier==Job::Broken) return "Гром вырезал ответ Утюга. У нас есть оригинал.";
            return "В чате просят панч «Брат меня продал» со сходки.";
        }
        if (Waiting()) return "Сменщик идёт из магазина. Ждём у крыльца.";
        if (Choice==Job::Kept) return "Трезвый сменщик подошёл. Ключи пока у тебя.";
        return "Звукач пьян. Гром за ключи обещает простить долг за киоск.";
    }
    const char* Option(int I) const
    {
        if (IsMix()) return I==1 ? "Сохранить мастер для Утюга":"Отправить в чат только панч";
        return I==1 ? "Позвать трезвого сменщика":"Отдать ключи Грому за обещание";
    }
    const char* Consequence(int I) const
    {
        if (IsMix()) return I==1 ? "Полная запись докажет, что вы писали трек вместе."
                                 : "Без второй строки панч звучит как обвинение Утюга.";
        return I==1 ? "Сменщик закроет фургон. Долг останется."
                    : "Гром получит звук. У фургона сняты тормоза.";
    }
    const char* Prompt() const
    {
        if (Choice==Job::Missed) return "Выбери действие клавишей 1 или 2.";
        if (Waiting()) return "Дождись сменщика у фургона.";
        if (IsMix()) return Choice==Job::Kept ? "Удерживай E, чтобы скопировать обе дорожки."
                                             : "Удерживай E, чтобы отправить отрывок в чат.";
        return Choice==Job::Kept ? "Удерживай E, чтобы передать ключи сменщику."
                                 : "Удерживай E, чтобы передать ключи Грому.";
    }

    bool Start(const Campaign& C,double Metres,double Kmh)
    {
        if (Open() || !At(C,Metres,Kmh)) return false;
        Where=Destination(C);
        Earlier=C.Keys;
        return true;
    }

    // true только в момент, когда вызывающий код должен записать выбор.
    bool Tick(Campaign& C,double Dt,int Pick,bool Pressed,bool Held,bool Cancel)
    {
        if (!Open()) return false;
        if (Cancel || Destination(C)!=Where || !RightHero(C))
        {
            *this={};
            return false;
        }
        if (Pick==1 || Pick==2)
        {
            const Job Next=Pick==1 ? Job::Kept:Job::Broken;
            if (Choice!=Next)
            {
                Choice=Next;
                Progress=0.;
                return false;
            }
        }
        if (Choice==Job::Missed || !(Dt>0.) || !std::isfinite(Dt)) return false;
        const double Seconds=std::min(Dt,.1);
        if (Waiting())
        {
            Progress+=Seconds/2.5;
            if (Progress>=1.-1.e-6)
            {
                Arrived=true;
                Progress=0.;
            }
            return false;
        }
        // Удержание при входе или до прибытия сменщика не считается.
        if (!Held) Progress=0.;
        if (!Held || (!Pressed && Progress==0.)) return false;
        Progress+=Seconds/(IsMix() ? 1.5:1.);
        if (Progress<1.-1.e-6) return false;
        if (IsMix()) C.Mix=Choice;
        else C.Keys=Choice;
        *this={};
        return true;
    }

private:
    Stop Where=Stop::End;
    Job Earlier=Job::Missed;
    bool Arrived=false;
};
}
