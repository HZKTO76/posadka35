// Одна геометрия для рисования, наведения и кликов мышью. Единицы макета 1280×720.
#pragma once
#include "PosadkaStickers.h"

namespace PosadkaStickers
{
struct Panel
{
    float W, H, X=-1, Y=-1;
    bool HasLibrary=false;

    template<class Rect, class Label, class Image>
    Hit Draw(const Editor& E, Rect Box, Label Text, Image Icon) const
    {
        using A=Action;
        constexpr unsigned White=0xf6f8fc, Ink=0x0b141e, Slate=0x233348, Soft=0xb8cbdb,
            Blue=0x21ccff, Gold=0xffdb55, Dim=0x73869d;
        constexpr const char* Sides[]={"","Справа","Сзади","Слева","Спереди","Сверху","Оба борта"};
        const float Left=W*.5f-608, Top=H-200+E.PanelShift;
        const auto Inside=[&](float U,float V,float B,float D) { return X>=U && X<U+B && Y>=V && Y<V+D; };
        Hit Result;
        const auto Button=[&](float U,float V,float B,float D,A Act,int I,const std::string& Name,
                              bool On=false,bool Enabled=true)
        {
            const bool Over=Inside(U,V,B,D) && Enabled;
            if (Over) Result={Act,I};
            Box(U,V,B,D,Over ? White : (On ? Blue : Slate),.97f);
            Text(Name,U+B*.5f,V+D*.5f,16,!Enabled ? Dim : (Over || On ? Ink : White),B-10,true);
        };
        const auto* L=E.Current();
        const int N=int(E.Draft.Layers.size());
        const auto Num=[](int V) { return std::to_string(V); };
        if (Inside(Left,24,339,70) || Inside(W-757,24,725,82) || Inside(Left,Top-28,1216,206))
            Result={A::Block};
        Box(Left,24,339,70,Ink,.91f);
        Box(Left,24,4,70,Blue,1);
        Text("БОКС 35    /    НАКЛЕЙКИ     •     "+Num(N)+" / 300",Left+20,44,15,Blue,300,false);
        Text(E.Comparing ? "До изменений" : (L ? E.Name(*L) : "Выберите рисунок"),
             Left+20,72,23,White,301,false);
        if (E.Comparing)
        {
            Box(Left+445,H-72,326,44,Ink,.94f);
            Text("Отпустите для возврата",Left+608,H-50,18,Gold,300,true);
            return Result;
        }
        const float R=W-757;
        Box(R,24,725,46,Ink,.88f);
        for (int I=1;I<=6;++I)
            Button(R+5+119*(I-1),29,116,36,A::Side,I,Sides[I],I==E.Zone);
        if (E.Zone==6) Button(R+510,74,215,29,A::OtherSide,0,E.Face==1 ? "Показать левый борт" : "Показать правый борт");
        if (HasLibrary) Button(R+368,74,138,32,A::Library,0,"V   Наборы");
        Button(R,74,180,32,A::NewText,0,"T   Новая надпись",false,N<Editor::Limit);
        Button(R+184,74,180,32,A::EditText,0,"E   Изменить",false,L && !L->Text.empty());
        Box(Left,Top-28,1216,28,Ink,.84f);
        Text("ЛКМ   Переместить      ПКМ   Камера      Колесо   Размер      Shift + колесо   Поворот      Стрелки   Сдвиг      Tab   Сторона",
             Left+16,Top-14,15,Soft,1184,false);
        Box(Left,Top,1216,178,Ink,.96f);
        constexpr const char* Tabs[]={"1   Каталог","2   Слои","3   Цвет","4   Форма"};
        for (int I=0;I<4;++I) Button(Left+10+125*I,Top+9,121,36,A::Tab,I,Tabs[I],I==E.Tab);
        Button(Left+525,Top+9,88,36,A::Undo,0,"Ctrl + Z",false,E.CanUndo());
        Button(Left+617,Top+9,88,36,A::Redo,0,"Ctrl + Y",false,E.CanRedo());
        Button(Left+721,Top+9,177,36,A::Compare,0,"Пробел   Сравнить");
        Button(Left+902,Top+9,146,36,A::Close,0,"Backspace   Назад");
        Button(Left+1052,Top+9,154,36,A::Apply,0,"Enter   Нанести",true);
        const float Line=Top+58;
        auto Step=[&](float U,float V,float Width,const std::string& Name,A Act,int Delta)
        {
            Box(U,V,Width,42,Slate,.55f);
            Button(U,V,42,42,Act,-Delta,"−");
            Text(Name,U+Width/2,V+21,17,White,Width-92,true);
            Button(U+Width-42,V,42,42,Act,Delta,"+");
        };
        if (E.Tab==0)
        {
            const auto& List=E.Pages[E.Group];
            Button(Left+10,Line,41,44,A::Group,-1,"<");
            Button(Left+222,Line,41,44,A::Group,1,">");
            Text(E.Groups[E.Group],Left+137,Line+22,20,White,157,true);
            Button(Left+10,Line+54,41,44,A::Page,-1,"<",false,E.PageCount()>1);
            Button(Left+222,Line+54,41,44,A::Page,1,">",false,E.PageCount()>1);
            Text("Страница "+Num(E.Page+1)+" / "+Num(E.PageCount()),Left+137,Line+76,16,Soft,157,true);
            std::string Hint=N>=Editor::Limit ? "Достигнут предел в 300 слоёв" : "Выберите наклейку, чтобы добавить слой";
            for (int I=0; I<Editor::PageSize; ++I)
            {
                const int K=E.Page*Editor::PageSize+I;
                if (K>=int(List.size())) break;
                const int Id=List[K];
                const float U=Left+279+I*77.5f;
                const bool Over=Inside(U,Line,73,76);
                const bool On=L && L->Stamp==Id;
                if (Over && N<Editor::Limit) { Result={A::Add,Id}; Hint=E.Stamps[Id].Name; }
                Box(U,Line,73,76,Over ? 0x42617e : (On ? 0x165276 : Slate),.94f);
                Icon(Id,U+5,Line+5,63,63);
                if (On || Over) Box(U,Line+73,73,3,Over ? Gold : Blue,1);
            }
            Text(Hint,Left+280,Line+95,16,Gold,916,false);
        }
        else if (E.Tab==1)
        {
            Button(Left+10,Line,44,99,A::Page,-1,"<",false,E.PageCount()>1);
            Button(Left+763,Line,44,99,A::Page,1,">",false,E.PageCount()>1);
            if (!N) Text("Слоёв пока нет. Откройте каталог клавишей 1",Left+409,Line+52,19,White,650,true);
            for (int I=0;I<Editor::LayerCount;++I)
            {
                const int J=N-1-I-E.LayerPage*Editor::LayerCount;
                if (J<0) break;
                const auto& Item=E.Draft.Layers[J];
                const float U=Left+60+I*140;
                const bool Over=Inside(U,Line,136,99), On=J==E.Draft.Selected;
                if (Over) Result={A::Select,J};
                Box(U,Line,136,99,Over ? 0x42617e : Slate,On || Over ? 1 : .68f);
                Box(U,Line,4,99,Item.Color,1);
                Text(Num(J+1),U+12,Line+16,15,Soft,30,false);
                if (Item.Text.empty()) Icon(Item.Stamp,U+45,Line+4,46,46);
                else Text("Аа",U+68,Line+26,29,White,72,true);
                Text(E.Name(Item),U+69,Line+61,16,White,120,true);
                Text(Item.Hidden ? "Скрыт" : Sides[Item.Zone],U+69,Line+81,14,Item.Hidden ? Gold : Soft,120,true);
                if (On) Box(U,Line+96,136,3,Blue,1);
            }
            Button(Left+821,Line,125,46,A::Raise,0,"Выше",false,L && E.Draft.Selected<N-1);
            Button(Left+951,Line,125,46,A::Lower,0,"Ниже",false,E.Draft.Selected>0);
            Button(Left+1081,Line,125,46,A::Duplicate,0,"Копия",false,L && N<Editor::Limit);
            Button(Left+821,Line+53,125,46,A::Hide,0,L && L->Hidden ? "Показать" : "Скрыть",false,L);
            Button(Left+951,Line+53,125,46,A::Mirror,0,"Отразить",L && L->Flip,L);
            Button(Left+1081,Line+53,125,46,A::Remove,0,"Удалить",false,L);
        }
        else if (!L) Text("Выберите слой клавишей 2 или добавьте наклейку из каталога",Left+608,Line+50,20,White,1000,true);
        else if (E.Tab==2)
        {
            for (int I=0;I<int(std::size(Colors));++I)
            {
                const float U=Left+10+69*(I%12), V=Line+52*(I/12);
                const bool Over=Inside(U,V,64,47);
                if (Over) Result={A::Paint,I};
                Box(U,V,64,47,Over ? White : (L->Color==Colors[I] ? Blue : Slate),1);
                Box(U+4,V+4,56,39,Colors[I],1);
                if (L->Color==Colors[I]) { Box(U+6,V+6,14,14,Ink,1); Box(U+10,V+10,6,6,White,1); }
            }
            Box(Left+854,Line,352,39,L->Color,1);
            Step(Left+854,Line+57,352,"Непрозрачность   "+Num(L->Opacity)+"%",A::Opacity,5);
        }
        else
        {
            Step(Left+10,Line,288,"Размер",A::Scale,1);
            Step(Left+310,Line,288,"Ширина   "+Num(int(std::round(L->W*100)))+" см",A::Width,1);
            Step(Left+610,Line,288,"Высота   "+Num(int(std::round(L->H*100)))+" см",A::Height,1);
            Step(Left+910,Line,296,"Поворот   "+Num(int(std::round(E.Direction()*L->Angle*180/Pi)))+"°",A::Rotate,5);
            Step(Left+10,Line+57,288,"Наклон   "+Num(int(std::round(E.Direction()*L->Skew*100)))+"%",A::Skew,5);
            Button(Left+310,Line+57,288,42,A::Center,0,"По центру");
            Button(Left+610,Line+57,288,42,A::Mirror,0,"Отразить",L->Flip);
            Button(Left+910,Line+57,296,42,A::Duplicate,0,"Дублировать",false,N<Editor::Limit);
        }
        return Result;
    }

    Hit Pick(const Editor& E) const
    {
        const auto Skip=[](auto&&...){};
        return Draw(E,Skip,Skip,Skip);
    }
};
}
