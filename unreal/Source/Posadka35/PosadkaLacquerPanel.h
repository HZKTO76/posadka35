// Колер кузова и дисков. Размеры в единицах AHUD, слева от машины остаётся одна колонка.
#pragma once

#include "PosadkaPaintStudio.h"
#include "PosadkaReveal.h"
#include <string>

namespace PosadkaLacquer
{
enum class Action { None, Slider, Color, Coating, Toggle, Reset, Compare, Apply, Close, Zone, CopyBody, CopyAxle, Nudge, SpectrumTab, Chip, Recall };
struct Hit
{
    Action Act=Action::None;
    int Index=0, Value=0;
};

struct Panel
{
    float W,H,X=-1,Y=-1;
    PosadkaStyle::Rise Entrance{};
    bool Wheel=false;
    static constexpr float Left=36, Span=360, Rail=Left+18, Length=Span-36;
    static constexpr float CardX=84, CardW=342, CardH=548, WheelRail=CardX+38, WheelLength=CardW-76;
    bool InPanel() const { return Inside(Left,Top(),Span,672); }

    // После захвата шкалы указатель можно увести за край колонки.
    int Read(int Axis) const
    {
        const float T=std::clamp(Wheel ? (X-WheelRail)/WheelLength : (X-Rail)/Length,0.f,1.f);
        return int(std::lround((Axis==0 ? 360 : 100)*T));
    }

    template<class PaintBox,class PaintText>
    Hit Draw(const Editor& E,int Charge,PaintBox Box,PaintText Text) const
    {
        return Layout<true>(E,Charge,Box,Text);
    }

    Hit Pick(const Editor& E) const
    {
        if (!InPanel()) return {};
        const auto Skip=[](auto&&...){};
        return Layout<false>(E,-1,Skip,Skip);
    }

    bool InPanel(const Studio& S) const
    {
        if (!Visible(S)) return false;
        if (Wheel)
        {
            if (Inside(CardX,WheelTop(),CardW,CardH) || Inside(CardX+329,Bottom(),196,42)) return true;
            return !S.Comparing && (Inside(CardX,Bottom(),325,42) || Inside(W-417,Bottom(),333,42));
        }
        if (InPanel()) return true;
        if (S.Comparing || S.BodyOnly) return false;
        return Inside(ZonesX,Top(),ZonesWidth,78) || (S.Zone>0 && Inside(W-420,Bottom(),384,42));
    }

    template<class PaintBox,class PaintText>
    Hit Draw(const Studio& S,int Charge,PaintBox Box,PaintText Text) const
    {
        if (!Visible(S)) return {};
        return Layout<true>(S.Page(),Charge,Box,Text,&S);
    }

    Hit Pick(const Studio& S) const
    {
        if (!InPanel(S)) return {};
        const auto Skip=[](auto&&...){};
        return Layout<false>(S.Page(),-1,Skip,Skip,&S);
    }

private:
    static constexpr unsigned White=0xf6f8fc, Ink=0x0c1621, Slate=0x253247, Soft=0xb8cbdb,
        Sky=0x21ccff, Gold=0xffdb55, Rule=0x657387;
    static constexpr float Mid=Left+Span*.5f, ZonesX=Left+Span+16, ZonesWidth=444;
    static bool Visible(const Studio& S)
    {
        return S.Active && S.Zone>=0 && S.Zone<int(S.Pages.size()) && S.Page().Active;
    }
    float Top() const { return (H-672)*.5f+Entrance.Offset; }
    float WheelTop() const { return (H-CardH)*.5f+Entrance.Offset; }
    float Bottom() const { return H-66+Entrance.Offset; }
    bool Inside(float U,float V,float B,float D) const
    {
        return Entrance.Alpha>0.f && X>=U && X<U+B && Y>=V && Y<V+D;
    }

    static std::string Code(int RGB)
    {
        std::string S="#000000";
        for (int I=6; I>0; --I,RGB>>=4) S[I]="0123456789ABCDEF"[RGB&15];
        return S;
    }

