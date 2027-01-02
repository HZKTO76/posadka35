#pragma once

namespace PosadkaChapters
{
// №41–45. Следующее звуковое событие заменяет весь буфер предыдущего.
// Пока звучит помощь, запоминаем последнее осознанное нажатие. Это
// локальная часть дубля. В журнал попадает только результат самого QTE.
struct RetryLine
{
    static constexpr int LimitMs=2300;
    // В обоих событиях Miss после окна дубля остаётся хвост стереобуфера.
    static constexpr int EventMs=LimitMs+100;
    // №43–45. Голос до 1900 мс, остаток события отдан звуку двора.
    static constexpr int WorkshopMs=2000;
    enum class Action { None, Repeat, Assist, Change };
    Action Pending=Action::None;

    Action Read(double At,int Key,bool Use,bool CanChange,int HoldMs=EventMs)
    {
        if (Use) Pending=Action::Repeat;
        else if (Key==2) Pending=Action::Assist;
        else if (CanChange && Key==1) Pending=Action::Change;
        if (At+1.e-6<HoldMs*.001) return Action::None;
        const auto Chosen=Pending;
        Pending=Action::None;
        return Chosen;
    }
};
}
