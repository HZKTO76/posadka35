// Молодёжная, D1. См. трассу и источник данных в PosadkaNorthRoad.h.
#pragma once
#include "PosadkaNorthRoad.h"
#include <algorithm>

namespace PosadkaNorthRoad
{
// При загрузке detail_96 пропускаем корни внутри нового полотна с
// обочинами. Не срезаем кроны соседних елей и не меняем flora.bin.
// Вход в сантиметрах мира, до вычитания центра потоковой плитки.
inline bool PlantOnRoad(double Xcm,double Ycm)
{
    if (Xcm < -160100. || Xcm > -157300. || Ycm < -125500. || Ycm > -119100.) return false;
    constexpr double HalfWidth=3.95;
    // Шаг 0,525 м, стрела на самом крутом участке меньше 4,4 мм.
    static const auto Line=[]()
    {
        std::array<XY,129> Points;
        for (std::size_t I=0;I<Points.size();++I)
        {
            const auto P=Road.At(Road.Length*I/(Points.size()-1));
            Points[I]={P.X,P.Y};
        }
        return Points;
    }();
    const XY Root{Xcm*.01,Ycm*.01};
    for (std::size_t I=1;I<Line.size();++I)
    {
        const XY D=Line[I]-Line[I-1], V=Root-Line[I-1];
        const double T=std::clamp((V.X*D.X+V.Y*D.Y)/(D.X*D.X+D.Y*D.Y),0.,1.);
        const XY Gap=V-D*T;
        if (Gap.X*Gap.X+Gap.Y*Gap.Y<=HalfWidth*HalfWidth) return true;
    }
    return false;
}
}