    template<class PaintBox>
    void Track(const Editor& E,int Axis,float V,bool Over,PaintBox Box) const
    {
        const float T=E.Value[Axis]/(Axis==0 ? 360.f : 100.f);
        const float X0=Wheel ? WheelRail : Rail, Width=Wheel ? WheelLength : Length;
        const float Knob=X0+Width*T;
        if (Axis<3)
        {
            // Как в painteditor.js, тон не темнеет при нулевой яркости.
            const int Steps=Axis==0 ? 108 : 54;
            for (int I=0; I<Steps; ++I)
            {
                const float P=float(I)/(Steps-1);
                const int Value=int(std::lround(100*P));
                const int RGB=Axis==0 ? FromHSV(int(std::lround(360*P)),100,100) :
                    Axis==1 ? FromHSV(E.Value[0],Value,100) : FromHSV(E.Value[0],E.Value[1],Value);
                Box(X0+I*(Width/Steps),V-5,Width/Steps,10,RGB,1);
            }
        }
        else
        {
            Box(X0,V-3,Width,6,Wheel ? Soft : Rule,1);
            if (T>0) Box(X0,V-3,Width*T,6,Wheel ? White : E.Focus==Axis ? Sky : Soft,1);
        }
        Box(Knob-5,V-11,10,22,Ink,1);
        Box(Knob-3,V-9,6,18,Over || E.Drag==Axis ? Gold : White,1);
    }

    // На 1280×720 правый край ряда — 856, уведомления кассы начинаются с 865.
    template<bool Paint,class PaintBox,class PaintText>
    Hit Zones(const Studio& S,PaintBox Box,PaintText Text) const
    {
        Hit Result;
        const float T=Top();
        if constexpr (Paint)
        {
            Box(ZonesX,T,ZonesWidth,26,Ink,.96f);
            Text("Q / E    Зона",ZonesX+42,T+13,14,Sky,78,true);
            Text("ПЕРЕДНЯЯ ОСЬ",ZonesX+177,T+13,14,Soft,164,true);
            Text("ЗАДНЯЯ ОСЬ",ZonesX+357,T+13,14,Soft,164,true);
        }
        for (int I=0; I<int(S.Pages.size()); ++I)
        {
            const float U=ZonesX+90*I;
            const bool Over=Inside(U,T+26,84,52);
            if (Over) Result={Action::Zone,I};
            if constexpr (Paint)
            {
                const bool Selected=I==S.Zone;
                Box(U,T+26,84,52,Selected ? Sky : (Over ? White : Slate),.98f);
                Box(U+8,T+32,68,15,Ink,1);
                Box(U+9,T+33,66,13,S.Pages[I].RGB(),1);
                Text(I==0 ? "Кузов" : (I%2 ? "Основа" : "Обод"),U+42,T+62,17,
                     Selected || Over ? Ink : White,74,true);
            }
        }
        if (S.Zone==0) return Result;
        const auto Copy=[&](float U,float B,Action Act,const char* Key,const char* Label)
        {
            const float V=Bottom();
            const bool Over=Inside(U,V,B,42);
            if (Over) Result={Act};
            if constexpr (Paint)
            {
                Box(U,V,B,42,Over ? White : Slate,.98f);
                Box(U+8,V+7,28,28,Ink,1);
                Text(Key,U+22,V+21,17,Sky,24,true);
                Text(Label,U+46,V+21,17,Over ? Ink : White,B-54,false);
            }
        };
        Copy(W-420,156,Action::CopyBody,"B","Как кузов");
        Copy(W-260,224,Action::CopyAxle,"Z",S.Zone<=2 ? "На заднюю ось" : "На переднюю ось");
        return Result;
    }

