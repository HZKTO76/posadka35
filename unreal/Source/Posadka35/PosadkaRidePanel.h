// Общий макет посадки для AHUD и мыши. Координаты в единицах 1280×720.
#pragma once

#include "PosadkaStance.h"
#include <string>

namespace PosadkaStance
{
enum class Action { None, Block, Focus, Slide, Steer, Reset, Compare, Apply, Close, View, Align };

struct Hit
{
    Action Command = Action::None;
    int Row = -1;
    int Value = 0;
};

struct Panel
{
    float Width, Height, X=-1, Y=-1;
    ArchGuide Guide{};
    static constexpr float Left=85, Span=342, Rail=Left+31, Length=Span-62;
    // Как в js/tune.js, на шкалах колеи и развала крайнее правое
    // положение соответствует заводской настройке.
    static constexpr int Start[]={50,-10,20,20,20,20}, End[]={170,10,0,0,0,0};

    // После захвата мыши продолжаем менять исходную строку даже за её краями.
    static int ValueAt(int Row, float PointerX)
    {
        const float T=std::clamp((PointerX-Rail)/Length,0.f,1.f);
        return Start[Row]+int(std::lround((End[Row]-Start[Row])*T));
    }

    // Delta задаёт движение по экрану: вправо +1, влево -1.
    static int Step(const Setup& S, int Row, int Delta, bool Fine=false)
    {
        const int Increment=Row==0 && !Fine ? 6 : 1;
        const int A=Start[Row], B=End[Row];
        return std::clamp(S.Value[Row]+(B>A ? Delta : -Delta)*Increment,std::min(A,B),std::max(A,B));
    }

    static std::string Reading(const Setup& S, int Row)
    {
        if (Row==0) return std::to_string(S.Value[0])+" мм";
        if (Row==2 || Row==3)
        {
            const int Millimetres=int(std::lround(S.Track(Row==3)*10));
            return (Millimetres ? "+" : "")+std::to_string(Millimetres)+" мм";
        }
        const double Radians=Row==1 ? S.Pitch() : S.Camber(Row==5);
        const int Tenths=int(std::lround(std::abs(Radians)*1800/3.141592653589793));
        if (!Tenths) return "0°";
        const char* Prefix=Row==1 ? (S.Value[1]>0 ? "Нос вниз  " : "Нос вверх  ") : "−";
        return Prefix+std::to_string(Tenths/10)+","+std::to_string(Tenths%10)+"°";
    }

    template<class PaintBox, class PaintText>
    Hit Draw(const Setup& S, int Focus, int Steer, bool Comparing, double Clearance,
             PaintBox Box, PaintText Text, double ArchLimit=0) const
    {
        return Layout<true>(S,Focus,Steer,Comparing,Clearance,ArchLimit,Box,Text);
    }

    Hit Pick(const Setup& S, int Focus, int Steer, bool Comparing, double Clearance) const
    {
        const auto Skip=[](auto&&...){};
        return Layout<false>(S,Focus,Steer,Comparing,Clearance,0,Skip,Skip);
    }

private:
    static constexpr unsigned White=0xf7faff, Ink=0x07111a, Slate=0x334451,
        Soft=0xc7d2d8, Sky=0x41ceff, Gold=0xffda72;
    static constexpr float Mid=Left+Span*.5f, RowHeight=72;

    // У Canvas есть только прямоугольники. Семь полос дают круглый маркер
    // и на дробном масштабе, без отдельной текстуры в пакете.
    template<class PaintBox>
    static void Disc(PaintBox& Box,float U,float V,float R,unsigned Tint)
    {
        constexpr float Edge[]={-1.f,-.9f,-.7f,-.4f,.4f,.7f,.9f,1.f};
        constexpr float Half[]={.32f,.60f,.84f,1.f,.84f,.60f,.32f};
        for (int I=0; I<7; ++I)
        {
            const float Y0=std::round(R*Edge[I]), Y1=std::round(R*Edge[I+1]);
            if (Y1>Y0) Box(U-R*Half[I],V+Y0,2*R*Half[I],Y1-Y0,Tint,1.f);
        }
    }

