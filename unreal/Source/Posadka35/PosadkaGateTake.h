// №8 «Столько зим». Обоих друзей снимаем на одной площадке.
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaGate
{
struct Take
{
    bool Open=false,Late=false,Lie=false,Hit=false;
    double T=0.;
    bool Window() const {return !Hit && T+1e-6>=3. && T+1e-6<4.;}
    bool Advance(double Dt,bool Press)
    {
        if (!Open || !std::isfinite(Dt) || Dt<=0.) return false;
        const bool WasLit=Window();
        T=std::min(10.,T+std::min(.1,Dt));
        if (Press && (WasLit || Window())) Hit=true;
        return T+1e-6>=10.;
    }
    const char* Opening() const
    {
        return Late ? "Я уже два автобуса проводил.":Lie ? "Ну, как смена на заводе?":"А я твой бит наизусть выучил.";
    }
    const char* Answer() const
    {
        if (Lie) return "Соврал я, брат. Возил для Дюши.";
        if (Late) return "Прости. Обещал первым встретить.";
        return Hit ? "Вот теперь и вторая дорожка есть.":"Дома допишем. Твоя строчка осталась.";
    }
    const char* Closing() const
    {
        if (Lie) return Hit ? "Хватит с нас Дюши. Дальше вдвоём.":"Дома расскажешь. Ключ у меня.";
        return Hit ? "Как раньше. Давай я за руль.":"Ты всё-таки приехал. Поехали, брат.";
    }
};
}