    template<bool Paint,class PaintBox,class PaintText>
    void Swatches(const Editor& E,float Start,float T,Hit& Result,PaintBox Box,PaintText Text) const
    {
        const int RGB=E.RGB();
        const std::array<int,3> Surface={E.Value[3],E.Value[4],E.Value[5]};
        const float Pitch=E.CompactBody ? 34 : 40;
        for (int I=0; I<E.ColorCount(); ++I)
        {
            const float U=Start+(I%6)*55,V=T+138+(I/6)*Pitch;
            const bool Over=Inside(U,V,49,Pitch-4);
            if (Over) Result={Action::Color,I};
            if constexpr (Paint)
            {
                const bool Selected=RGB==E.Swatch(I).RGB, On=E.Focus==I;
                Box(U,V,49,Pitch-4,Over ? White : (On ? Sky : Rule),1);
                const float Edge=On || Over ? 3.f : 1.f;
                Box(U+Edge,V+Edge,49-2*Edge,Pitch-4-2*Edge,E.Swatch(I).RGB,1);
                if (Selected)
                {
                    Box(U+32,V+Pitch-19,12,10,Ink,1);
                    Box(U+34,V+Pitch-17,8,6,White,1);
                }
            }
        }
        if constexpr (Paint)
        {
            if (Result.Act==Action::Color)
            {
                const auto& C=E.Swatch(Result.Index);
                Text(C.Name,Start,T+393,16,White,220,false);
                Text(Code(C.RGB),Start+280,T+393,16,Sky,88,true);
            }
            else
            {
                Text("ПОКРЫТИЕ",Start,T+393,14,Soft,100,false);
                Box(Start+104,T+393,Length-104,1,Rule,.6f);
            }
        }
        for (int I=0; I<int(Coats.size()); ++I)
        {
            const float U=Start+(I%2)*164,V=T+410+(I/2)*35;
            const bool Over=Inside(U,V,160,32);
            if (Over) Result={Action::Coating,I};
            if constexpr (Paint)
            {
                const auto& C=Coats[I];
                const bool Selected=Surface==C.Surface;
                Box(U,V,160,32,Over ? White : (Selected ? Sky : Slate),1);
                if (E.Focus==E.ColorCount()+I) Box(U,V,3,32,White,1);
                Box(U+9,V+6,26,20,Ink,1);
                Box(U+10,V+7,24,18,RGB,1);
                // Чёткая полоса света на лаке, широкий слабый блик у сатина.
                Box(U+10,V+10,24,8-C.Surface[1]*.06f,White,.06f+C.Surface[2]*.005f);
                if (C.Surface[0]==100)
                {
                    Box(U+10,V+14,24,6,Ink,.86f);
                    Box(U+10,V+20,24,2,White,.82f);
                }
                else if (C.Surface[0]>=70)
                {
                    for (int J=0; J<5; ++J)
                        Box(U+12+J*4,V+16+(J*3)%6,2,2,White,.7f);
                }
                else if (C.Surface[0]>30)
                {
                    Box(U+10,V+14,24,3,0x92e3ff,.43f);
                    Box(U+10,V+17,24,4,0xf4a2e2,.35f);
                }
                Text(C.Name,U+44,V+16,17,Over || Selected ? Ink : White,110,false);
            }
        }
    }

    template<bool Paint,class PaintBox,class PaintText>
    void SpectrumGrid(const Studio& S,float U,float V,Hit& Result,PaintBox Box,PaintText Text) const
    {
        constexpr float Cell=18,GridY=72,GridH=Cell*Spectrum::Rows;
        const auto& E=S.Page();
        const auto Outline=[&](float L,float TopY,float Size,unsigned ColorRGB)
        {
            Box(L,TopY,Size,2,ColorRGB,1);
            Box(L,TopY+Size-2,Size,2,ColorRGB,1);
            Box(L,TopY+2,2,Size-4,ColorRGB,1);
            Box(L+Size-2,TopY+2,2,Size-4,ColorRGB,1);
        };
        if constexpr (Paint)
        {
            Text("БЫЛО",U,V+15,14,Soft,59,false);
            Text("НЕДАВНИЕ",U+68,V+15,14,Soft,118,false);
            Text("1 – 8",U+280,V+15,14,Soft,43,true);
            Box(U,V+29,56,30,Rule,1);
            Box(U+1,V+30,54,28,E.OriginalRGB(),1);
        }
        for (int I=0;I<int(S.Recent.size());++I)
        {
            const float L=U+68+32*I;
            const bool Over=S.Recent[I]>=0 && Inside(L,V+29,30,30);
            if (Over) Result={Action::Recall,I};
            if constexpr (Paint)
            {
                Box(L,V+29,30,30,Over ? White : Rule,1);
                if (S.Recent[I]<0)
                {
                    Box(L+1,V+30,28,28,Slate,1);
                    Box(L+10,V+43,10,2,Rule,1);
                }
                else Box(L+2,V+31,26,26,S.Recent[I],1);
            }
        }
        const bool Over=Inside(U,V+GridY,Length,GridH);
        if (Over)
        {
            const int Col=int((X-U)/Cell),Row=int((Y-V-GridY)/Cell);
            Result={Action::Chip,Row*Spectrum::Columns+Col};
        }
        if constexpr (Paint)
        {
            const int Selected=E.RGB();
            int Mark=-1;
            for (int I=0;I<Spectrum::Count;++I)
            {
                const int RGB=Spectrum::RGB(I);
                if (RGB==Selected) Mark=I;
                Box(U+(I%Spectrum::Columns)*Cell,V+GridY+(I/Spectrum::Columns)*Cell,Cell,Cell,RGB,1);
            }
            const auto MarkCell=[&](int I,unsigned ColorRGB)
            {
                const float L=U+(I%Spectrum::Columns)*Cell,Z=V+GridY+(I/Spectrum::Columns)*Cell;
                Outline(L-2,Z-2,Cell+4,Ink);
                Outline(L,Z,Cell,ColorRGB);
            };
            if (Mark>=0) MarkCell(Mark,White);
            if (Over && Result.Index!=Mark) MarkCell(Result.Index,Sky);
            const bool History=Result.Act==Action::Recall;
            const int RGB=Over ? Spectrum::RGB(Result.Index) : History ? S.Recent[Result.Index] : Selected;
            Box(U,V+355,44,24,RGB,1);
            Text(Code(RGB),U+54,V+367,17,White,94,false);
            Text(History ? "Недавний цвет" : Over ? "Выбрать цвет" : "Стрелки    Оттенок",
                U+240,V+367,15,Soft,166,true);
        }
    }

