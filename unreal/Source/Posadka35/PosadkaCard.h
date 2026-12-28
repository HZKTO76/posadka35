// Единый макет для AHUD, мыши и проверки карточек без редактора. Координаты в единицах 1280×720.
#pragma once

#include "PosadkaStyle.h"
#include "PosadkaReveal.h"
#include "PosadkaPartCursor.h"
#include "PosadkaRimCards.h"
#include "PosadkaWheelMount.h"
#include "PosadkaLineup.h"
#include <cstdlib>

namespace PosadkaStyle
{
struct Hit
{
    Action Command = Action::None;
    int Row = -1;
};

struct Card
{
    // Индексы 0…31 адресуют атлас марок, следующие — отдельные карточки оклейки.
    static constexpr int FirstWrap=32, FirstRimBrand=1022, FirstRim=1024;
    // Цвета sRGB, прозрачность отдельно. Текст привязан к середине строки по вертикали.
    static constexpr unsigned White = 0xf6f8fc, Ink = 0x0c1621, Panel = 0x253247, Soft = 0xb8cbdb,
        Sky = 0x21ccff, Gold = 0xffdb55, Rule = 0x657387;
    float Width, Height, X = -1, Y = -1;
    bool Damaged=false, Bench=false, HasFocus=true;
    int Charge=-1;
    int VehicleIndex=0;
    bool CanPaintBody=false;
    Rise Entrance{};
    static constexpr int VehicleCount=PosadkaLineup::Count;

    // У «Линии» и «Спринта» название серии часто совпадает с названием
    // варианта. Вторая строка тогда объясняет, чем отличаются детали.
    const char* QuickNote(const Slot& S,int I) const
    {
        const auto& Option=S.Options[I];
        if (I==1 || I==2)
        {
            if (VehicleIndex==PosadkaLineup::Tico)
            {
                if (S.Id=="headlights") return I==1 ? "Светлая маска" : "Линза и световод";
                if (S.Id=="grille") return I==1 ? "Две ламели" : "Вишнёвый кант";
                if (S.Id=="fbumper") return I==1 ? "ПТФ в рамках" : "Круглые ПТФ";
                if (S.Id=="rbumper") return I==1 ? "Светлый кант" : "Диффузор";
            }
            if (VehicleIndex==PosadkaLineup::Lanos)
            {
                if (S.Id=="headlights") return I==1 ? "Грани и хром" : "Линза и кольцо";
                if (S.Id=="grille") return I==1 ? "Ламели" : "Красная полоса";
                if (S.Id=="fbumper") return I==1 ? "Овальные ПТФ" : "Круглые ПТФ";
                if (S.Id=="rbumper") return I==1 ? "Тёмный кант" : "Диффузор";
            }
            if (VehicleIndex==PosadkaLineup::Troyka)
            {
                if (S.Id=="headlights") return I==1 ? "Чистое стекло" : "Перекладины";
                if (S.Id=="grille") return I==1 ? "Двойные планки" : "Чёрные соты";
                if (S.Id=="fbumper") return I==1 ? "Низкие накладки" : "Жёлтые фонари";
                if (S.Id=="rbumper") return I==1 ? "Хромовая полоса" : "Жалюзи";
            }
            if (VehicleIndex==PosadkaLineup::Klassik)
            {
                if (S.Id=="headlights") return I==1 ? "Двойной хром" : "Перекрестия";
                if (S.Id=="grille") return I==1 ? "Шесть ламелей" : "Красная полоса";
                if (S.Id=="fbumper") return I==1 ? "Без клыков" : "Чёрная губа";
                if (S.Id=="rbumper") return I==1 ? "Хромовый кант" : "Жалюзи";
            }
            if (PosadkaLineup::ClassicSedan(VehicleIndex))
            {
                if (S.Id=="headlights") return I==1 ? "Янтарная лампа" : "Круглая линза";
                if (S.Id=="grille") return I==1 ? "Полировка" : "Красный кант";
                if (S.Id=="rbumper") return I==1 ? "Резиновый кант" : "Юбка с рёбрами";
            }
            if (S.Id=="fbumper") return I==1 ? "В цвет кузова" : "Сплиттер";
            if (S.Id=="rbumper") return I==1 ? "Нижняя юбка" : "Диффузор";
            if (S.Id=="grille") return I==1 ? "Полировка" : "Сетка";
            if (S.Id=="headlights") return I==1 ? "Светлая маска" : "Тёмная маска";
            if (S.Id=="kit") return I==1 ? "Дорожный" : "Спортивный";
            if (S.Id=="spoiler") return I==1 ? "Низкий профиль" : "Высокий профиль";
        }
        if (Option.Brand=="TURBO") return S.Id=="spoiler" ? "Козырёк" :
            S.Id=="fbumper" ? "Интеркулер" : S.Id=="rbumper" ? "Двойной выпуск" : "Расширители";
        if (S.Id=="kit" && I==3) return "Сетка и хром";
        return Option.Brand.c_str();
    }

    // Та же область используется для выбора мышью и прокрутки колёсиком.
    bool OverRims(const Catalog& C) const
    {
        const float U=Width-36-RimCards::Width,V=(Height-720)*.5f+76+Entrance.Offset;
        return Entrance.Alpha>0 && RimCards::Active(C) && X>=U && X<U+RimCards::Width &&
               Y>=V && Y<V+RimCards::Height;
    }
    float QuickWidth(const Catalog& C) const
    {
        return std::min(214.f,(Width-496.f)/float(C.Current().Options.size()));
    }
    float QuickLeft(const Catalog& C) const
    {
        return .5f*(Width+388.f-QuickWidth(C)*float(C.Current().Options.size()));
    }
    bool OverQuickParts(const Catalog& C) const
    {
        if (!C.QuickParts() || Entrance.Alpha<=0.f) return false;
        const float U=QuickLeft(C),V=Height-136+Entrance.Offset;
        return Y>=V && Y<V+56 && X>=U && X<U+QuickWidth(C)*float(C.Current().Options.size());
    }

