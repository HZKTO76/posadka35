// «Первый ряд». Короткое воспоминание перед звонком. Время общее
// для обоих героев, жеста, механики магнитофона и субтитров.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
struct FirstTake
{
    static constexpr double Duration=12.;
    double Time=0.;
    Hero Lead=Hero::Tsarev;

    void Start(Hero Who,bool Down)
    {
        *this={};
        Lead=Who;
        WasDown=Down;
        Playing=true;
    }
    bool Open() const { return Playing; }
    bool Good() const { return State==Outcome::Success; }
    bool Late() const { return State==Outcome::Miss; }
    // Царёв начинает жест на четвёртой секунде. Утюг отвечает
    // во время жеста, до касания клавиши в 5,4 с.
    double Signal() const { return Lead==Hero::Tsarev ? 3.:4.; }
    double Deadline() const { return Signal()+1.; }
    bool Early() const { return Open() && State==Outcome::Waiting && WasDown; }
    bool Window() const
    {
        return Open() && State==Outcome::Waiting && Time+Epsilon>=Signal() && Time+Epsilon<Deadline();
    }
    double Remaining() const { return Window() ? std::clamp(Deadline()-Time,0.,1.):0.; }
    // При позднем старте теряется начало первой строки. У актёров и
    // механики один непрерывный дубль и нажатие всегда приходится на 5,6 с.
    double Delay() const { return Late() ? .72:0.; }

    bool Advance(double Dt,bool Down,bool Skip,bool Retry)
    {
        if (!Open()) return false;
        if (Skip)
        {
            Playing=false;
            return false;
        }
        if (Retry)
        {
            Start(Lead,Down);
            return true;
        }
        if (!std::isfinite(Dt) || Dt<=0.) return true;
        // Состояние на входе в кадр. Удержание до подсказки не считается.
        if (Down && !WasDown && Window()) State=Outcome::Success;
        WasDown=Down;
        Time+=std::min(Dt,.1);
        if (Time+Epsilon>=Deadline() && State==Outcome::Waiting) State=Outcome::Miss;
        if (Time+Epsilon>=Duration)
        {
            Time=Duration;
            Playing=false;
        }
        return Open();
    }

    void Close()
    {
        // Only a completed recording affects the very next shot. Neither
        // the failed setup nor an intentional skip implies a missed cue.
        if (Time<Duration) *this={};
        Playing=false;
    }
    const char* Playback(const Campaign& C,const char* Fallback) const
    {
        if (Time<Duration || C.Place!=Stop::Start || C.Mode!=Phase::Scene || C.Time>=4.) return Fallback;
        return Good() ? "Слышишь дождь? Я из него бит собрал. Десять лет назад." :
                        "Кассета съела полстроки. Я вместо слов пустил дождь.";
    }

    Hero Speaker() const { return Time+Epsilon>=2. && Time+Epsilon<4. ? Hero::Utyug:Hero::Tsarev; }
    const char* Line() const
    {
        if (!Open()) return "";
        const bool Artist=Lead==Hero::Tsarev;
        if (Time+Epsilon<2.) return Artist ? "А на БПАН меня кто услышит?" : "Утюг, кому читать? Стульям?";
        if (Time+Epsilon<4.) return Artist ? "Я. Весь первый ряд выкупил." : "БПАН в сборе. Оба места мои.";
        if (Time+Epsilon<6.) return "Утюгу. Первому ряду.";
        if (Time+Epsilon<6.+Delay()) return "";
        if (Time+Epsilon<9.) return Late() ? "…по воротам до утра стучит." : "Пусть дождь по воротам до утра стучит.";
        return "Держи второй ключ. Ты свой. Не стучи.";
    }
    const char* Prompt() const
    {
        if (!Open()) return "";
        const bool Artist=Lead==Hero::Tsarev;
        if (Late()) return Artist ? "Запоздал со знаком. Начало срезано." : "Запись пошла поздно. Начало срезано.";
        if (Good())
        {
            if (Time+Epsilon<5.6) return Artist ? "Утюг поймал знак" : "Успел по знаку Царёва";
            return "Идёт запись";
        }
        if (Early()) return "Отпусти E и нажми по сигналу";
        if (Window()) return Artist ? "E    Дай знак Утюгу" : "E    Включи запись";
        return Artist ? "Царёв    ·    Приготовься дать знак на E" : "Утюг    ·    По знаку Царёва нажми E";
    }

private:
    static constexpr double Epsilon=1.e-6;
    bool Playing=false,WasDown=false;
    Outcome State=Outcome::Waiting;
};
}
