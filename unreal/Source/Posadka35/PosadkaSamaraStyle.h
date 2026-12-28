#pragma once
#include "PosadkaSamaraParts.h"
#include "PosadkaStyle.h"

namespace PosadkaSamara
{
inline void Install(PosadkaStyle::Build& Build,const Setup& Values,int Id=0,int Headlights=0,int Spoiler=0)
{
    for (std::size_t I=0;I<Parts.size();++I) Build[Parts[I].Id]=Values[I];
    if (Paired(Id)) Build[Headlamps[0].Id]=Headlights;
    if (HasSpoiler(Id)) Build[RearWing.Id]=Spoiler;
}

inline std::string InstalledAsset(int Id,int Panel,const PosadkaStyle::Build& Assembly)
{
    const auto* P=ForPanel(Id,Panel);
    return P ? Asset(Id,Panel,Assembly.at(P->Id)) : std::string{};
}

inline void Populate(PosadkaStyle::Catalog& Menu,const Setup& Values,int Id,int Headlights=0,int Spoiler=0)
{
    struct Category
    {
        const char* Name;
        PosadkaOrbit::View Camera;
        PosadkaOrbit::Vec Anchor;
        const char* Description[3];
    };
    const bool Ten=PosadkaLineup::TenFamily(Id);
    const bool Kalina=Id==PosadkaLineup::Kalina;
    const bool Priora=Id==PosadkaLineup::Priora;
    const bool Wagon=Id==PosadkaLineup::Eleven;
    const bool Twelve=Id==PosadkaLineup::Twelve;
    const bool Torp=PosadkaLineup::Samara2(Id);
    const double Rear=Wagon ? -2.15 : Twelve ? -2.035 : Ten ? -2.13 : Id==PosadkaLineup::Fifteen ? -2.18 : Id==13 ? -2.13 : Torp ? -1.972 : -1.93;
    const char* Model=Priora ? "2170" : Kalina ? "1118" : Wagon ? "2111" : Twelve ? "2112" : Ten ? "2110" : "САМАРА";
    const char* Kits=Wagon ? "Комплекты «Универсала»" : Twelve ? "Комплекты «Двенашки»" :
        Ten ? "Комплекты «Десятки»" : "Комплекты «Самары»";
    const Category Standard[]={
        {"Передний бампер",{-.48,.077,3.72,{0,Torp ? .44 : .51,Torp ? 1.13 : 1.01},.8},{Ten ? 209. : Torp ? 212. : 206.,36.,Torp ? 32. : 38.},{
            Ten ? "Узкая нижняя юбка и прямоугольные противотуманные фары с рифлёным стеклом." :
            Torp ? "Широкий серый пояс и сдвоенный воздухозаборник." :
                "Штатный чёрный бампер с узким нижним воздухозаборником.",
            Ten ? "Юбка в цвет кузова, прямоугольные фары и широкий нижний проём." :
            "Юбка под цвет кузова, круглые противотуманные фары и тонкая нижняя губа.",
            Ten ? "Круглые противотуманные фары, ромбическая сетка и чёрный сплиттер." :
            "Трапециевидный воздухозаборник с сеткой, боковые каналы и выступающий сплиттер."}},
        {"Задний бампер",{-2.67,.083,3.72,{0,.48,Rear+1.01},.8},{Rear*100.,39.,41.},{
            Wagon ? "Широкий штатный бампер под пятой дверью. Номер остаётся на двери." :
            Ten ? "Штатный бампер с углублением под номер и одним вырезом под выпуск." :
            Id==PosadkaLineup::Fifteen ? "Серый пояс, ниша номера с двумя плафонами и окрашенная юбка." :
            Torp ? "Серый молдинг, окрашенная юбка и один выпуск слева." :
                "Высокий чёрный бампер. Труба глушителя остаётся под нижней кромкой.",
            Ten ? "Два боковых катафота и окрашенная нижняя юбка." :
            Torp ? "Окрашенный бампер с тонкой окантовкой и двумя катафотами." :
                "Гладкая юбка в цвет кузова, тонкая тёмная кромка и вырез под выпуск.",
            Ten || Torp ? "Глубокая юбка и тёмный диффузор с продольными рёбрами." :
                "Утопленная вставка с рёбрами диффузора и два узких красных катафота."}},
        {"Решётка радиатора",{-.28,.103,2.06,{0,Torp ? .62 : .74,Torp ? 1.56 : 1.47},.72},{Ten ? 206. : Torp ? 209. : 201.,0.,Ten ? 65. : Torp ? 59. : 69.},{
            Ten ? "Утопленные тёмные планки и овальная эмблема на окрашенной рамке." :
            Torp ? "Узкая штатная решётка под кромкой капота." :
                "Штатная решётка с эмблемой между прямоугольными фарами.",
            Ten ? "Три полированные планки. Эмблема опущена к центру проёма." :
            Torp ? "Две хромированные планки и тонкая полированная рамка." :
                "Узкие горизонтальные ламели с полированной окантовкой.",
            Ten ? "Ромбическая сетка без эмблемы в окрашенной рамке." :
            "Чёрная сквозная сетка с красным акцентом."}},
        {Kits,{-.82,.14,Ten || Id==PosadkaLineup::Fifteen ? 7.03 : Id==13 ? 6.85 : Torp ? 6.72 : 6.36,{0,.73,.06},.94},{Ten ? 175. : Torp ? 205. : 198.,Ten ? 35. : 45.,Ten ? 83. : Torp ? 73. : 77.},{
            "Вернуть оба бампера и решётку. Окраска, оклейка и колёса сохранятся.",
            "Дорожный обвес с противотуманными фарами и юбками в цвет кузова.",
            "Спортивный обвес с сеткой, передним сплиттером и задним диффузором."}}
    };
    constexpr Category Sedan1118[]={
        {"Передний бампер",{-.48,.077,3.72,{0,.48,.91},.8},{198.,42.,37.},{
            "Прямоугольный воздухозаборник и круглые противотуманные фары в боковых нишах.",
            "Нижняя губа в цвет кузова. По краям остаются круглые противотуманные фары.",
            "Широкий воздухозаборник с чёрной сеткой и выступающий сплиттер."}},
        {"Задний бампер",{-2.67,.083,3.72,{0,.48,-1.01},.8},{-202.,39.,41.},{
            "Гладкий окрашенный бампер. Номер остаётся на крышке багажника.",
            "Нижняя кромка в цвет кузова и два красных катафота.",
            "Глубокая юбка с тёмным диффузором."}},
        {"Решётка радиатора",{-.28,.103,2.06,{0,.70,1.38},.72},{197.,0.,65.},{
            "Три чёрные горизонтальные планки и овальная эмблема по центру.",
            "Полированные планки между блок-фарами.",
            "Чёрная сетка по всей ширине проёма."}},
        {"Комплекты «Калины»",{-.82,.14,6.86,{0,.75,.06},.94},{169.,35.,83.},{
            "Вернуть оба бампера и решётку. Выбранные фары, окраска и колёса сохранятся.",
            "Полированная решётка, окрашенная губа и красные катафоты сзади.",
            "Чёрная сетка, широкий воздухозаборник, сплиттер и задний диффузор."}}
    };
    constexpr Category Sedan2170[]={
        {"Передний бампер",{-.48,.077,3.79,{0,.48,1.055},.8},{212.,41.,37.},{
            "Узкий воздухозаборник с горизонтальными планками и круглые противотуманные фары.",
            "Окрашенная нижняя губа повторяет изгиб бампера.",
            "Выступающий тёмный сплиттер под передним бампером."}},
        {"Задний бампер",{-2.67,.083,3.79,{0,.48,-1.17},.8},{-216.,39.,41.},{
            "Окрашенный бампер с двумя красными катафотами. Номер на крышке багажника.",
            "Нижняя кромка в цвет кузова.",
            "Тёмный диффузор с продольными рёбрами."}},
        {"Решётка радиатора",{-.28,.103,2.08,{0,.65,1.52},.72},{211.,0.,61.5},{
            "Горизонтальные планки, светлая верхняя окантовка и овальная эмблема.",
            "Полированные ламели между блок-фарами.",
            "Тёмная решётка без эмблемы."}},
        {"Комплекты «Приоры»",{-.82,.14,7.22,{0,.73,.06},.94},{175.,35.,83.},{
            "Вернуть штатные бамперы и решётку. Выбранные фары и спойлер сохранятся.",
            "Полированные ламели решётки и нижние кромки обоих бамперов в цвет кузова.",
            "Решётка без эмблемы, передний сплиттер и задний диффузор."}}
    };
    static_assert(std::size(Standard)==Parts.size()+1 && std::size(Sedan1118)==std::size(Standard) &&
                  std::size(Sedan2170)==std::size(Standard));
    const auto& Groups=Priora ? Sedan2170 : Kalina ? Sedan1118 : Standard;
    Install(Menu.Installed,Values,Id,Headlights,Spoiler);
    constexpr const char* Names[]={"Заводской вариант","Линия","Спринт"};
    for (std::size_t J=0;J<std::size(Groups);++J)
    {
        const auto I=(J+Parts.size())%std::size(Groups);
        const bool Kit=I==Parts.size();
        auto& S=Menu.Slots.emplace_back();
        S.Name=Groups[I].Name;
        S.Id=Kit ? "kit" : Parts[I].Id;
        for (int N=0;N<3;++N)
        {
            auto& O=S.Options.emplace_back();
            O.Name=Names[N];
            O.Brand=N==2 ? "СПРИНТ" : N==1 ? "ЛИНИЯ" : Model;
            O.Description=Groups[I].Description[N];
            O.Pose=Groups[I].Camera;
            O.Pin=Groups[I].Anchor;
            if (Kit) Install(O.Kit,{N,N,N});
            else O.Mesh=Asset(Id,Parts[I].Panel,N);
        }
    }
    if (HasSpoiler(Id))
    {
        auto& Wing=Menu.Slots.emplace_back();
        Wing.Id=RearWing.Id;
        Wing.Name="Спойлер";
        constexpr const char* Titles[]={"Без спойлера","Кромка","На опорах"};
        constexpr const char* Notes[]={
            "Штатная крышка багажника без накладок.",
            "Узкая окрашенная накладка повторяет изгиб задней кромки крышки.",
            "Приподнятое крыло на двух опорах. Между крылом и крышкой остаётся просвет."
        };
        const double X=Kalina ? -1.85 : Ten ? -1.97 : -1.98;
        const double H=Kalina ? 1.02 : Ten ? .977 : .944;
        for (int N=0;N<RearWing.Count;++N)
        {
            auto& O=Wing.Options.emplace_back();
            O.Name=Titles[N];
            O.Brand=N==2 ? "СПРИНТ" : N==1 ? "ЛИНИЯ" : Id==13 ? "21099" : Model;
            O.Description=Notes[N];
            O.Pose={-2.47,.268,3.28,{0.,H,X+.46},.81};
            O.Pin={100.*X,0.,100.*H};
            O.Mesh=Asset(Id,RearWing.Panel,N);
        }
    }
    if (!Paired(Id)) return;
    // Самостоятельная пара фар. В пресеты обвеса выше входят только Parts.
    auto& Lamps=Menu.Slots.emplace_back();
    Lamps.Id=Headlamps[0].Id;
    Lamps.Name="Блок-фары";
    struct Pair {const char *Name,*Brand,*Description;};
    const Pair Options[]={
        {"Заводские",Model,Priora ? "Блок-фары 2170 с раздельными отражателями ближнего и дальнего света." :
            Kalina ? "Блок-фары 1118 со светлыми отражателями и янтарной секцией поворотника." :
            "Штатная пара фар с рифлёным стеклом и янтарным рассеивателем поворотника."},
        {"Хрусталь","ХРУСТАЛЬ",Priora ? "Светлые кольца вокруг отражателей под прозрачным стеклом." :
            "Светлый отражатель. За прозрачным стеклом поворотника видна янтарная лампа."},
        {"Графит","ГРАФИТ",Priora ? "Тёмная маска и линза ближнего света." :
            "Тёмная маска вокруг отражателей. Поворотник с прозрачным стеклом и янтарной лампой."}
    };
    static_assert(std::size(Options)==Headlamps[0].Count && Headlamps[0].Count==Headlamps[1].Count);
    for (int N=0;N<Headlamps[0].Count;++N)
    {
        auto& O=Lamps.Options.emplace_back();
        O.Name=Options[N].Name;
        O.Brand=Options[N].Brand;
        O.Description=Options[N].Description;
        O.Pose={-.105,.095,3.47,{0.,Kalina ? .68 : .655,Kalina ? 1.37 : Priora ? 1.50 : 1.48},.81};
        O.Pin=Priora ? PosadkaOrbit::Vec{202.,61.,65.} :
              Kalina ? PosadkaOrbit::Vec{193.,55.,68.} : PosadkaOrbit::Vec{204.,61.,65.};
        O.Mesh=Asset(Id,Headlamps[0].Panel,N);
    }
}
}