    template<class PaintBox, class PaintText, class PaintLogo>
    Hit Draw(const Catalog& C, const std::string& Vehicle, PaintBox Rectangle, PaintText Text, PaintLogo Logo) const
    {
        Hit Result;
        if (Entrance.Alpha<=0.f) return Result;
        const auto Box=[&](float U,float V,float B,float D,unsigned Tint,float Alpha)
        {
            Rectangle(U,V,B,D,Tint,Alpha*Entrance.Alpha);
        };
        const float Left=84, W=340, Top=(Height-720)*.5f+76+Entrance.Offset, Bottom=Height-66+Entrance.Offset;
        auto Button = [&](float U, float V, float B, float H, Action A, const std::string& Title,
                          bool Active = false, int Row = -1)
        {
            const bool Over = X >= U && X < U+B && Y >= V && Y < V+H;
            if (Over) Result = {A,Row};
            const bool Lit = Active || Over;
            Box(U,V,B,H,Over ? White : (Active ? Sky : Ink),Lit ? 1.f : .90f);
            Text(Title,U+B/2,V+H/2,17,Lit ? Ink : White,B-12,true);
        };
        if (!C.Editing || (VehicleIndex!=0 && (!CanPaintBody || (!C.HasBodyKit() && !C.Current().Wheel()))))
        {
            const bool Custom=VehicleIndex==0;
            const bool Pins=(Custom || CanPaintBody) && C.PinMode;
            Box(36,32,324,Pins ? 73 : 106,Ink,.92f);
            Box(36,32,4,Pins ? 73 : 106,Sky,1);
            Text("ХАРОВСК    /    БОКС 35",56,53,15,Sky,210,false);
            Text(std::to_string(VehicleIndex+1)+" / "+std::to_string(VehicleCount),318,53,15,Soft,56,true);
            Text(Vehicle,56,81,24,White,239,false);
            if (VehicleIndex>=0 && VehicleIndex<VehicleCount)
                Text(std::to_string(PosadkaLineup::Year[VehicleIndex]),322,81,15,Soft,46,true);
            if (Pins)
            {
                Button(36,Bottom,206,40,Action::TogglePins,"H    Общий вид");
                Text("Стрелки    Выбор детали",Width-659,Bottom+20,17,White,230,false);
                if (HasFocus) Button(Width-413,Bottom,173,40,Action::Open,"Enter    Открыть",true);
                else Text("Выберите метку",Width-327,Bottom+20,16,Soft,168,true);
                Button(Width-233,Bottom,197,40,Action::Close,"Backspace    Назад");
                return Result;
            }
            if (VehicleIndex>=0 && VehicleIndex<VehicleCount)
            {
                const auto& Spec=PosadkaLineup::Cars[VehicleIndex].Spec;
                const int Hp=int(std::lround(Spec.Hp*(Custom ? C.Performance.Power() : 1.)));
                Text(std::to_string(Hp)+" л.с.",56,116,16,White,67,false);
                Text(std::to_string(int(Spec.Kg))+" кг",132,116,16,Soft,72,false);
                Text(PosadkaLineup::Offroad(VehicleIndex) ? "Полный привод" : Spec.FrontDrive ? "Передний привод" : "Задний привод",215,116,16,Soft,132,false);
            }
            Button(36,Bottom,70,40,Action::PreviousCar,"Q   <");
            Button(110,Bottom,70,40,Action::NextCar,">   E");
            Button(Width-260,Bottom,224,40,Action::Leave,"G    Выехать в город",!Custom && !Damaged);
            if (Bench) Button(Width-260,Bottom-96,224,40,Action::CrashTest,"F6    Краш-тест");
            if (Damaged) Button(Width-260,Bottom-48,224,40,Action::Repair,"R    Ремонт кузова",true);
            if (!Custom)
            {
                if (CanPaintBody)
                {
                    Button(36,Bottom-96,144,40,Action::OpenRide,"P    Посадка");
                    Button(193,Bottom-96,232,40,Action::TogglePins,"H    Выбор на машине",true);
                    Button(36,Bottom-48,144,40,Action::OpenWheels,"W    Колёса");
                    Button(193,Bottom-48,232,40,Action::OpenStickers,"X    Наклейки");
                }
                const float Hint=Bottom-(CanPaintBody ? 144 : 48);
                if (CanPaintBody && C.HasBodyKit())
                {
                    Button(36,Hint,389,40,Action::Open,VehicleIndex==PosadkaLineup::Troyka ? "Enter    Тюнинг «Тройки»" :
                        VehicleIndex==PosadkaLineup::Klassik ? "Enter    Тюнинг «Шестёрки»" :
                        VehicleIndex==10 ? "Enter    Тюнинг «Пятёрки»" :
                        VehicleIndex==11 ? "Enter    Тюнинг «Семёрки»" :
                        VehicleIndex==PosadkaLineup::Priora ? "Enter    Тюнинг «Приоры»" :
                        VehicleIndex==PosadkaLineup::Twelve ? "Enter    Тюнинг «Двенашки»" :
                        VehicleIndex==PosadkaLineup::Eleven ? "Enter    Тюнинг «Универсала»" :
                        VehicleIndex==PosadkaLineup::Ten ? "Enter    Тюнинг «Десятки»" :
                        VehicleIndex==PosadkaLineup::Kalina ? "Enter    Тюнинг «Калины»" :
                        VehicleIndex==PosadkaLineup::Tico ? "Enter    Тюнинг Tico SX" :
                        VehicleIndex==PosadkaLineup::Lanos ? "Enter    Тюнинг Lanos" :
                        C.SamaraBody() ? "Enter    Тюнинг «Самары»" : C.CompactBody ? "Enter    Тюнинг Matiz" :
                        "Enter    Обвес «Нивы»",true,C.BodyKitSection());
                    Button(184,Bottom,241,40,Action::OpenPaint,"C    Кузов и диски");
                    return Result;
                }
                Box(36,Hint,389,40,Ink,.93f);
                // В свободной мастерской выбираем ближайший кузов с обвесами.
                int Delta=VehicleIndex<=VehicleCount/2 ? -VehicleIndex : VehicleCount-VehicleIndex;
                const char* HintText=CanPaintBody ? "Обвесы доступны на «Сарае»" : "Для тюнинга выберите «Сарай»";
                if (CanPaintBody)
                {
                    for (const int Target:{PosadkaNiva::Model,PosadkaLineup::Tico,PosadkaLineup::Matiz,PosadkaLineup::Lanos,PosadkaLineup::Troyka,PosadkaLineup::Klassik,
                                         PosadkaLineup::SamaraBase,PosadkaLineup::Torp,
                                         PosadkaLineup::Priora,PosadkaLineup::Kalina,PosadkaLineup::Eleven,10,11,12,13,PosadkaLineup::Ten,
                                         PosadkaLineup::Fifteen,PosadkaLineup::Twelve})
                    {
                        const int Shift=Target-VehicleIndex;
                        if (Shift && std::abs(Shift)<std::abs(Delta))
                        {
                            Delta=Shift;
                            HintText=Target==PosadkaLineup::Twelve ? "Обвесы доступны на «Двенашке»" :
                                Target==PosadkaLineup::Tico ? "Обвесы доступны на Tico SX" :
                                Target==PosadkaLineup::Lanos ? "Обвесы доступны на Lanos" :
                                Target==PosadkaLineup::Troyka ? "Обвесы доступны на «Тройке»" :
                                Target==PosadkaLineup::Klassik ? "Обвесы доступны на «Шестёрке»" :
                                Target==10 ? "Обвесы доступны на «Пятёрке»" :
                                Target==11 ? "Обвесы доступны на «Семёрке»" :
                                Target==PosadkaLineup::Eleven ? "Обвесы доступны на 2111" :
                                Target==PosadkaLineup::Ten ? "Обвесы доступны на «Десятке»" :
                                Target==PosadkaLineup::Priora ? "Обвесы доступны на «Приоре»" :
                                Target==PosadkaLineup::Kalina ? "Обвесы доступны на «Калине»" :
                                PosadkaLineup::SamaraKit(Target) ? "Обвесы доступны на «Самаре»" :
                                Target==PosadkaNiva::Model ? "Обвес доступен на «Ниве»" : "Обвесы доступны на Matiz";
                        }
                    }
                }
                Text(HintText,52,Hint+20,17,White,275,false);
                const int Steps=std::abs(Delta);
                const std::string Key=Delta<0 ? "Q" : "E";
                Text(Steps>1 ? Key+" × "+std::to_string(Steps) : Key,378,Hint+20,17,Sky,68,true);
                if (CanPaintBody) Button(184,Bottom,241,40,Action::OpenPaint,"C    Кузов и диски");
                else
                {
                    Box(184,Bottom,241,40,Ink,.93f);
                    Text("Заводская комплектация",304,Bottom+20,16,Soft,223,true);
                }
                return Result;
            }
            Button(193,Bottom,232,40,Action::Open,"Enter    Тюнинг «Сарая»",true);
            Button(36,Bottom-192,389,40,Action::OpenPaint,"C    Окраска кузова и дисков");
            Button(193,Bottom-144,232,40,Action::OpenPerformance,"M    Мотор и ходовая");
            Button(36,Bottom-144,144,40,Action::OpenRide,"P    Посадка");
            Button(36,Bottom-96,144,40,Action::OpenWrap,"V    Винил");
            Button(193,Bottom-96,232,40,Action::OpenStickers,"X    Наклейки");
            Button(36,Bottom-48,144,40,Action::OpenWheels,"W    Колёса");
            Button(193,Bottom-48,232,40,Action::TogglePins,"H    Выбор на машине",C.PinMode);
            return Result;
        }

        const auto& S = C.Current();
        const bool PairTabs=C.PairedHeadlights() && !S.Wheel();
        const bool WingTab=C.SedanSpoiler() && !S.Wheel();
        const float CompareWidth=WingTab ? 180.f : 265.f;
        const char* ApplyLabel=Charge>0 ? "Enter    Купить" : "Enter    Установить";
        Button(Width-436-CompareWidth,Bottom,CompareWidth,40,Action::Compare,"Пробел    Сравнить",C.Comparing);
        Button(Width-429,Bottom,189,40,Action::List,"L    Список деталей",C.Listing);
        Button(Width-233,Bottom,197,40,C.Listing ? Action::List : Action::Close,"Backspace    Назад");
        if (C.Comparing)
        {
            Box(Left,Top,W,48,Ink,.90f);
            Text("УСТАНОВЛЕНО",Left+16,Top+24,18,Sky,W-32,false);
            return Result;
        }
        if (C.Detail().Dist>0)
        {
            if (S.Wheel() && !C.Magnified) Button(432,Bottom,139,40,Action::Magnify,"I    Крупно");
            else Button(36,Bottom,PairTabs ? 179 : 216,40,Action::Magnify,C.Magnified ? "I    К карточке" : "I    Рассмотреть",C.Magnified);
            if (C.Magnified)
            {
                Box(36,32,342,72,Ink,.81f);
                Box(36,32,4,72,Sky,1);
                Text(S.Name,54,53,16,Sky,300,false);
                Text(C.Index<0 ? (S.Wheel() ? "Оси настроены отдельно" : "Свой вариант") : S.Options[C.Index].Name,54,80,21,White,306,false);
                Button(260,Bottom,45,40,Action::PrevOption,"<");
                Button(311,Bottom,45,40,Action::NextOption,">");
                if (C.Pending()) Button(362,Bottom,208,40,Action::Apply,ApplyLabel,true);
                return Result;
            }
        }
        if (!C.Listing && C.Gallery())
        {
            const bool Mixed=C.Index<0;
            const int Count=int(S.Options.size());
            const auto Num=[](int N){ return (N<10 ? "0" : "")+std::to_string(N); };
            const float Mid=Width*.5f;
            const auto Installed=C.GalleryIndex(C.Installed);
            Box(36,28,356,75,Ink,.89f);
            Box(36,28,4,75,Sky,1);
            const char* Parts[]={"ВИНИЛ","ПРАВЫЙ БОРТ","КОРМА","ЛЕВЫЙ БОРТ","ПЕРЕД","ВЕРХ"};
            const std::string Caption=Parts[C.WrapZone()];
            Text(Mixed ? "ВИНИЛ     /     ПО ЗОНАМ" : Caption+"    /    "+Num(C.Index+1)+" ИЗ "+Num(Count),55,49,15,Sky,182,false);
            Text(C.Pending()?"ПРИМЕРКА":"УСТАНОВЛЕНО",302,49,14,C.Pending()?Soft:Gold,145,true);
            Text(Mixed?"Своя ливрея":C.Selected().Name,55,78,25,White,322,false);
            const char* Angles[]={"Обзор","Справа","Сзади","Слева","Спереди","Сверху"};
            static_assert(sizeof(Angles)/sizeof(*Angles)==PosadkaOrbit::WrapViews);
            const float Start=Width-36-6*105;
            Button(Start-211,28,144,38,Action::Zones,C.ByZone?"B    Весь кузов":"B    По зонам",C.ByZone);
            Button(Start-59,28,53,38,Action::NextView,"Tab");
            for (int I=0; I<PosadkaOrbit::WrapViews; ++I)
                Button(Start+105*I,28,102,38,Action::Inspect,Angles[I],I==C.WrapView,I);

            const float Y0=Bottom-102;
            const int Visible=std::min(Count,11);
            const int First=std::clamp(C.Index-Visible/2,0,Count-Visible);
            const float LeftEdge=Mid-Visible*51;
            Box(LeftEdge-2,Y0-3,Visible*102+4,86,Ink,.88f);
            Button(LeftEdge-48,Y0-3,41,86,Action::PrevOption,"<");
            Button(Mid+Visible*51+7,Y0-3,41,86,Action::NextOption,">");
            for (int J=0; J<Visible; ++J)
            {
                const int I=J+First;
                const bool Active=C.Index==I;
                const float U=LeftEdge+J*102+1;
                const bool Enabled=C.Available(I);
                const bool Over=Enabled && X>=U && X<U+100 && Y>=Y0 && Y<Y0+80;
                if (Over && !Active) Result={Action::PickOption,I};
                Box(U,Y0,100,80,Active?Sky:(Over?White:Ink),1);
                Logo(FirstWrap+I,U+2,Y0+4,96,72,0,1);
                if (!Active && !Over) Box(U+2,Y0+4,96,72,Ink,Enabled?.31f:.87f);
                if (!Enabled) Text("Нет принта",U+50,Y0+40,13,Soft,91,true);
                if (I==Installed)
                {
                    Box(U+6,Y0+9,17,6,Ink,1);
                    Box(U+8,Y0+10,13,4,Gold,1);
                }
                if (Active) Box(U,Y0+76,100,4,Sky,1);
            }
            Button(36,Bottom,213,40,C.Pending()?Action::Apply:Action::Close,
                   C.Pending()?ApplyLabel:"Готово",true);
            if (WrapAt(C.Draft,0))
            {
                const int Power=C.Draft.at("wrapOpacity");
                Button(255,Bottom,39,40,Action::Fainter,"−");
                Button(527,Bottom,39,40,Action::Stronger,"+");
                Box(298,Bottom,225,40,Ink,.92f);
                Text("Плотность",309,Bottom+14,15,Soft,117,false);
                Text(std::to_string(Power)+" %",480,Bottom+14,16,White,67,true);
                Box(310,Bottom+28,200,4,Rule,1);
                Box(310,Bottom+28,2*Power,4,Sky,1);
                Box(307+2*Power,Bottom+24,6,12,White,1);
                if (X>=298 && X<523 && Y>=Bottom && Y<Bottom+40)
                    Result={Action::Strength,StrengthAt(X)};
            }
            return Result;
        }
        if (!C.Listing && S.Id==PosadkaNiva::Id)
            Button(Width-316,Top-48,280,38,Action::PickOption,"Del    Снять обвес",false,0);
        if (!C.Listing && C.SamaraBody() && !S.Wheel())
        {
            Button(Width-316,Top-48,280,38,Action::PickOption,
                   S.Id=="spoiler" ? "Del    Снять спойлер" :
                   S.Id=="headlights" ? "Del    Заводские фары" : "Del    Заводской вариант",false,0);
            if (C.SamaraKit())
                Button(36,Bottom,PairTabs ? 179 : 216,40,Action::NextView,C.RearKitView ? "Tab    Вид спереди" : "Tab    Вид сзади");
            float U=PairTabs ? 220.f : 260.f;
            const auto Tab=[&](const char* Key,const char* Label,float Size)
            {
                Button(U,Bottom,Size,40,Action::Open,Label,S.Id==Key,C.SectionOf(Key));
                U+=Size+4;
            };
            Tab("kit","Обвесы",82);
            Tab("fbumper","Перед",66);
            if (PairTabs) Tab("headlights","Фары",56);
            Tab("grille","Решётка",85);
            Tab("rbumper","Зад",PairTabs ? 46 : 66);
            if (WingTab) Tab("spoiler","Спойлер",84);
        }
        if (!C.Listing && C.CompactBody && !S.Wheel())
        {
            Button(Width-316,Top-48,280,38,Action::PickOption,
                   S.Id=="lashes" ? "Del    Снять реснички" : "Del    Заводской вариант",false,0);
            const bool Roof=S.Id=="roofRails";
            Button(260,Bottom,88,40,Action::Open,Roof ? "Обвесы" : "Рейлинги",false,
                   C.SectionOf(Roof ? "kit" : "roofRails"));
            Button(352,Bottom,59,40,Action::Open,"Фары",S.Id=="headlight",C.SectionOf("headlight"));
            Button(415,Bottom,91,40,Action::Open,"Реснички",S.Id=="lashes",C.SectionOf("lashes"));
            Button(510,Bottom,61,40,Action::Open,"Винил",S.Id=="vinyl",C.SectionOf("vinyl"));
        }
        if (!C.Listing && S.Wheel())
        {
            if (VehicleIndex && CanPaintBody)
                Button(Width-316,Top-48,280,38,Action::StockWheels,
                       C.Target==Axle::Both ? "Del    Вернуть штатные колёса" : "Del    Вернуть штатные на оси");
            Box(Left,Top-48,48,38,Ink,.92f);
            Text("Tab",Left+24,Top-29,16,Soft,40,true);
            Button(Left+50,Top-48,94,38,Action::All,"Обе оси",C.Target==Axle::Both);
            Button(Left+146,Top-48,96,38,Action::Front,"Передняя",C.Target==Axle::Front);
            Button(Left+244,Top-48,96,38,Action::Rear,"Задняя",C.Target==Axle::Rear);

            const auto Tool = [&](int X0,int B,const char* Id,const char* Title)
            {
                const int I=C.SectionOf(Id);
                Button(Left+X0,Bottom,B,40,Action::Open,Title,C.Section==I,I);
            };
            Tool(0,77,"rims","Диски");
            Tool(79,85,"rimFace","Основа");
            Tool(166,74,"rimLip","Обод");
            Tool(242,98,"rimSize","Размер");
        }
        if (RimCards::Active(C))
        {
            // Двойное место под штатный диск. Если на осях разные размеры,
            // у одного из дисков может отсутствовать колпак.
            constexpr float Step=RimCards::Step;
            const float Start=Width-36-RimCards::Width;
            const int Stock=RimCards::Stock(C,VehicleIndex,C.Target==Axle::Rear);
            const int Second=C.Target==Axle::Both ? RimCards::Stock(C,VehicleIndex,true) : Stock;
            const bool Inside=OverRims(C);
            int Hover=-1;
            for (int I=0;I<RimCards::Count;++I)
            {
                const int Place=I ? I+1 : 0;
                const float U=Start+Step*(Place%3),V=Top+Step*(Place/3),Span=I ? Step : 2*Step;
                const bool Over=Inside && X>=U && X<U+Span && Y>=V && Y<V+Step;
                if (Over)
                {
                    Hover=I;
                    Result={Action::PickOption,I};
                }
                const bool On=C.Index==I;
                const bool Front=C.Target!=Axle::Rear && C.IsFittedAxle(I,false);
                const bool Rear=C.Target!=Axle::Front && C.IsFittedAxle(I,true);
                const float B=Span-2,H=Step-2;
                Box(U,V,B,H,Over ? White : On ? Sky : Ink,Over || On ? 1.f : .88f);
                if (On || Over) Box(U+2,V+2,B-4,H-4,On ? 0x12415a : Panel,1);
                Logo(FirstRim+(I ? RimCards::Design(VehicleIndex,I) : Stock),U,V,H,H,0,1);
                if (!I)
                {
                    if (Second!=Stock) Logo(FirstRim+Second,U+Step,V,H,H,0,1);
                    else Text("ЗАВОД",U+Step*1.45f,V+H/2,15,White,Step-10,true);
                }
                if (Front || Rear)
                {
                    const bool Pair=C.Target!=Axle::Both || (Front && Rear);
                    if (!Pair)
                    {
                        Box(U,V,17,17,Gold,1);
                        Text(Front ? "П" : "З",U+8.5f,V+8.5f,14,Ink,14,true);
                    }
                    Box(U,V+H-4,B,4,Gold,1);
                }
            }
            const float Y0=Top+RimCards::Height;
            Box(Start,Y0,RimCards::Width-2,34,Ink,.93f);
            const std::string Title=Hover>=0 ? S.Options[Hover].Name :
                C.Target==Axle::Both && C.Installed.at("rims")!=C.Installed.at("rims.rear") ?
                "П — перед   /   З — зад" : "Установлено";
            if (Hover<0) Box(Start+10,Y0+15,14,4,Gold,1);
            Text(Title,Start+RimCards::Width/2+(Hover<0 ? 6 : 0),Y0+17,16,
                 Hover<0 ? Gold : White,RimCards::Width-(Hover<0 ? 46 : 16),true);
        }
        if (C.QuickParts())
        {
            const float RowY=Bottom-70,Start=QuickLeft(C),Step=QuickWidth(C);
            const bool InRow=OverQuickParts(C);
            for (int I=0;I<int(S.Options.size());++I)
            {
                const auto& Option=S.Options[I];
                const float U=Start+I*Step;
                const bool Over=InRow && X>=U && X<U+Step,On=I==C.Index,Fitted=C.IsFitted(I);
                if (Over) Result={Action::PickOption,I};
                const unsigned Foreground=Over || On ? Ink : White;
                Box(U,RowY,Step-4,56,Over ? White : On ? Sky : Ink,On || Over ? .98f : .88f);
                const bool Narrow=Step<180;
                const float DigitY=RowY+(Narrow ? 15 : 28),Inset=Narrow ? 8.f : 43.f;
                Box(U+8,DigitY-(Narrow ? 10 : 14),Narrow ? 20 : 26,Narrow ? 20 : 28,Over || On ? Ink : Panel,1);
                Text(std::to_string(I+1),U+(Narrow ? 18 : 21),DigitY,16,White,18,true);
                Text(Fitted ? "На машине" : On ? "Примерка" : QuickNote(S,I),
                    U+(Narrow ? 34 : 43),RowY+16,14,On || Over ? Ink : Fitted ? Gold : Soft,Step-(Narrow ? 43 : 53),false);
                Text(Option.Name,U+Inset,RowY+36,17,Foreground,Step-Inset-10,false);
                if (Fitted) Box(U,RowY+53,Step-4,3,Gold,1);
            }
        }
        const auto& Item = S.Options[std::max(C.Index,0)];
        const bool Own = C.Index < 0;
        const bool RimChannel=S.Id=="rimFace" || S.Id=="rimLip";
        const bool CustomPaint=Own && (S.Id=="color" || S.Id=="finish" || (RimChannel &&
            (C.Target!=Axle::Both || (C.Installed.at(S.Id)==C.Installed.at(WheelKey(S.Id,true)) &&
             C.WheelLacquer[S.Id=="rimLip"]==C.WheelLacquer[2+(S.Id=="rimLip")]))));
        const bool Mixed=Own && S.Wheel() && !CustomPaint;
        const auto Number = [](int I){ return (I < 10 ? "0" : "") + std::to_string(I); };
        Box(Left,Top,W,530,Panel,.83f);
        Box(Left,Top,W,30,Ink,.86f);
        Text("БОКС  35",Left+14,Top+15,14,White,82,false);
        Text("ПОСАДКА 35",Left+W/2,Top+15,14,Soft,144,true);
        Text(Number(C.Section+1)+" / "+Number(int(C.Slots.size())),Left+W-52,Top+15,14,White,78,true);
        if (C.Listing)
        {
            const int Count = std::min(10,int(C.Slots.size()));
            const int Start = std::clamp(C.Section-4,0,int(C.Slots.size())-Count);
            for (int I=0; I<Count; ++I)
            {
                const int N = Start+I;
                Button(Left,Top+32+I*45,W,43,Action::Open,Number(N+1)+"    "+C.Slots[N].Name,N==C.Section,N);
            }
            Button(Left,Top+483,W/2-1,47,Action::PrevSlot,"Вверх");
            Button(Left+W/2+1,Top+483,W/2-1,47,Action::NextSlot,"Вниз");
            return Result;
        }

        Box(Left,Top+30,W,44,White,1);
        Text(S.Name,Left+15,Top+52,21,Ink,W-112,false);
        // В сборке номер 0 всегда означает заводской размер, на экране диаметры идут по возрастанию.
        constexpr int Order[]={2,3,0,1};
        const bool Diameter=S.Id=="rimSize" && S.Options.size()==4;
        int Position=C.Index+1;
        if (Diameter)
            for (int I=0; I<4; ++I) if (Order[I]==C.Index) Position=I+1;
        Text(Own ? "—" : std::to_string(Position)+" / "+std::to_string(S.Options.size()),
             Left+W-45,Top+52,17,Ink,70,true);
        Button(Left-47,Top+130,40,56,Action::PrevOption,"<");
        Button(Left+W+7,Top+130,RimCards::Active(C) ? 36 : 40,56,Action::NextOption,">");
        auto Emblem = [&](int Index, float DX)
        {
            const auto& Option=S.Options[std::max(0,Index)];
            if (RimCards::Brakes(S) && Index>=0)
            {
                // Лента движется по всей ширине карточки. Обрезаем текстуру
                // вместе с прямоугольником, иначе на краю деталь сжимается.
                const bool Rotor=S.Id=="disc";
                const int Start=Rotor ? RimCards::FirstDisc : RimCards::FirstCaliper;
                const float Origin=Left+14+DX, X0=std::max(Origin,Left);
                const float Span=std::min(Origin+128,Left+W)-X0;
                if (Span>0) Logo(FirstRim+Start+Index,X0,Top+77,Span,128,(X0-Origin)/128,Span/128);
                const float From=std::max(Origin+140,Left),To=std::min(Origin+304,Left+W);
                if (To-From>48)
                {
                    constexpr const char* DiscLabels[]={"ГЛАДКИЙ","90 ОТВЕРСТИЙ","8 НАСЕЧЕК","КАРБОН-КЕРАМИКА"};
                    constexpr const char* CaliperLabels[]={"ПЛАВАЮЩАЯ СКОБА","2 ПАРЫ ПОРШНЕЙ","3 ПАРЫ ПОРШНЕЙ","ГОНОЧНАЯ СКОБА"};
                    Text(Option.Brand,(From+To)/2,Top+132,30,White,To-From,true);
                    Text(Rotor ? DiscLabels[Index] : CaliperLabels[Index],(From+To)/2,Top+164,14,Sky,To-From,true);
                }
                return;
            }
            const float A=Left+48+DX, U=std::max(A,Left), B=std::min(A+244,Left+W)-U;
            if (B<=0) return;
            int Mark=Option.Logo;
            if (S.Id=="rims" && Mark<0)
            {
                if (Option.Brand=="ВОЛГРА") Mark=FirstRimBrand;
                else if (Option.Brand=="ЯРКОВ") Mark=FirstRimBrand+1;
            }
            if (Mark>=0 && Index>=0) Logo(Mark,U,Top+98,B,107,(U-A)/244,B/244);
            else Text(Index<0 ? (C.SamaraBody() ? S.Options.front().Brand : C.CompactBody ? "M150" : "САРАЙ") : Option.Brand,U+B/2,Top+154,39,White,B,true);
        };
        if (Mixed)
        {
            Text("ПЕРЕДНЯЯ ОСЬ",Left+16,Top+96,14,Soft,W-32,false);
            Text(RimChannel && C.WheelLacquer[S.Id=="rimLip"].Tint>=0 ? "Своя эмаль" :
                 S.Options[C.Installed.at(S.Id)].Name,Left+16,Top+123,21,White,W-32,false);
            Box(Left+16,Top+143,W-32,1,Rule,.75f);
            Text("ЗАДНЯЯ ОСЬ",Left+16,Top+160,14,Soft,W-32,false);
            Text(RimChannel && C.WheelLacquer[2+(S.Id=="rimLip")].Tint>=0 ? "Своя эмаль" :
                 S.Options[C.Installed.at(WheelKey(S.Id,true))].Name,Left+16,Top+187,21,White,W-32,false);
        }
        else if (!Item.Color.empty())
        {
            // Палитра показывает сразу все оттенки. Выбор меняет только примеряемую зону.
            for (int I=0; I<int(S.Options.size()); ++I)
            {
                const float U=Left+15+63*(I%5), V=Top+85+41*(I/5);
                const bool Over=X>=U && X<U+58 && Y>=V && Y<V+36;
                if (Over) Result={Action::PickOption,I};
                Box(U,V,58,36,I==C.Index?Sky:(Over?White:Ink),1);
                const float Edge = I==C.Index || Over ? 3.f : 1.f;
                Box(U+Edge,V+Edge,58-2*Edge,36-2*Edge,
                    unsigned(std::strtoul(S.Options[I].Color.c_str(),nullptr,16)),1);
                if (I==C.Index)
                {
                    Box(U+23,V+12,12,12,Ink,1);
                    Box(U+26,V+15,6,6,White,1);
                }
            }
        }
        else if (Diameter)
        {
            Text(Item.Name,Left+W/2,Top+120,40,White,W-36,true);
            for (int I=0; I<4; ++I)
                Button(Left+14+I*79,Top+164,75,38,Action::PickOption,S.Options[Order[I]].Name,
                       C.Index==Order[I],Order[I]);
        }
        else if (C.Strip.Tiles.empty()) Emblem(C.Index,0);
        else
        {
            const double Shift=C.Strip.Offset();
            for (const auto& T : C.Strip.Tiles) Emblem(T.Index,float((T.Place+Shift)*W));
        }
        const int Price=VehicleIndex ? 0 : Charge>=0 ? Charge : Item.Price;
        if (Price && !Own)
            Text(std::to_string(Price)+" ₽",Left+W-62,Top+222,22,Gold,105,true);
        else if (Charge==0 && C.Pending())
            Text("Бесплатно",Left+W-65,Top+222,17,Sky,110,true);
        Text(C.Pending() ? "ПРИМЕРКА" : "УСТАНОВЛЕНО",Left+14,Top+221,15,C.Pending()?Soft:Gold,182,false);
        Box(Left,Top+238,W,42,White,1);
        Text(CustomPaint ? "Своя эмаль" : Mixed ? "Разные настройки осей" : (Own ? "Индивидуальная сборка" : Item.Name),Left+14,Top+259,20,Ink,W-28,false);
        Box(Left,Top+280,W,37,Ink,.52f);
        Text("Описание",Left+14,Top+298,17,White,W-28,false);
        const std::string Description = CustomPaint ?
            "Для настройки своей эмали выйди в обзор и нажми C. Выбор здесь заменит только цвет или покрытие." : Mixed ?
            "Выбери ось сверху или нажми Tab. Стрелки влево и вправо позволяют примерить один вариант на все четыре колеса." : Own ? "Своя комбинация деталей. Выбери комплект или оставь текущую сборку." :
            RimCards::Active(C) && (C.Index || !VehicleIndex) ? RimCards::Description(C.Index) :
            RimCards::Brakes(S) && (C.Index || !VehicleIndex) ? RimCards::BrakeDescription(S,C.Index) : Item.Description;
        std::string Line;
        int Row = 0, Len = 0;
        size_t Begin = 0;
        for (size_t I=0; I<=Description.size(); ++I)
        {
            if (I < Description.size() && Description[I] != ' ') continue;
            const auto Word = Description.substr(Begin,I-Begin);
            int N = 0;
            for (unsigned char Letter : Word) N += (Letter & 192) != 128;
            if (Len && Len+1+N > 34)
            {
                Text(Line,Left+14,Top+337+Row*21,17,White,W-28,false);
                Line.clear();
                Len = 0;
                ++Row;
            }
            if (Len) { Line += " "; ++Len; }
            Line += Word;
            Len += N;
            Begin = I+1;
        }
        Text(Line,Left+14,Top+337+Row*21,17,White,W-28,false);
        if (RimCards::Active(C) && !Mixed && (C.Index || !VehicleIndex) && Row<=3)
        {
            const auto& Mount=PosadkaWheelMount::For(PosadkaWheelMount::Family(VehicleIndex));
            const auto Millimetres=[](double Value)
            {
                const int D=int(Value*10.+.5);
                return std::to_string(D/10)+(D%10 ? ","+std::to_string(D%10) : "")+" мм";
            };
            Box(Left+16,Top+410,W-32,50,Ink,.62f);
            Box(Left+W/2,Top+417,1,36,Rule,.75f);
            Text("РАЗБОЛТОВКА",Left+W/4+8,Top+423,13,Soft,142,true);
            Text("ДИАМЕТР ЦО",Left+W*3/4-8,Top+423,13,Soft,142,true);
            Text(std::to_string(Mount.Lugs)+" × "+Millimetres(Mount.Pitch),Left+W/4+8,Top+445,17,White,142,true);
            Text(Millimetres(Mount.Bore),Left+W*3/4-8,Top+445,17,White,142,true);
        }
        else if (RimCards::Brakes(S) && Row<=3)
        {
            const int Base=S.Id=="disc" ? RimCards::FirstDisc : RimCards::FirstCaliper;
            for (int I=0;I<4;++I)
            {
                const float U=Left+16+I*78,V=Top+410;
                const bool Over=X>=U && X<U+74 && Y>=V && Y<V+52;
                if (Over) Result={Action::PickOption,I};
                const bool Selected=I==C.Index;
                Box(U,V,74,52,Over ? White : Selected ? Sky : Ink,Over || Selected ? 1.f : .8f);
                if (Selected || Over) Box(U+2,V+2,70,48,Selected ? 0x12415a : Panel,1);
                Logo(FirstRim+Base+I,U+13,V+1,48,48,0,1);
                // Полоса слева и справа показывает установленную переднюю и заднюю пары.
                for (int AxleId=0;AxleId<2;++AxleId)
                    if (C.IsFittedAxle(I,AxleId!=0) && (C.Target==Axle::Both || (C.Target==Axle::Rear)==(AxleId!=0)))
                    {
                        const bool Both=C.Target==Axle::Both;
                        Box(U+(Both ? AxleId*37 : 0),V+49,Both ? 37 : 74,3,Gold,1);
                    }
            }
        }
        else if (S.Id=="spoiler" && WingTab && Row<=3)
        {
            Box(Left+16,Top+410,W-32,50,Ink,.62f);
            Text("КРЫШКА БАГАЖНИКА",Left+W/2,Top+423,13,Soft,W-44,true);
            Text("Совместим с любым обвесом",Left+W/2,Top+445,16,C.Pending() ? Sky : White,W-44,true);
        }
        else if (S.Id=="headlights" && Row<=3)
        {
            Box(Left+16,Top+410,W-32,50,Ink,.62f);
            Text("МЕНЯЮТСЯ ПАРОЙ",Left+W/2,Top+423,13,Soft,W-44,true);
            Text("Обвес останется прежним",Left+W/2,Top+445,16,C.Pending() ? Sky : White,W-44,true);
        }
        else if (C.SamaraBody() && !S.Wheel() && Row<=3)
        {
            // На смешанном комплекте видны и состав, и отличия от установленного.
            constexpr const char* Keys[]={"fbumper","grille","rbumper"};
            constexpr const char* Titles[]={"ПЕРЕД","РЕШЁТКА","ЗАД"};
            for (int I=0;I<3;++I)
            {
                const auto Key=Keys[I];
                const int N=C.Visible().at(Key);
                const auto& Choice=C.Slots[C.SectionOf(Key)].Options[N];
                const float U=Left+66+I*104;
                const bool Changed=N!=C.Installed.at(Key);
                Box(U-50,Top+410,100,50,Ink,.62f);
                Text(Titles[I],U,Top+423,13,Soft,94,true);
                Text(N ? Choice.Brand : "ЗАВОД",U,Top+445,16,Changed ? Sky : White,94,true);
            }
        }
        Box(Left+14,Top+468,W-28,1,Rule,.56f);
        Button(Left+14,Top+478,W-28,39,C.Pending()?Action::Apply:Action::List,
               C.Pending() ? ApplyLabel : "L    К списку деталей",true);
        Box(Left,Top+534,W,30,Ink,.82f);
        Text("Вверх / вниз     Узел      Влево / вправо     Вариант",Left+W/2,Top+549,15,White,W-18,true);
        return Result;
    }

