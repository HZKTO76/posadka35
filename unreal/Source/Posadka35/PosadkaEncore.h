// «На спор». Вспоминаем обе дорожки сразу после решения в боксе.
// Знак на дубле меняет монтаж, но не переписывает уже сделанный выбор.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
struct Encore
{
    static constexpr double Duration=16.,In=7.25,Out=8.55,Ring=8.86;
    double Time=0.;
    Job Mix=Job::Missed;
    bool Playing=false,Down=false,Sampled=false,Listen=true;

    bool Open() const { return Playing; }
    void Start(Hero Lead,Job Result,bool Held,bool AllowBell=true)
    {
        *this={};
        if (Lead!=Hero::Tsarev || (Result!=Job::Kept && Result!=Job::Broken)) return;
        Mix=Result;
        Down=Held;
        Listen=AllowBell;
        Playing=true;
    }
    void Close() { *this={}; }
    bool Window() const { return Open() && Listen && Time+1.e-6>=In && Time+1.e-6<Out && !Sampled; }
    bool Advance(double Dt,bool Held,bool Skip,bool Retry)
    {
        if (!Open() || Skip) { Close(); return false; }
        if (Retry) { Start(Hero::Tsarev,Mix,Held,Listen); return true; }
        if (Window() && Held && !Down) Sampled=true;
        Down=Held;
        if (Dt>0. && std::isfinite(Dt))
        {
            Time+=std::min(Dt,.1);
            // 96 шагов по 1/30 могут дать 3,199999999... . Если пропустить
            // стык, очередь начнётся со второго кадра уже с обрезанным слогом.
            // Общие часы для субтитра, лица и PCM. Реальный пропуск не прячем.
            for (double Cut:{3.2,6.4,9.4,11.3,14.})
                if (Time<Cut && Time+1.e-6>=Cut) Time=Cut;
        }
        if (Time+1.e-6>=Duration) Close();
        return Open();
    }
    Hero Speaker() const
    {
        return (Time>=3.2 && Time<6.4) || (Time>=11.3 && Time<14.) ? Hero::Utyug:Hero::Tsarev;
    }
    const char* Line() const
    {
        if (Time<3.2) return "Звукач спит. А ты спорил, что водка ему в плюс.";
        if (Time<6.4) return "Спор есть спор. Пою в ушках. А сведёт кто?";
        if (Time<9.4) return "Я. Звякни. Вплету в мешап Читырки.";
        if (Time<11.3) return "«Брат меня продал…»";
        if (Time<14.) return "«…за два билета в первый ряд!»";
        return Mix==Job::Kept ? "Оба голоса. Как тогда." : "Я выложил полстроки…";
    }
    const char* Prompt() const
    {
        if (Window()) return Down ? "Отпусти E, затем нажми ещё раз" : "E    Царёв   ·   Поймать звон";
        if (!Listen && Time<14.) return Mix==Job::Broken ? "Чат БПАН    /    Соло Царёва":"Гараж БПАН    /    Два голоса";
        if (Time<In) return "Бокс БПАН    ·    Накануне сходки";
        if (Time<14.) return Sampled ? "Звон попал в петлю" : "Остался живой дубль";
        return Mix==Job::Kept ? "Сейчас    /    Обе дорожки сохранены" : "Сейчас    /    В чате только голос Царёва";
    }
};
}
