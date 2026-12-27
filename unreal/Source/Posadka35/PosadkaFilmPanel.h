// Единая разметка выбора набора наклеек для HUD, мыши и автономных проверок.
#pragma once
#include "PosadkaFilmLibrary.h"

namespace PosadkaFilms
{
enum class Command { None, Prev, Next, Side, Scale, Compare, Cancel, Add };
struct Hit { Command Act=Command::None; int Face=0; };
struct Panel
{
    float W,H,X=-1,Y=-1;

    template<class Rectangle,class Label>
    Hit Draw(const Library& Sets,const Editor& E,Rectangle Box,Label Text) const
    {
        Hit Result;
        if (!Sets.Active()) return Result;
        constexpr unsigned Ink=0x0a141e, Slate=0x213243, White=0xf5f8ff,
                           Grey=0xb8c8da, Blue=0x21ccff, Amber=0xffcb76;
        const float L=W*.5f-608,B=H-184;
        const auto Button=[&](float U,float V,float Width,float Height,Command Act,
                              const std::string& Name,bool Selected=false,int Face=0)
        {
            const bool Over=X>=U && X<U+Width && Y>=V && Y<V+Height;
            if (Over) Result={Act,Face};
            Box(U,V,Width,Height,Over ? White : Selected ? Blue : Slate,.97f);
            Text(Name,U+Width*.5f,V+Height*.5f,16,Over || Selected ? Ink : White,Width-12,true);
        };
        const auto Num=[](int N) { return std::to_string(N); };
        const auto Padded=[&](int N) { return (N<10 ? "0" : "")+Num(N); };
        Box(L,24,298,44,Ink,.93f);
        Box(L,24,4,44,Blue,1.f);
        Text(Sets.Compared ? "БЕЗ НОВОГО НАБОРА" : "БОКС 35    /    НАБОРЫ",L+18,46,16,White,268,false);
        constexpr const char* Sides[]={"Справа","Сзади","Слева","Спереди","Сверху"};
        for (int I=0;I<5;++I)
            Button(L+620+120*I,24,116,44,Command::Side,Sides[I],Sets.Face==I+1,I+1);
        Box(L,B,1216,156,Ink,.96f);
        Box(L,B,1216,2,Blue,.86f);
        const bool OK=Sets.Fits();
        const int Current=int(E.Draft.Layers.size());
        const auto Size=Num(Current)+" + "+Num(Sets.Added())+" / "+Num(Editor::Limit);
        Text(Padded(Sets.Current()+1)+"  /  "+Padded(Sets.Count()),L+20,B+28,17,Blue,103,false);
        Text(Sets.Name(),L+20,B+63,27,White,394,false);
        Text(OK ? "Слои     "+Size : "Не хватает места     "+Size,L+20,B+116,16,OK ? Grey : Amber,358,false);
        Button(L+420,B+18,57,49,Command::Prev,"<");
        Button(L+482,B+18,57,49,Command::Next,">");
        Button(L+551,B+18,305,49,Command::Scale,Sets.AutoFit ? "F     По размеру кузова" : "F     Исходный размер",Sets.AutoFit);
        Button(L+868,B+18,328,49,Command::Compare,"Пробел     Сравнить",Sets.Compared);
        Text("Tab    Ракурс",L+421,B+108,16,Grey,126,false);
        Button(L+551,B+84,305,49,Command::Cancel,"Backspace     Отмена");
        if (OK && !Sets.Compared)
            Button(L+868,B+84,328,49,Command::Add,"Enter     Добавить в редактор",true);
        else Text(Sets.Compared ? "Отпустите для возврата" : "Лимит слоёв превышен",L+1032,B+108,16,Amber,304,true);
        return Result;
    }
    Hit Pick(const Library& Sets,const Editor& E) const
    {
        const auto Skip=[](auto&&...){};
        return Draw(Sets,E,Skip,Skip);
    }
};
}
