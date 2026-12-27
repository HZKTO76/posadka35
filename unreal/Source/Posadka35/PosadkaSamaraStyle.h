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
    const double Rear=Id==13 ? -2.13 : -1.93;
    const Category Groups[]={
        {"Передний бампер",{-.48,.077,3.72,{0,.51,1.01},.8},{206.,36.,38.},{
            "Штатный чёрный бампер с узким нижним воздухозаборником.",
            "Юбка под цвет кузова, круглые противотуманные фары и тонкая нижняя губа.",
            "Трапециевидный воздухозаборник с сеткой, боковые каналы и выступающий сплиттер."}},
        {"Задний бампер",{-2.67,.083,3.72,{0,.48,Rear+1.01},.8},{Rear*100.,39.,41.},{
            "Высокий чёрный бампер. Труба глушителя остаётся под нижней кромкой.",
            "Гладкая юбка в цвет кузова, тонкая тёмная кромка и вырез под выпуск.",
            "Утопленная вставка с рёбрами диффузора и два узких красных катафота."}},
        {"Решётка радиатора",{-.28,.103,2.06,{0,.74,1.47},.72},{201.,0.,69.},{
            "Штатная решётка с эмблемой между прямоугольными фарами.",
            "Узкие горизонтальные ламели с полированной окантовкой.",
            "Чёрная сквозная сетка с красным акцентом."}},
        {"Комплекты «Самары»",{-.82,.14,Id==13 ? 6.85 : 6.36,{0,.73,.06},.94},{198.,45.,77.},{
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
            O.Brand=N==2 ? "СПРИНТ" : N==1 ? "ЛИНИЯ" : "САМАРА";
            O.Description=Groups[I].Description[N];
            O.Pose=Groups[I].Camera;
            O.Pin=Groups[I].Anchor;
            if (Kit) Install(O.Kit,{N,N,N});
            else O.Mesh=Asset(Id,Parts[I].Panel,N);
        }
    }
}
}
