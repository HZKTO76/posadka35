// Воспоминание у ЗАГСа. Временное состояние дубля, без записи в Campaign.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
struct KrosCue
{
    static constexpr double Signal=1.2,Deadline=2.4,Duration=12.;
    double Time=0.;
    bool Skipped=false;

    void Reset(Hero Who,bool EDown=false)
    {
        *this=KrosCue{};
        Lead=Who;
        WasDown=EDown;
    }
    Outcome Result() const { return State; }
    bool Finished() const { return Skipped || Time>=Duration; }
    bool Open() const
    {
        return !Finished() && State==Outcome::Waiting && Time+Epsilon>=Signal && Time+Epsilon<Deadline;
    }
    bool Early() const { return !Finished() && State==Outcome::Waiting && WasDown; }

    // Сигнал на опоре первой ноги. После ошибки пара осторожнее переносит
    // вес перед вторым шагом. Отставание уходит уже после постановки ног.
    // Пик производной Ease равен 1,875. Темп не опускается ниже 0,26.
    double Actors() const
    {
        if (State!=Outcome::Miss) return Time;
        const auto Ease=[this](double A,double B)
        {
            const double T=std::clamp((Time-A)/(B-A),0.,1.);
            return T*T*T*(10.+T*(-15.+T*6.));
        };
        return Time-.55*(Ease(Deadline,3.8)-Ease(5.1,7.5));
    }
    double Camera() const { return Actors(); }

    const char* Line() const
    {
        if (Finished()) return "";
        if (Time+Epsilon<Deadline)
            return Lead==Hero::Utyug ? "Утюг  ·  Держись за плечо. Раз…" : "Царёв  ·  Левее, там сухо. Раз…";
        if (Time+Epsilon<4.9)
        {
            if (State==Outcome::Miss)
                return Lead==Hero::Utyug ? "Утюг  ·  Погоди, я перехвачу." : "Царёв  ·  Тише! Обойди лужу.";
            return Lead==Hero::Utyug ? "Утюг  ·  Два! Держу тебя." : "Царёв  ·  Два! Всё, прошли.";
        }
        if (Time+Epsilon<7.3) return "Каспер  ·  Тогда, у ЗАГСа, вы меня выручили.";
        if (Time+Epsilon<10.) return "Каспер  ·  Я и сейчас один мимо киоска не пройду.";
        return Lead==Hero::Utyug ? "Утюг  ·  Тогда пойдём вместе." : "Царёв  ·  Мы с тобой, Каспер.";
    }

    const char* Prompt() const
    {
        if (Finished()) return "";
        if (State==Outcome::Miss) return "Сбились с шага   ·   R — повторить   ·   Backspace — пропустить";
        if (State==Outcome::Success) return "В ритм   ·   Backspace — пропустить";
        if (Early()) return "Отпусти E и нажми по сигналу   ·   Backspace — пропустить";
        if (!Open()) return "Приготовься к шагу   ·   Backspace — пропустить";
        return Lead==Hero::Utyug ? "E — сделай шаг сейчас   ·   Backspace — пропустить" :
                                  "E — подскажи шаг сейчас   ·   Backspace — пропустить";
    }

    // E — состояние клавиши на входе в кадр. Backspace и R — фронты.
    // true оставляет управление сцене. false возвращает его игре.
    bool Advance(double Dt,bool EDown,bool SkipPressed=false,bool RetryPressed=false)
    {
        if (Finished()) return false;
        if (SkipPressed) { Skipped=true; return false; }
        if (!std::isfinite(Dt) || Dt<=0.) return true;
        if (RetryPressed && State==Outcome::Miss)
        {
            Reset(Lead,EDown);
            return true;
        }
        if (EDown && !WasDown && Open()) State=Outcome::Success;
        WasDown=EDown;
        Time=std::min(Duration,Time+Dt);
        if (Time+1.e-6>=Duration) Time=Duration;
        if (Time+Epsilon>=Deadline && State==Outcome::Waiting) State=Outcome::Miss;
        return !Finished();
    }

private:
    static constexpr double Epsilon=2.e-7; // накопление кадров float до сигнала и конца окна
    Hero Lead=Hero::Tsarev;
    Outcome State=Outcome::Waiting;
    bool WasDown=false;
};
}
