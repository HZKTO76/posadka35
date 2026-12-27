// Сменные узлы у общей основы mod_hood_6. Уровни хранятся в PERF, как у физики.
#pragma once

#include "PosadkaPerformance.h"

namespace PosadkaPerf
{
struct EngineParts
{
    static constexpr int Air=0, Boost=1, Count=2;
    std::array<int,Count> Level{-1,-1};
    bool Visible=false;
    bool operator==(const EngineParts&) const = default;

    static std::string Model(int Mount,int Stage)
    {
        return (Mount==Air ? "mod_air_" : "mod_boost_")+std::to_string(Stage);
    }

    static EngineParts Resolve(const PosadkaStyle::Catalog& C,const Editor& E,const Bonnet& Hood)
    {
        // При снятом капоте отсек виден и вне гаража. При закрытии панели
        // удерживаем детали до конца анимации, в других вкладках только скрываем.
        const bool Bare=C.Visible().at("hood")==6;
        if (!Bare && !E.Active && Hood.Progress<=0.) return {};
        const auto& B=E.Visible(C);
        return {{B.Level[0],B.Level[4]},Bare || Hood.Progress>0.};
    }
};
}
