#pragma once
#include "PosadkaSamaraParts.h"
#include "PosadkaStyle.h"

namespace PosadkaSamara
{
inline void Install(PosadkaStyle::Build& Build,const Setup& Values)
{
    for (std::size_t I=0;I<Parts.size();++I) Build[Parts[I].Id]=Values[I];
}

inline std::string InstalledAsset(int Id,int Panel,const PosadkaStyle::Build& Assembly)
{
    const auto* P=ForPanel(Panel);
    return P ? Asset(Id,Panel,Assembly.at(P->Id)) : std::string{};
}

inline void Populate(PosadkaStyle::Catalog& Menu,const Setup& Values,int Id)
{
    struct Category
    {
        const char* Name;
        PosadkaOrbit::View Camera;
        PosadkaOrbit::Vec Anchor;
        const char* Description[3];
    };
    const bool Ten=PosadkaLineup::TenFamily(Id);
    const bool Twelve=Id==PosadkaLineup::Twelve;
    const bool Torp=PosadkaLineup::Samara2(Id);
    const double Rear=Twelve ? -2.035 : Ten ? -2.13 : Id==PosadkaLineup::Fifteen ? -2.18 : Id==13 ? -2.13 : Torp ? -1.972 : -1.93;
    const Category Groups[]={
        {"Передний бампер",{-.48,.077,3.72,{0,Torp ? .44 : .51,Torp ? 1.13 : 1.01},.8},{Ten ? 209. : Torp ? 212. : 206.,36.,Torp ? 32. : 38.},{
            Ten ? "Узкая нижняя юбка и прямоугольные противотуманные фары с рифлёным стеклом." :
            Torp ? "Широкий серый пояс и сдвоенный воздухозаборник." :
                "Штатный чёрный бампер с узким нижним воздухозаборником.",
            Ten ? "Юбка в цвет кузова, прямоугольные фары и широкий нижний проём." :
            "Юбка под цвет кузова, круглые противотуманные фары и тонкая нижняя губа.",
            Ten ? "Круглые противотуманные фары, ромбическая сетка и чёрный сплиттер." :
            "Трапециевидный воздухозаборник с сеткой, боковые каналы и выступающий сплиттер."}},
        {"Задний бампер",{-2.67,.083,3.72,{0,.48,Rear+1.01},.8},{Rear*100.,39.,41.},{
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
        {Twelve ? "Комплекты «Двенашки»" : Ten ? "Комплекты «Десятки»" : "Комплекты «Самары»",{-.82,.14,Ten || Id==PosadkaLineup::Fifteen ? 7.03 : Id==13 ? 6.85 : Torp ? 6.72 : 6.36,{0,.73,.06},.94},{Torp ? 205. : 198.,45.,Torp ? 73. : 77.},{
            "Вернуть оба бампера и решётку. Окраска, оклейка и колёса сохранятся.",
            "Дорожный обвес с противотуманными фарами и юбками в цвет кузова.",
            "Спортивный обвес с сеткой, передним сплиттером и задним диффузором."}}
    };
    static_assert(std::size(Groups)==Parts.size()+1);
    Install(Menu.Installed,Values);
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
            O.Brand=N==2 ? "СПРИНТ" : N==1 ? "ЛИНИЯ" : Twelve ? "2112" : Ten ? "2110" : "САМАРА";
            O.Description=Groups[I].Description[N];
            O.Pose=Groups[I].Camera;
            O.Pin=Groups[I].Anchor;
            if (Kit) Install(O.Kit,{N,N,N});
            else O.Mesh=Asset(Id,Parts[I].Panel,N);
        }
    }
}
}