    // Метки и подписи рисуются в тех же координатах, в которых проверяется попадание мыши.
    template<class PaintBox, class PaintText, class PaintLine>
    void DrawPins(const Catalog& C, const std::vector<PosadkaPins::Mark>& Marks,
                  PaintBox Box, PaintText Text, PaintLine Line, const PosadkaRail::Cursor* Cursor=nullptr,
                  const char* Component=nullptr) const
    {
        const int Hover=PosadkaPins::Pick(Marks,X,Y);
        const int Active=Cursor ? Cursor->Selected : -1;
        for (const auto& M:Marks)
            if (M.TipX>=0)
            {
                Line(M.TipX,M.TipY,M.X,M.Y,Ink,3);
                Line(M.TipX,M.TipY,M.X,M.Y,Soft,1);
                Box(M.TipX-2,M.TipY-2,4,4,Sky,1);
            }
        for (int I=0; I<int(Marks.size()); ++I)
        {
            const auto& M = Marks[I];
            const bool Wheel = M.Axle>=0;
            const bool On=Hover==I || Active==I;
            const double R=Active==I ? 8 : On ? 13 : Wheel ? 7 : 5;
            const unsigned Tint=On ? White : Soft;
            for (int J=0; J<20; ++J)
            {
                const double A=J*PosadkaOrbit::Pi/10, B=(J+1)*PosadkaOrbit::Pi/10;
                auto Stroke = [&](double Radius, unsigned Color, double Thickness)
                {
                    Line(M.X+Radius*std::cos(A),M.Y+Radius*std::sin(A),
                         M.X+Radius*std::cos(B),M.Y+Radius*std::sin(B),Color,Thickness);
                };
                Stroke(R*.56,Ink,R*1.1);
                Stroke(R,Tint,On ? 2.5 : 1.5);
                if (On && Active!=I && !(J%2)) Stroke(R+3,White,2.8);
            }
            Box(M.X-2,M.Y-2,4,4,On||Wheel ? Sky : White,1);
        }
        if (Active>=0 && Active<int(Marks.size()))
        {
            // Вращение кольца заканчивается раньше камеры. На быстрых перелётах
            // оставляем открытой саму деталь, пока подпись не встала на место.
            for (int J=0; J<33; ++J)
            {
                const double A=Cursor->Angle+J*2*PosadkaOrbit::Pi/33;
                const double B=A+.13;
                auto Arc=[&](unsigned Tint, double Thickness)
                {
                    Line(Cursor->X+20*std::cos(A),Cursor->Y+20*std::sin(A),
                         Cursor->X+20*std::cos(B),Cursor->Y+20*std::sin(B),Tint,Thickness);
                };
                Arc(Ink,4);
                Arc(White,2);
            }
            const auto& Pin=Marks[Active];
            if (!Cursor->ShowLabel || std::hypot(Pin.X-Cursor->X,Pin.Y-Cursor->Y)>2) return;
        }
        const int Caption=Active>=0 ? Active : Hover;
        if (Caption<0 || Caption>=int(Marks.size())) return;
        const auto& M=Marks[Caption];
        const double Mid=std::clamp(M.X,122.,double(Width)-122.);
        const std::string Name=Component ? Component : M.Axle==1 ? "Задние колёса" :
            M.Axle==0 ? "Передние колёса" : C.Slots[M.Section].Name;
        double V=M.Y < 167 ? M.Y+52 : M.Y-52;
        if (Component)
            for (int Step:{-52,52,-112,112,-172,172})
            {
                const double Y0=M.Y+Step;
                if (Y0<24 || Y0>Height-90) continue;
                if (std::none_of(Marks.begin(),Marks.end(),[&](const auto& Other) {
                    return std::abs(Other.X-Mid)<135 && std::abs(Other.Y-Y0)<37;
                })) { V=Y0; break; }
            }
        Box(Mid-114,V-16,228,32,Ink,.83f);
        Box(Mid-18,V+15,36,2,Sky,1);
        Text(Name,Mid,V,18,White,213,true);
    }

    static int StrengthAt(float PointerX)
    {
        return 5*std::clamp(int(std::round((PointerX-310.f)/10.f)),1,20);
    }

    Hit Pick(const Catalog& C) const
    {
        auto Skip = [](auto&&...) {};
        return Draw(C,{},Skip,Skip,Skip);
    }
};
}