    // У метки колеса оставляем арку свободной. Верхний ряд выбирает зону,
    // нижняя полоса доступна и при удержании сравнения мышью.
    template<bool Paint,class PaintBox,class PaintText>
    Hit WheelLayout(const Studio& S,int Charge,PaintBox Box,PaintText Text) const
    {
        const auto& E=S.Page();
        const float T=WheelTop(),Middle=CardX+CardW*.5f;
        Hit Result{};
        const auto Button=[&](float U,float V,float B,Action Act,const char* Label,bool Primary=false)
        {
            const bool Over=Inside(U,V,B,42);
            if (Over) Result={Act};
            if constexpr (Paint)
            {
                Box(U,V,B,42,Over ? White : Primary ? Sky : Ink,Over ? 1.f : .84f);
                Text(Label,U+B*.5f,V+21,16,Over || Primary ? Ink : White,B-14,true);
            }
        };
        Button(CardX+329,Bottom(),196,Action::Compare,S.Comparing ? "Отпустите для возврата" : "Пробел    Сравнить",S.Comparing);
        if (S.Comparing)
        {
            if constexpr (Paint)
            {
                Box(CardX,T,CardW,44,Ink,.84f);
                Box(CardX+10,T+8,34,28,E.OriginalRGB(),1);
                Text("ДО ИЗМЕНЕНИЙ",CardX+56,T+22,16,White,164,false);
                Text(Code(E.OriginalRGB()),CardX+290,T+22,16,Soft,90,true);
            }
            return Result;
        }
        if constexpr (Paint)
        {
            Box(CardX,T,CardW,32,Ink,.88f);
            Text("Q / E",CardX+26,T+16,15,Soft,46,true);
            Box(CardX,T+32,CardW,42,White,.98f);
            Box(CardX,T+74,CardW,432,0x445363,.79f);
        }
        for (int I=0;I<5;++I)
        {
            const float U=CardX+52+58*I;
            const bool Over=Inside(U,T,58,32);
            if (Over) Result={Action::Zone,I};
            if constexpr (Paint)
            {
                Box(U+3,T+5,50,20,Over ? White : Rule,.94f);
                Box(U+5,T+7,46,16,S.Pages[I].RGB(),1);
                if (I==S.Zone || Over) Box(U+3,T+27,50,3,Over ? White : Sky,1);
            }
        }
        if constexpr (Paint)
        {
            constexpr const char* Title[]={"КУЗОВ","ОСНОВА  /  ПЕРЕДНЯЯ ОСЬ","ОБОД  /  ПЕРЕДНЯЯ ОСЬ",
                                           "ОСНОВА  /  ЗАДНЯЯ ОСЬ","ОБОД  /  ЗАДНЯЯ ОСЬ"};
            const int Index=Result.Act==Action::Zone ? Result.Index : S.Zone;
            Text(Title[Index],CardX+14,T+53,17,Ink,218,false);
            Text(Code(S.Pages[Index].RGB()),CardX+286,T+53,16,Slate,90,true);
        }
        if (S.SpectrumOpen) SpectrumGrid<Paint>(S,CardX+9,T+74,Result,Box,Text);
        else if (E.Palette) Swatches<Paint>(E,CardX+9,T-52,Result,Box,Text);
        else for (int I=0;I<6;++I)
        {
            const float V=T+74+65*I;
            const bool Over=Inside(CardX,V,CardW,65);
            if (Over && Y>=V+25)
            {
                if (X<WheelRail-10) Result={Action::Nudge,I,-1};
                else if (X>WheelRail+WheelLength+10) Result={Action::Nudge,I,1};
                else Result={Action::Slider,I,Read(I)};
            }
            if constexpr (Paint)
            {
                constexpr const char* Names[]={"Оттенок","Насыщенность","Яркость","Металлик","Гладкость","Лак"};
                if (E.Focus==I || Over)
                {
                    Box(CardX,V,CardW,65,Ink,.33f);
                    Box(CardX,V,3,65,Sky,1);
                    Text("‹",CardX+15,V+43,24,White,20,true);
                    Text("›",CardX+CardW-15,V+43,24,White,20,true);
                }
                Text(Names[I],Middle,V+17,16,White,163,true);
                Text(std::to_string(E.Value[I])+(I ? " %" : "°"),CardX+290,V+17,15,Soft,64,true);
                Track(E,I,V+43,Over,Box);
            }
        }
        if constexpr (Paint)
        {
            const std::array<int,3> Surface={E.Value[3],E.Value[4],E.Value[5]};
            const char* Finish="Своё покрытие";
            for (const auto& C:Coats) if (Surface==C.Surface) Finish=C.Name;
            const std::string Price=!S.Pending() ? "Установлено" :
                Charge>0 ? std::to_string(Charge)+" ₽" : "Примерка";
            Box(CardX,T+464,CardW,42,Slate,.83f);
            Text(Finish,CardX+14,T+485,16,White,168,false);
            Text(Price,CardX+268,T+485,16,Charge>0 ? Gold : Sky,130,true);
        }
        Button(CardX,T+506,120,Action::Toggle,E.Palette && !S.SpectrumOpen ? "Tab   Шкалы" : "Tab   Палитра");
        Button(CardX+122,T+506,108,Action::SpectrumTab,S.SpectrumOpen ? "F   Назад" : "F   Спектр",S.SpectrumOpen);
        Button(CardX+232,T+506,110,Action::Reset,"Del   Сброс");
        Button(CardX,Bottom(),127,Action::CopyBody,"B    Как кузов");
        Button(CardX+131,Bottom(),194,Action::CopyAxle,S.Zone<=2 ? "Z    На заднюю ось" : "Z    На переднюю ось");
        Button(W-417,Bottom(),168,Action::Apply,!S.Pending() ? "Enter    Готово" :
               Charge>0 ? "Enter    Купить" : "Enter    Применить",true);
        Button(W-245,Bottom(),161,Action::Close,"Backspace    Назад");
        return Result;
    }

