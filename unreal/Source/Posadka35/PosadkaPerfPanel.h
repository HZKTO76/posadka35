// Мотор и ходовая. Виртуальный экран AHUD от 1280×720, размеры в единицах HUD.
#pragma once

#include "PosadkaPerf.h"
#include <iterator>
#include <string>

namespace PosadkaPerf
{
enum class Action { None, Block, Tab, Focus, Level, Slide, Kit, Reset, Compare, Apply, Close };

struct Hit
{
    Action Command=Action::None;
    int Row=-1;
    int Value=0;
};

struct Panel
{
    float Width, Height, X=-1, Y=-1;
    static constexpr int Rows=6;
    static constexpr float Left=36, Span=392, Rail=52, Length=350, ListTop=114, RowHeight=63;
    static constexpr unsigned White=0xf6f8fc, Ink=0x0c1621, Slate=0x253247, Soft=0xb8cbdb,
        Sky=0x21ccff, Gold=0xffdb55, Rule=0x657387, Good=0x67e5b7, Bad=0xff9169;

    static int Count(int Tab) { return Tab ? int(std::size(Sliders)) : int(std::size(Parts)); }

    static int FirstFor(int Tab,int Focus,int First)
    {
        // Пока строка видна, клик не должен сдвигать соседние кнопки под мышью.
        Focus=std::clamp(Focus,0,Count(Tab)-1);
        First=std::clamp(First,0,Count(Tab)-Rows);
        return std::clamp(First,std::max(0,Focus-Rows+1),Focus);
    }

    static int ValueAt(float PointerX)
    {
        return int(std::lround(20*std::clamp((PointerX-Rail)/Length,0.f,1.f)))-10;
    }

    static int KitOf(const Build& B)
    {
        for (int L : B.Level) if (L!=B.Level[0]) return -1;
        return B.Level[0];
    }
    static int NextKit(const Build& B) { return (std::max(0,KitOf(B))+1)%4; }

    bool Inside(float U,float V,float W,float H) const
    { return X>=U && X<U+W && Y>=V && Y<V+H; }
    bool InList() const { return Inside(Left,(Height-672)*.5f,Span,672); }

    // Кнопки и дорожки едины для рисования и ввода. При движении указателя
    // достаточно геометрии, в Pick строки и данные стенда не формируются.
    template<class PaintBox,class PaintText>
    Hit Draw(const Build& B,int Tab,int Focus,int First,bool Comparing,const Stats& Before,
             const Stats& After,PaintBox Box,PaintText Text) const
    {
        return Layout<true>(B,Tab,Focus,First,Comparing,Before,After,Box,Text);
    }

    Hit Pick(const Build& B,int Tab,int Focus,int First,bool Comparing) const
    {
        const auto Skip=[](auto&&...){};
        return Layout<false>(B,Tab,Focus,First,Comparing,{},{},Skip,Skip);
    }

private:
    static std::string Number(int Value,bool Tenths=false,bool Signed=false)
    {
        const int N=std::abs(Value);
        std::string S=Value<0 ? "−" : Signed && Value>0 ? "+" : "";
        return S+(Tenths ? std::to_string(N/10)+","+std::to_string(N%10) : std::to_string(N));
    }

