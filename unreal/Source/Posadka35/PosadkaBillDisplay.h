// №27. Подсказки привязаны к направлению взгляда, единицы холста UE.
#pragma once
#include "PosadkaBill.h"

namespace PosadkaBill
{
template<class Rect,class Text>
void Display(const Take& V,float W,float H,Rect Bar,Text Print)
{
    if (!V.Active()) return;
    const float M=W*.5f;
    constexpr unsigned Ink=0x0b1621,Paper=0xfffaf1,Teal=0x7deadd,Amber=0xffc672,Grey=0xb3c4d4;
    const auto Panel=[&](float Size)
    {
        Bar(M-552,H-Size-14,1104,Size,Ink);
        Bar(M-552,H-Size-14,5,Size,Teal);
    };
    const auto Pair=[&](const char* First,const char* Second,unsigned Color=0x7deadd)
    {
        Panel(104);
        Print(First,M,H-87,31,1050,Paper);
        Print(Second,M,H-44,27,1050,Color);
    };
    switch (V.Now)
    {
    case Phase::Push:
        Pair("Вывези пациента из-под окон","W    Вперёд            S    Тормоз");
        break;
    case Phase::Shots:
    {
        Panel(100);
        const char* Tip=V.Caught ? "Тормоз сработал":V.PressedAt>=0. ?
            (V.PressedAt<.5 ? "Слишком рано":"Слишком поздно"):
            V.Window() ? "E    Перехвати поручень!":V.T<.5 ? "Приготовься": "Колесо зацепилось!";
        Print(Tip,M,H-86,34,1010,V.Caught || V.Window() ? Teal:Amber);
        const auto X=[&](double T){return M+float(T-.9)*520;};
        Bar(X(0),H-54,936,15,0x47596a);
        Bar(X(.5),H-54,X(V.Limit())-X(.5),15,Teal);
        Bar(X(std::min(V.T,1.8))-4,H-60,8,27,Paper);
        break;
    }
    case Phase::Jam:
        Panel(100);
        Print(V.Hurt ? "Кисть болит. Удерживай E, Данк поможет.":"Колесо заклинило. Удерживай E, чтобы приподнять раму.",
            M,H-86,31,1050,Paper);
        Bar(M-440,H-53,880,14,0x47596a);
        if (V.Pressure>0.) Bar(M-440,H-53,880.f*float(V.Pressure),14,Amber);
        break;
    case Phase::Fork:
        Pair("1    Через приёмную справа",V.Trusted ? "2    Данк откроет запасной выход слева. Вывести медсестру":
            "Запасной выход заперт. Нужна помощь Вики на смене.",V.Trusted ? Teal:Grey);
        break;
    case Phase::Run:
    {
        const char* Guide=V.Y>=679. ? "W    Довези пациента до конца коридора":
            V.Aligned() ? "W    Прямо в проём":V.X<V.Center() ? "A    Подай левее":"D    Подай правее";
        const float Origin=M+264;
        Panel(104);
        Print(V.Stuck ? "Впереди косяк. Сдвинь каталку.":
            V.Choice==2 ? "К запасному выходу":"В приёмную",M-263,H-88,29,510,V.Stuck ? Amber:Paper);
        Print(Guide,M-263,H-45,26,510,Teal);
        if (V.Y<679.)
        {
            // Контур допуска с запасом до косяка, штрих — положение центра.
            Bar(Origin-259,H-76,518,18,0x47596a);
            Bar(Origin-float(V.Center()+39.)*1.4f,H-76,109.2f,18,Teal);
            Bar(Origin-float(V.X)*1.4f-5,H-86,10,38,Paper);
            Print("A  /  D    Вбок       W    Вперёд       S    Тормоз",Origin,H-31,22,507,Grey);
        }
        else Print("Данк принимает каталку",Origin,H-67,26,500,Grey);
        break;
    }
    case Phase::Bag:
        Bar(M-552,14,1104,72,Ink);
        Bar(M-552,14,5,72,Teal);
        Print(Who(V),M-435,50,25,184,Teal);
        Print(Line(V),M+103,50,31,861,Paper);
        break;
    case Phase::Shelter:
        Pair(Line(V),V.T>=2.-1.e-6 ? "E    Вернуться за Биллом":Who(V));
        break;
    case Phase::Review:
        Pair(V.Choice==2 ? "Медсестра дала адрес аптеки и номер дежурной машины.":
            "Пациенты в укрытии. За лекарством придётся ехать дальше.",
            "E    Записать в журнал          R    Повторить          Backspace    Выйти");
        break;
    default:
        Panel(72);
        Print(Who(V),M-435,H-50,25,184,Teal);
        Print(Line(V),M+103,H-50,31,861,Paper);
        break;
    }
}
}