    // Pick проходит те же прямоугольники без построения текста и градиентов.
    template<bool Paint,class PaintBox,class PaintText>
    Hit Layout(const Editor& E,int Charge,PaintBox Rectangle,PaintText Text,const Studio* S=nullptr) const
    {
        if (!E.Active || Entrance.Alpha<=0.f) return {};
        const auto Box=[&](float U,float V,float B,float D,unsigned Tint,float Alpha)
        {
            Rectangle(U,V,B,D,Tint,Alpha*Entrance.Alpha);
        };
        if (Wheel && S) return WheelLayout<Paint>(*S,Charge,Box,Text);
        const bool Comparing=S ? S->Comparing : E.Comparing;
        const bool Pending=S ? S->Pending() : E.Pending();
        Hit Result=S && !S->BodyOnly && !Comparing ? Zones<Paint>(*S,Box,Text) : Hit{};
        if (S && S->BodyOnly) Charge=0;
        const float T=Top();
        const int RGB=Comparing ? E.OriginalRGB() : E.RGB();
        const auto Button=[&](float U,float V,float B,float D,Action Act,const char* Name,bool Primary=false)
        {
            const bool Over=Inside(U,V,B,D);
            if (Over) Result={Act};
            if constexpr (Paint)
            {
                Box(U,V,B,D,Over ? White : (Primary ? Sky : Slate),.98f);
                Text(Name,U+B*.5f,V+D*.5f,17,Primary || Over ? Ink : White,B-14,true);
            }
        };

        if constexpr (Paint)
        {
            const char* Name="Свой цвет";
            for (int I=0;I<E.ColorCount();++I) if (RGB==E.Swatch(I).RGB) Name=E.Swatch(I).Name;
            Box(Left,T,Span,78,Ink,.96f);
            Box(Left,T,4,78,Sky,1);
            Box(Rail,T+14,60,50,Rule,1);
            Box(Rail+1,T+15,58,48,RGB,1);
            constexpr const char* Titles[]={"БОКС 35    /    КРАСКА КУЗОВА","ПЕРЕДНЯЯ ОСЬ    /    ОСНОВА",
                "ПЕРЕДНЯЯ ОСЬ    /    ОБОД","ЗАДНЯЯ ОСЬ    /    ОСНОВА","ЗАДНЯЯ ОСЬ    /    ОБОД"};
            Text(Comparing ? "ДО ИЗМЕНЕНИЙ" : Titles[S ? S->Zone : 0],Rail+74,T+24,15,Sky,250,false);
            Text(Name,Rail+74,T+51,21,White,159,false);
            Text(Code(RGB),Rail+280,T+51,17,Soft,88,true);
        }
        Button(Left,T+586,Span,40,Action::Compare,
               Comparing ? "Отпустите для возврата" : "Пробел    Удерживать для сравнения",Comparing);
        if (Comparing) return Result;
        const bool Grid=S && S->SpectrumOpen;
        Button(Left,T+82,120,40,Action::Toggle,E.Palette && !Grid ? "Tab   Шкалы" : "Tab   Палитра");
        Button(Left+246,T+82,114,40,Action::Reset,"Del   Сброс");
        if (S) Button(Left+124,T+82,118,40,Action::SpectrumTab,Grid ? "F   Назад" : "F   Спектр",Grid);

        const std::array<int,3> Surface={E.Value[3],E.Value[4],E.Value[5]};
        if (Grid)
        {
            if constexpr (Paint) Box(Left,T+126,Span,394,Ink,.94f);
            SpectrumGrid<Paint>(*S,Rail,T+126,Result,Box,Text);
        }
        else if (E.Palette)
        {
            if constexpr (Paint) Box(Left,T+126,Span,394,Ink,.94f);
            Swatches<Paint>(E,Rail,T,Result,Box,Text);
        }
        else
        {
            for (int I=0; I<6; ++I)
            {
                const float V=T+126+I*66;
                const bool Over=Inside(Rail-10,V+27,Length+20,34);
                if (Over) Result={Action::Slider,I,Read(I)};
                if constexpr (Paint)
                {
                    constexpr const char* Names[]={"Оттенок","Насыщенность","Яркость","Металлик","Гладкость","Лак"};
                    const bool On=E.Focus==I;
                    Box(Left,V,Span,64,On || Over ? Slate : Ink,.96f);
                    if (On) Box(Left,V,4,64,Sky,1);
                    Text(Names[I],Rail,V+18,18,White,215,false);
                    Text(std::to_string(E.Value[I])+(I==0 ? "°" : " %"),Rail+291,V+18,18,On ? Sky : Soft,66,true);
                    Track(E,I,V+44,Over,Box);
                }
            }
        }
        if constexpr (Paint)
        {
            const char* Finish="Своё покрытие";
            for (const auto& C:Coats) if (Surface==C.Surface) Finish=C.Name;
            Box(Left,T+524,Span,58,Ink,.95f);
            Text(Finish,Rail,T+540,17,White,187,false);
            const std::string Price=!Pending ? "Установлено" : Charge<0 ? "Примерка" :
                Charge==0 ? "Бесплатно" : (S ? "Всего  " : "")+std::to_string(Charge)+" ₽";
            Text(Price,Rail+263,T+540,17,Charge>0 ? Gold : Sky,122,true);
            Text(Grid ? "Tab    К заводским цветам и покрытиям" : E.Palette ? "Стрелки    Выбрать цвет или покрытие" : "Вверх / вниз   Шкала    Влево / вправо   Значение",
                 Mid,T+566,15,Soft,Span-20,true);
        }
        Button(Left,T+630,158,42,Action::Close,"Backspace   Назад");
        Button(Left+162,T+630,198,42,Action::Apply,
               !Pending ? "Enter    Готово" : Charge>0 ? "Enter    Купить" : "Enter    Установить",true);
        return Result;
    }
};
}
