#pragma once
#include "PosadkaSteps.h"
namespace PosadkaSteps
{
inline const char* Count(double T,unsigned Late=0)
{
    constexpr const char* Words[]={"Раз","Два","Три","Четыре","Пять","Шесть"};
    if (T*1000.+1.e-6>=FootMs(5,Late)+760) return "";
    for (int I=5;I>=0;--I)
        if (T*1000.+1.e-6>=FootMs(I,Late)) return Words[I];
    return "";
}
template<class Rect,class Label>
void Display(const Take& V,float W,float H,Rect Box,Label Print)
{
    if (!V.Active()) return;
    constexpr unsigned Ink=0x0b1621,Paper=0xfffaf1,Teal=0x7deadd,Dim=0x425868,Amber=0xffc672;
    const float M=W*.5f;
    const auto Panel=[&](float D)
    {
        Box(M-572,H-D,1144,D-10,Ink);
        Box(M-572,H-D,5,D-10,Teal);
    };
    const auto Row=[&](const char* P,float Y,float Size,unsigned Color)
    {
        Print(P,M,H-Y,Size,1096,Color);
    };
    if (V.Now==Phase::Wait || V.Now==Phase::Stride)
    {
        Panel(119);
        for (int I=0;I<6;++I)
        {
            const bool Current=V.Done==I;
            Box(M-540+181.f*I,H-106,174,7,I<V.Done ? Teal:Current ? Amber:Dim);
        }
        if (V.Now==Phase::Stride)
        {
            Row(V.Braced ? "Утюг подставил плечо":V.Left() ? "Левая":"Правая",75,27,Teal);
            Row("Перенеси вес. Следующий шаг после остановки.",37,23,Paper);
            return;
        }
        const bool Wait=!V.Braced && V.T<V.Open()-1.e-7;
        Row(Wait ? "Дождись опоры":V.Left() ? "A    Шаг левой":"D    Шаг правой",75,29,Wait ? Amber:Teal);
        Row(V.Braced ? "Утюг держит. Шагни, когда будешь готов.":
            V.Beat() ? "Сейчас в такт!          E    Опереться на Утюга":
            "E    Опереться на Утюга          Иди без спешки или в такт.",37,24,Paper);
        return;
    }
    if (V.Now==Phase::Ready)
    {
        Panel(101);
        Row("E    Записать куплет у перил",73,29,Teal);
        Row("R    Начать с порога          Backspace    Вернуться к машине",34,22,Paper);
        return;
    }
    if (V.Now==Phase::Choose || V.Now==Phase::Review)
    {
        Panel(134);
        Row(V.Saved() ? (V.Together() ? "Вики услышит шесть шагов. У неё есть идея для выхода.":
            V.Mix==2 ? "Только куплет Царёва":"Отсчёт Утюга остался на записи"):
            "Что отправить Вики в «Дилайтс»?",106,26,Paper);
        Row(V.Echo ? "1    С отсчётом          2    Только куплет          3    Отсчёт и два стука":
            "1    С отсчётом          2    Только куплет",71,27,Teal);
        Row(V.Saved() ? "E    Отправить          Цифры    Слушать ещё          R    Сначала          Backspace    Выйти":
            "Сначала послушай. Запись можно поменять.",32,22,Amber);
        return;
    }
    if (V.Now==Phase::Play)
    {
        Panel(98);
        Row(V.Mix==2 ? "Царёв    /    Чистый куплет":V.Mix==3 ?
            "Царёв и Утюг    /    Две доли":"Царёв и Утюг    /    Отсчёт",74,25,Teal);
        const char* Word=V.Mix==2 ? "":Count(V.T,V.Late);
        if (*Word) Row(Word,42,24,Paper);
        Box(M-505,H-24,1010,5,Dim);
        const float Length=1010.f*float(V.Fraction());
        if (Length>.1f) Box(M-505,H-24,Length,5,Teal);
        return;
    }
    Panel(84);
    Print(PartnerLine(V) ? "УТЮГ":"ЦАРЁВ",M-455,H-47,25,150,Teal);
    Print(Line(V),M+84,H-47,30,910,Paper);
}
}