    template<class PaintBox,class PaintText>
    void Bench(const Stats& Before,const Stats& After,bool Comparing,PaintBox Box,PaintText Text) const
    {
        const float U=Width-788, V=Height-115;
        Box(U,V,752,91,Ink,.94f);
        Box(U,V,4,91,Sky,1);
        Text("СТЕНД",U+18,V+17,15,Sky,70,false);
        Text("До",U+18,V+43,16,Comparing ? Sky : Soft,68,false);
        Text("После",U+18,V+70,17,Comparing ? Soft : White,68,false);
        const auto Metric=[&](int Index,const char* Title,double A,double B,const char* Unit,bool Lower)
        {
            const float P=U+88+Index*166;
            Box(P,V+12,1,67,Rule,.55f);
            Text(Title,P+16,V+17,15,Soft,138,false);
            const bool ValidA=std::isfinite(A) && A>0, ValidB=std::isfinite(B) && B>0;
            // Доли секунды и метра важны. Дельта считается по видимым значениям.
            const int Scale=Lower ? 10 : 1;
            const int Old=ValidA ? int(std::lround(A*Scale)) : 0;
            const int Now=ValidB ? int(std::lround(B*Scale)) : 0;
            Text(ValidA ? Number(Old,Lower)+Unit : "—",P+16,V+43,Comparing ? 20 : 16,
                 Comparing ? Sky : Soft,136,false);
            Text(ValidB ? Number(Now,Lower)+Unit : "—",P+16,V+70,Comparing ? 16 : 20,
                 Comparing ? Soft : White,85,false);
            if (ValidA && ValidB && Now!=Old)
            {
                const bool Better=Lower ? Now<Old : Now>Old;
                Text(Number(Now-Old,Lower,true),P+129,V+70,16,Better ? Good : Bad,52,true);
            }
        };
        Metric(0,"Мощность",Before.Horsepower,After.Horsepower," л.с.",false);
        Metric(1,"0–100 км/ч",Before.Sprint,After.Sprint," с",true);
        Metric(2,"100–0 км/ч",Before.Braking,After.Braking," м",true);
        Metric(3,"Макс. скорость",Before.Top,After.Top," км/ч",false);
    }

