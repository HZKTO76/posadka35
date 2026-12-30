// «Копирка». Одна накладная, два участника. Угол источника и экспозиция
// живут только до выхода из просмотра. В профиль попадает подтверждённая копия.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaStory
{
struct Waybill
{
    enum class Phase { Off, File, Pass, Light, Proof };
    static constexpr int Wanted=2;
    static constexpr double Exposure=.5,Limit=.82;
    Phase Step=Phase::Off;
    int Index=0,Marks=0;
    bool Copied=false,Refused=false,Mismatch=false,Release=false;
    double Angle=0,Progress=0,Shutter=0;

    void Start()
    {
        *this={};
        Step=Phase::File;
    }
    bool Open() const { return Step!=Phase::Off; }
    bool Reverse() const { return Step==Phase::Light || Step==Phase::Proof; }
    int Lit() const { return Angle<=-Limit ? 1:Angle>=Limit ? 2:0; }
    double Contrast() const
    {
        const double W=std::clamp((std::abs(Angle)-.12)/.82,0.,1.);
        return W*W*(3.-2.*W);
    }
    const char* Hint() const
    {
        if (Refused) return "Не удалось передать ключ. Повтори Tab или пропусти проверку.";
        if (Release) return "Отпусти E. Для следующего действия нажми ещё раз.";
        switch (Step)
        {
        case Phase::File:
            if (!Mismatch) return "Найди заказ по списку Царёва. Листай стрелками влево и вправо.";
            if (Index==0) return "Это лак. Нам нужна эмаль для кузова. Проверь следующую.";
            if (Index==1) return "Одной банки не хватило бы. Царёв просил два литра.";
            return "Код не тот. У «Космоса» две шестёрки в начале.";
        case Phase::Pass: return "На обороте остались вмятины от ручки. Передай лист Царёву.";
        case Phase::Light:
            if (Progress>0.) return "Не двигай свет. Держи E, пока снимок не проявится.";
            if (Lit() && (Lit()&Marks)) return "Эта сторона снята. Переведи фонарь на другой край.";
            if (Lit()) return "Появились следы нажима. Зажми E на полсекунды для снимка.";
            if (Marks) return Marks==1 ? "Веди свет вправо. На листе осталось время доставки."
                                      : "Веди свет влево. Ищи, кто расписался.";
            return "Веди фонарь влево или вправо. Надпись видна при боковом свете.";
        case Phase::Proof: return "Обе отметки в кадре. Забери копию и покажи Касперу.";
        default: return "";
        }
    }

    // Оба отпечатка снимаются в любом порядке. Новое нажатие обязательно
    // для каждого снимка и для подтверждения. Пропуск всегда без улики.
    template<class GiveKey>
    bool Tick(double Dt,int Direction,bool Arrow,bool Press,bool Held,bool Tab,
              bool Retry,bool Skip,GiveKey Transfer)
    {
        if (!Open()) return false;
        if (Skip) { *this={}; return true; }
        if (Retry)
        {
            const bool Keep=Reverse();
            Start();
            if (Keep) { Index=Wanted; Step=Phase::Light; }
            return false;
        }
        if (!Held) Release=false;
        const double Delta=std::isfinite(Dt) ? std::clamp(Dt,0.,.1):0.;
        Shutter=std::max(0.,Shutter-Delta);
        if (Step==Phase::File)
        {
            if (Arrow && Direction)
            {
                Index=(Index+4+std::clamp(Direction,-1,1))%4;
                Mismatch=false;
            }
            else if (Press)
            {
                Mismatch=Index!=Wanted;
                if (!Mismatch) Step=Phase::Pass;
            }
        }
        else if (Step==Phase::Pass)
        {
            if (Tab)
            {
                Refused=!Transfer();
                if (!Refused) Step=Phase::Light;
            }
        }
        else if (Step==Phase::Light)
        {
            if (Delta==0.) return false;
            Angle=std::clamp(Angle+1.25*Delta*std::clamp(Direction,-1,1),-1.,1.);
            const int Side=Lit();
            if (Release || Direction || !Held || !Side || (Marks&Side) || (!Press && Progress==0.))
            {
                Progress=0.;
                Release=Held;
            }
            else
            {
                Progress+=Delta;
                if (Progress+1.e-6>=Exposure)
                {
                    Progress=0.;
                    Marks|=Side;
                    Shutter=.16;
                    Release=true;
                    if (Marks==3) Step=Phase::Proof;
                }
            }
        }
        else if (Step==Phase::Proof && Press && !Release)
        {
            Copied=true;
            Step=Phase::Off;
            return true;
        }
        return false;
    }
};
}