    template<bool Paint,class PaintBox,class PaintText>
    Hit Layout(const Setup& S,int Focus,int Steer,bool Comparing,double Clearance,double ArchLimit,
               PaintBox Box,PaintText Text) const
    {
        using A=Action;
        const float Top=(Height-720)*.5f+66, Bottom=Top+578, Right=Width-Left;
        const auto Inside=[&](float U,float V,float B,float H)
        { return X>=U && X<U+B && Y>=V && Y<V+H; };
        Hit Result;
        if (Inside(Left,Top,Span,620)) Result={A::Block};
        const auto Button=[&](float U,float V,float B,float H,A Command,const char* Title,
                              bool Active=false,int Value=0)
        {
            const bool Over=Inside(U,V,B,H);
            if (Over) Result={Command,-1,Value};
            if constexpr (Paint)
            {
                Box(U,V,B,H,Over ? White : Ink,Over ? .98f : .72f);
                if (Active) Box(U,V+H-3,B,3,Over ? Ink : Sky,1);
                Text(Title,U+B*.5f,V+H*.5f,17,Over ? Ink : Active ? Sky : White,B-12,true);
            }
        };

        if constexpr (Paint)
        {
            Box(Left,Top,Span,Comparing ? 44 : 72,Ink,.59f);
            Text(Comparing ? "До изменений" : "Настройка подвески",Mid,Top+22,24,White,Span-16,true);
        }
        Button(Left,Bottom,210,42,A::Compare,
               Comparing ? "Отпустите для возврата" : "Пробел    Сравнить",Comparing);
        if (Comparing) return Result;
        Button(Left+216,Bottom,126,42,A::Reset,"R    Сброс");
        if (Guide.Ready)
            Button(Right-728,Bottom,206,42,A::Align,"F    Подогнать по аркам");
        Button(Right-516,Bottom,143,42,A::View,"Tab    Ракурс");
        Button(Right-367,Bottom,169,42,A::Apply,"Enter    Принять",true);
        Button(Right-192,Bottom,192,42,A::Close,"Backspace    Назад");

        if constexpr (Paint)
        {
            // Стойки догоняют заданную высоту пружиной. Только предел от
            // решателя, а не текущую высоту при движении, помечаем как упор.
            const int Actual=int(std::lround(Clearance));
            const int Limit=int(std::lround(ArchLimit));
            const char* Help=Focus==0 ? "Shift    Точный шаг 1 мм" :
                Focus==1 ? "Вправо — опустить нос" :
                Focus<=3 ? "Расширение на одну сторону" : "Верх колеса уходит внутрь арки";
            if (Limit>S.Value[0])
                Text("Предел арки    "+std::to_string(Limit)+" мм",Mid,Top+53,17,Gold,Span-16,true);
            else if (Actual!=S.Value[0])
                Text("Высота сейчас    "+std::to_string(Actual)+" мм",Mid,Top+53,17,Soft,Span-16,true);
            else Text(Help,Mid,Top+53,16,Soft,Span-16,true);
        }

        // На ПК видны обе оси. Колесо мыши меняет значение под указателем,
        // поэтому строки при смене фокуса не должны уезжать из-под него.
        for (int I=0; I<6; ++I)
        {
            const float V=Top+72+RowHeight*I, Line=V+53;
            const bool Over=Inside(Left,V,Span,RowHeight);
            const bool Slider=Inside(Rail-16,Line-17,Length+32,34);
            if (Over) Result=Slider ? Hit{A::Slide,I,ValueAt(I,X)} : Hit{A::Focus,I};
            if constexpr (Paint)
            {
                constexpr const char* Names[]={"Просвет","Наклон","Колея спереди","Колея сзади",
                                               "Развал спереди","Развал сзади"};
                constexpr const char* Lower[]={"Ниже","Нос вверх","Шире","Шире","Внутрь","Внутрь"};
                constexpr const char* Upper[]={"Выше","Нос вниз","Уже","Уже","Ровно","Ровно"};
                const bool On=Focus==I;
                Box(Left,V,Span,RowHeight,On || Over ? Slate : Ink,On ? .76f : Over ? .64f : .49f);
                Box(Rail-7,V+RowHeight-1,Length+14,1,White,On ? .68f : .33f);
                Text(Lower[I],Left+46,V+20,15,Soft,82,true);
                Text(Upper[I],Left+Span-46,V+20,15,Soft,82,true);
                Text(Guide.Ready && I==0 ? "Уровень кузова" : Names[I],Mid,V+13,18,White,162,true);
                if (Guide.Ready && I==0)
                    Text(Reading(S,I)+"  ·  просвет "+std::to_string(Guide.Clearance)+" мм",
                         Mid,V+32,15,On ? Sky : Soft,Span-32,true);
                else if (Guide.Ready && (I==2 || I==3))
                {
                    const auto& Measure=Guide.Axle[I-2];
                    const std::string Gauge=Measure.Inset<0 ? "выступ " : "до арки ";
                    const auto Offset=(Measure.Offset ? "+" : "")+std::to_string(Measure.Offset);
                    Text(Offset+" мм  ·  "+Gauge+std::to_string(std::abs(Measure.Inset))+" мм",
                         Mid,V+32,15,Measure.Inset<0 ? Gold : Sky,Span-32,true);
                }
                else Text(Reading(S,I),Mid,V+32,16,On ? Sky : Soft,162,true);

                const float Knob=Rail+Length*float(S.Value[I]-Start[I])/(End[I]-Start[I]);
                Box(Rail,Line-1,Length,2,White,On || Over ? .89f : .44f);
                for (int J=0; J<=10; ++J)
                {
                    const float U=Rail+Length*J/10;
                    if (J==5)
                    {
                        Disc(Box,U,Line,4,White);
                        Disc(Box,U,Line,2.5f,Ink);
                    }
                    else Box(U-2,Line-2,4,4,White,On || Over ? 1.f : .66f);
                }
                if (Guide.Ready && (I==2 || I==3))
                {
                    const float Target=Rail+Length*(Start[I]-Guide.Axle[I-2].Target)/Start[I];
                    Box(Target-1.5f,Line-9,3,18,Sky,1.f);
                }
                if (On || Slider) Disc(Box,Knob,Line,14,Slider ? Gold : White);
                Disc(Box,Knob,Line,10,Ink);
                Disc(Box,Knob,Line,7,Sky);
            }
        }

        if constexpr (Paint)
        {
            Box(Left,Top+504,Span,68,Ink,.64f);
            Text("Руль",Left+26,Top+524,16,White,46,true);
            Text("↑ ↓    Выбор       ← →    Значение",Mid,Top+556,16,Soft,Span-12,true);
        }
        constexpr const char* Direction[]={"Q   Влево","W   Прямо","E   Вправо"};
        for (int I=0; I<3; ++I)
            Button(Left+54+I*96,Top+506,94,36,A::Steer,Direction[I],Steer==I-1,I-1);
        return Result;
    }
};
}