    template<bool Render,class PaintBox,class PaintText>
    Hit Layout(const Build& B,int Tab,int Focus,int First,bool Comparing,const Stats& Before,
               const Stats& After,PaintBox Box,PaintText Text) const
    {
        using A=Action;
        const float Top=(Height-672)*.5f;
        const int Total=Count(Tab);
        Focus=std::clamp(Focus,0,Total-1);
        First=FirstFor(Tab,Focus,First);
        Hit Result;
        if (Inside(Width-788,Height-115,752,91) || InList()) Result={A::Block};
        if constexpr (!Render) if (!InList()) return Result;

        const auto Button=[&](float U,float V,float W,float H,const char* Title,A Command,
                              int Value=0,bool Active=false,int Row=-1)
        {
            const bool Hot=Inside(U,V,W,H);
            if (Hot) Result={Command,Row,Value};
            if constexpr (Render)
            {
                const bool Tier=Command==A::Level;
                const unsigned Fill=Hot ? White : Active ? (Tier && Row!=Focus ? Soft : Sky) :
                    Tier && Row==Focus ? Ink : Slate;
                Box(U,V,W,H,Fill,.98f);
                Text(Title,U+W*.5f,V+H*.5f,W<80 ? 15 : 17,Active || Hot ? Ink : White,W-10,true);
            }
        };

        if constexpr (Render)
        {
            Bench(Before,After,Comparing,Box,Text);
            Box(Left,Top,Span,66,Ink,.94f);
            Box(Left,Top,4,66,Sky,1);
            Text("БОКС 35    /    ТЮНИНГ",Rail,Top+18,15,Sky,168,false);
            if (!Comparing)
                Text(std::to_string(Focus+1)+" / "+std::to_string(Total),259,Top+18,15,Soft,64,true);
            Text(Comparing ? "До изменений" : "Мотор и ходовая",Rail,Top+44,24,White,238,false);
        }
        Button(Left,Top+586,Span,40,Comparing ? "Отпустите для возврата" : "Пробел    Сравнить",
               A::Compare,0,Comparing);
        if (Comparing) return Result;

        Button(304,Top+15,108,36,"R    Сброс",A::Reset);
        Button(Left,Top+70,166,40,"Детали",A::Tab,0,!Tab);
        Button(206,Top+70,52,40,"Tab",A::Tab,1-Tab);
        Button(262,Top+70,166,40,"Настройка",A::Tab,1,Tab!=0);

        for (int J=0; J<Rows; ++J)
        {
            const int I=First+J;
            const float V=Top+ListTop+RowHeight*J;
            const bool On=Focus==I, Hot=Inside(Left,V,Span,RowHeight);
            if (Hot) Result={A::Focus,I};
            if constexpr (!Render) if (!Hot) continue;
            if constexpr (Render)
            {
                Box(Left,V,Span,RowHeight,On || Hot ? Slate : Ink,On ? .99f : .93f);
                if (On) Box(Left,V,4,RowHeight,Sky,1);
                if (J && !On && I-1!=Focus) Box(Rail,V,Length,1,Rule,.34f);
            }

            if (!Tab)
            {
                constexpr const char* Levels[]={"0","1","2","3"};
                for (int L=0; L<4; ++L)
                    Button(254+L*39,V+13,36,37,Levels[L],A::Level,L,B.Level[I]==L,I);
                if constexpr (Render)
                {
                    const bool Preview=Result.Command==A::Level && Result.Row==I && Result.Value!=B.Level[I];
                    Text(Name(I),Rail,V+20,17,White,192,false);
                    Text(Stage(I,Preview ? Result.Value : B.Level[I]),Rail,V+43,15,
                         Preview ? Gold : On ? Sky : Soft,192,false);
                }
                continue;
            }

            const bool Open=B.Unlocked(I);
            const bool Slider=Open && Inside(Rail-9,V+22,Length+18,25);
            if (Slider) Result={A::Slide,I,ValueAt(X)};
            if constexpr (Render)
            {
                Text(Tuning(I),Rail,V+15,17,Open ? White : Soft,282,false);
                if (!Open)
                {
                    Box(Rail+3,V+35,8,7,Gold,1);
                    Box(Rail+5,V+37,4,5,Ink,1);
                    Box(Rail,V+40,14,10,Gold,1);
                    Text(std::string(Name(Need(I)))+" — нужен уровень 1",Rail+24,V+42,15,Gold,320,false);
                    continue;
                }
                Text(Number(B.Tune[I],false,true),Rail+Length-18,V+15,17,On ? Sky : White,40,true);
                const float Centre=Rail+Length*.5f, Knob=Centre+Length*B.Tune[I]/20;
                Box(Rail,V+32,Length,4,Rule,1);
                if (Knob!=Centre)
                    Box(std::min(Centre,Knob),V+32,std::abs(Knob-Centre),4,On || Hot ? Sky : Soft,1);
                Box(Centre-1,V+29,2,10,Soft,1);
                Box(Knob-4,V+26,8,16,Slider ? Gold : On ? Sky : White,1);
                Text(Low(I),Rail,V+51,14,Soft,138,false);
                Text(High(I),Rail+Length-50,V+51,14,Soft,104,true);
            }
        }

        constexpr float ListHeight=Rows*RowHeight;
        if (Inside(Left+Span-11,Top+ListTop,11,ListHeight))
            Result={A::Focus,std::clamp(int((Y-Top-ListTop)*Total/ListHeight),0,Total-1)};
        if constexpr (Render)
        {
            Box(Left+Span-7,Top+ListTop,4,ListHeight,Rule,.4f);
            Box(Left+Span-7,Top+ListTop+ListHeight*First/Total,4,ListHeight*Rows/Total,Sky,.95f);
            Box(Left,Top+492,Span,36,Ink,.97f);
            Text("Вверх / вниз",96,Top+510,15,Sky,94,true);
            Text("Выбор",177,Top+510,15,Soft,59,true);
            Box(219,Top+502,1,16,Rule,.65f);
            Text("Влево / вправо",282,Top+510,15,Sky,108,true);
            Text("Значение",380,Top+510,15,Soft,80,true);
            Box(Left,Top+532,Span,50,Ink,.94f);
        }
        const int Current=KitOf(B);
        Button(40,Top+538,104,38,"C   Комплект",A::Kit,NextKit(B));
        for (int L=0; L<4; ++L)
            Button(148+L*70,Top+538,66,38,Stage(0,L),A::Kit,L,Current==L);
        Button(Left,Top+630,194,42,"Backspace    Назад",A::Close);
        Button(234,Top+630,194,42,"Enter    Принять",A::Apply,0,true);
        return Result;
    }
};
}
