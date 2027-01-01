// №91. После поездки в будку Утюг узнаёт паузу между ударами.
// Время отсчитывается по показанному кадру. Нужны отдельные нажатия E.
#pragma once
#include <cmath>

namespace PosadkaChapters
{
struct WallReply
{
    enum class State {Idle,Example,Ready,First,Miss,Matched};
    State Now=State::Idle;
    double T=0.;
    bool Active() const {return Now!=State::Idle;}
    bool Matched() const {return Now==State::Matched;}
    bool Window() const {return Now==State::First && T+1.e-6>=.28 && T+1.e-6<.46;}
    const char* Prompt() const
    {
        switch (Now)
        {
        case State::Example:
            if (T<.09) return "Прислушайся к стене";
            return T<.46 ? "Царёв за стеной     •":"Царёв за стеной     •    •";
        case State::Ready:return "E     Ответь двумя ударами, как Антон";
        case State::First:return Window() ? "E     Сейчас, второй удар!":"Первый удар. Выжди паузу";
        case State::Miss:return "E     Не тот ритм. Послушать ещё раз";
        case State::Matched:return "Царёв узнал стук Антона. Нажми 1, чтобы остаться вместе";
        default:return "E     Послушать, как Царёв стучит за стеной";
        }
    }
    // Номер звука для микшера. Результат ждёт явного решения 1 или 2.
    int Step(double Dt,bool Key)
    {
        if (!(Dt>0.) || !std::isfinite(Dt) || Matched()) return 0;
        if (Now==State::Example)
        {
            T+=Dt;
            if (T+1.e-6>=.8) {Now=State::Ready;T=0.;}
        }
        else if (Now==State::First)
        {
            if (Key)
            {
                const bool Ok=Window();
                Now=Ok ? State::Matched:State::Miss;
                T=0.;return Ok ? 3:4;
            }
            T+=Dt;
            if (T+1.e-6>=.46) {Now=State::Miss;T=0.;}
        }
        else if (Key)
        {
            T=0.;
            if (Now==State::Ready) {Now=State::First;T=Dt;return 2;}
            Now=State::Example;return 1;
        }
        return 0;
    }
};
}
