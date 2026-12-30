#pragma once
#include "PosadkaDawn.h"
namespace PosadkaDawn
{
// Совпадает с раскладкой титров для внешней пробы. Все размеры в холсте UE.
template<class Rect,class Label>
void Display(const Take& V,float W,float H,Rect Box,Label Print)
{
    if (!V.Inside()) return;
    constexpr unsigned Ink=0x0b1621,Paper=0xfffaf1,Teal=0x7deadd,Amber=0xffc672;
    const float M=W*.5f;
    const bool Prompt=V.Ready() || V.Now==Phase::Ask || V.Now==Phase::Count;
    const float Top=H-(Prompt ? 124:88);
    Box(M-557,Top,1114,H-Top-12,Ink);
    Box(M-557,Top,5,H-Top-12,Teal);
    if (!Prompt)
    {
        Print(Friend(V) ? "УТЮГ":"ЦАРЁВ",M-454,H-50,25,154,Teal);
        Print(Line(V),M+83,H-50,30,897,Paper);
    }
    else if (V.Now==Phase::Ask)
    {
        Print("Царёв    ·    Стукни два раза, как тогда. Я попробую.",M,H-92,30,1060,Paper);
        Print("1    Дать отсчёт          2    Остаться рядом в тишине",M,H-46,27,1060,Teal);
    }
    else if (V.Now==Phase::Count)
    {
        Print(V.Missed ? "Не в такт. Царёв подождёт.":V.Duet() ? "Две доли записаны":
            V.Notes ? "E    Второй удар":"E    Первый удар",M,H-92,30,1030,V.Missed ? Amber:Paper);
        const auto X=[&](double T){return M+430.f*(float(T)-1);};
        Box(X(0),H-57,860,17,0x415565);
        for (int I:{0,1}) Box(X(Take::Start(I)),H-57,215,17,I<V.Notes ? Paper:Teal);
        Box(X(V.T)-4,H-63,8,29,Amber);
    }
    else
    {
        Print(V.Duet() ? "Царёв сохранил два стука для нового мешапа.":"Лекарства у Царёва. Утюг остался до утра.",
            M,H-92,30,1060,Paper);
        Print("E    В журнал        R    Повторить разговор        Backspace    К машине",M,H-46,25,1060,Teal);
    }
}
}
