// №26. Единая разметка для игрового холста и монтажа контрольного дубля.
#pragma once
#include "PosadkaShift.h"

namespace PosadkaShift
{
template<class Rect,class Text>
void Display(const Take& S,float W,float H,Rect Bar,Text Print)
{
    if (!S.Active()) return;
    constexpr unsigned Ink=0x0b1621,White=0xf6f4ea,Green=0x7deadd,Amber=0xffc672,Grey=0xb3c4d4;
    const float M=W*.5f;
    const auto Panel=[&](float Height)
    {
        Bar(M-555,H-Height-18,1110,Height,Ink);
        Bar(M-555,H-Height-18,5,Height,Green);
    };
    if (S.Now==Phase::Search)
    {
        Panel(98);
        Print(Request(S.Target),M-155,H-87,31,740,White);
        Print("A  /  D    Листать            E    Сверить чек",M-155,H-46,26,740,Green);
        Print(Ticket(S.Selected),M+368,H-67,35,315,Amber);
    }
    else if (S.Now==Phase::Slide)
    {
        Panel(86);
        const char* Prompt=S.Caught ? "Поймал!" : S.Pressed ? "Рано!" :
            S.Window() ? "E    Лови!" : S.T<.65 ? "Жди метки" : "Поздно!";
        Print(Prompt,M-365,H-62,37,325,S.Caught || S.Window() ? Green:Amber);
        const char* Tip=S.Caught ? "Стакан остановился у края." :
            S.Pressed || S.T>=(S.Hurt ? 1.10:1.25) ? "Осторожно, горячий чай!" :
            S.Hurt ? "Кисть болит. Нажми E в коротком окне":"Нажми E, когда метка войдёт в полосу";
        Print(Tip,M+168,H-80,25,690,White);
        const auto X=[&](double T){return M-173+float(T/1.5)*684;};
        Bar(X(0),H-55,684,14,0x42566a);
        Bar(X(.65),H-55,X(S.Hurt ? 1.10:1.25)-X(.65),14,Green);
        Bar(X(std::clamp(S.T,0.,1.5))-4,H-63,8,30,White);
    }
    else if (S.Now==Phase::Decide)
    {
        Panel(128);
        Print("1    Вступиться за Вики",M-258,H-108,30,485,White);
        Print("2    Ударить посетителя",M+257,H-108,30,485,Amber);
        Print(S.Trusted ? "3    Показать клеймо и позвать администратора":
            "3    Нужны доверие отца Вики и клеймо на птице",M,H-56,29,1050,S.Trusted ? Green:Grey);
    }
    else if (S.Now==Phase::Review)
    {
        Panel(106);
        Print(S.Clean() ? "Вики поручилась за тебя. Данк откроет чёрный ход.":
            S.Choice==2 ? "Вики заперла дверь. Адрес Билла у тебя.":
            "Билл в седьмом ФАПе. Придётся идти через приёмную.",M,H-94,31,1050,White);
        Print("E    Записать в журнал          R    Повторить          Backspace    Выйти",M,H-48,25,1050,Green);
    }
    else
    {
        Panel(70);
        Print(Who(S),M-422,H-53,23,224,Green);
        Print(Line(S),M+118,H-53,30,825,White);
    }
}
}
