// №30. На экране и в монтажном листе один и тот же такт.
#pragma once
#include "PosadkaDelights.h"

namespace PosadkaDelights
{
inline const char* Source(const Take& V)
{
    if (V.Mix==2) return "Куплет без шагов";
    if (V.Mix==3) return "Балкон  /  Шаги и стук";
    return "Балкон  /  Шаги друзей";
}

template<class Rect,class Label>
void Display(const Take& V,float W,float H,Rect Box,Label Print)
{
    if (!V.Active()) return;
    constexpr unsigned Ink=0x0b1621,Paper=0xfffaf1,Teal=0x7deadd,Dim=0x324857,Amber=0xffc672,Red=0xff998a;
    const float M=W*.5f;
    const auto Panel=[&](float Depth)
    {
        Box(M-572,H-Depth,1144,Depth-10,Ink);
        Box(M-572,H-Depth,5,Depth-10,Teal);
    };
    const auto Row=[&](const char* Words,float Y,float Size,unsigned Color)
    {
        Print(Words,M,H-Y,Size,1096,Color);
    };
    if (V.Now==Phase::Ready)
    {
        Panel(136);
        Row("E    Запусти запись Царёва",108,30,Teal);
        Row("На каждую вспышку жми E один раз. Попади в 4 из 6, включая шестую.",72,25,Paper);
        Row(V.Together ? "Друзья записали шаги вместе. Проведи Леру к соло.":
            V.Mix==2 ? "В чистом куплете нет шагов. Следи за светом.":
            "На записи остался отсчёт Утюга. Соло требует совместных шагов.",36,23,Amber);
        return;
    }
    if (V.Now==Phase::Show)
    {
        Panel(112);
        const int Current=V.Next();
        const bool Lit=V.Lit(Current);
        const bool Tried=Current<6 && (V.Tried&(1u<<Current));
        const bool Hit=Tried && (V.Hits&(1u<<Current));
        const bool Act=Lit && !Tried;
        // Шкала подходит к цели до вспышки. После вспышки гаснет к концу
        // допустимого окна. Удача и промах отмечены текстом и цветом.
        for (int I=0;I<6;++I)
        {
            const unsigned Bit=1u<<I;
            const bool Good=V.Hits&Bit,Miss=!Good && (I<Current || (V.Tried&Bit));
            const float X=M-537+180.f*I;
            const bool Bright=Act && I==Current;
            const auto Color=Good ? Teal:Miss ? Red:Bright ? Amber:Dim;
            Box(X,H-65,171,40,Color);
            if (Current==I && !Tried)
            {
                const double A=V.Beat(I)-V.T;
                const float Progress=float(std::clamp(Lit ? (A+.22)/.44:(.58-A)/.36,0.,1.));
                if (Progress>.001f) Box(X,H-22,171*Progress,6,Amber);
            }
        }
        Print(Source(V),M-366,H-87,24,353,Paper);
        Print(Current==6 ? (V.Marked() ? "Готово":"Ещё раз?"):
            Tried ? (Hit ? "В такт":"Рано"):Act ? "E    СЕЙЧАС":"Жди вспышку",
            M,H-87,30,314,Act ? Amber:Hit ? Teal:Tried ? Red:Paper);
        Print("4 из 6, шестая нужна",M+366,H-87,24,353,Amber);
        constexpr const char* Steps[]={"1","2","3","4","5","6   ФИНАЛ"};
        constexpr const char* Good[]={"1   Точно","2   Точно","3   Точно","4   Точно","5   Точно","6   Точно"};
        constexpr const char* Miss[]={"1   Мимо","2   Мимо","3   Мимо","4   Мимо","5   Мимо","6   Мимо"};
        for (int I=0;I<6;++I)
        {
            const unsigned Bit=1u<<I;
            const bool Done=(V.Tried&Bit) || I<Current;
            Print((V.Hits&Bit) ? Good[I]:Done ? Miss[I]:Steps[I],M-451.5f+180.f*I,H-45,25,157,
                Done || (Act && I==Current) ? Ink:Paper);
        }
        return;
    }
    if (V.Now==Phase::Choose)
    {
        Panel(136);
        Row(V.Solo() ? "Соло Леры открыто. Пока она на сцене, Вики заберёт зарплату.":
            V.Together ? "Для соло нужны 4 вспышки, обязательно шестая.":
            "Для соло нужны совместные шаги с балкона.",109,24,Paper);
        Row(V.Solo() ? "1   Долю Лере          2   Забрать всё          3   Соло Леры":
            "1   Долю Лере          2   Забрать всё",72,29,Teal);
        Row("E    Повторить номер          R    С начала          Backspace    Выйти",35,23,Amber);
        return;
    }
    if (V.Now==Phase::Review)
    {
        Panel(107);
        Row(V.Ticket() ? "Лера договорилась с прачечной «Старлета».":
            V.Choice==2 ? "Утюг оставил выручку себе.":"Лера получила долю Утюга.",80,27,Paper);
        Row("E    Подтвердить          R    Начать заново          Backspace    Выйти",40,25,Teal);
        return;
    }
    Panel(85);
    Print(Speaker(V),M-463,H-47,24,144,Teal);
    Print(Line(V),M+76,H-47,29,919,Paper);
}
}
