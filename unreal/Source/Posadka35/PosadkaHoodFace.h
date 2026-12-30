// Проверка меняющейся по ширине грани в системе координат кузова, метры.
#pragma once
#include "PosadkaSoft.h"
#include <array>
#include <functional>

namespace PosadkaPanels
{
// Действует только на время одного Crash. Проекция идёт на исходную
// плоскость удара, до ограничения центра площадки габаритами кузова.
struct HoodFace
{
    using Vec=PosadkaSoft::Vec;
    Vec At,Normal;
    std::function<bool(Vec,double)> Covered;
};

class HoodFootprint
{
    using Vec=PosadkaSoft::Vec;
    struct Site { Vec At; double Depth; };
    // Не отправляем в мир по лучу на каждую из тысяч вершин.
    std::array<Site,24> Sites;
    int Count=0;
public:
    void Consider(const HoodFace& Face,Vec V)
    {
        const double Depth=(Face.At-V).Dot(Face.Normal);
        // Зона вблизи грани. Округление SampleSkin до целых мм.
        if (Depth<-.001 || Depth>.07) return;
        const Vec P=V+Face.Normal*Depth;
        int Shallow=0;
        for (int I=0;I<Count;++I)
        {
            if ((Sites[I].At-P).Squared()<.025*.025)
            {
                if (Depth>Sites[I].Depth) Sites[I]={P,Depth};
                return;
            }
            if (Sites[I].Depth<Sites[Shallow].Depth) Shallow=I;
        }
        if (Count<int(Sites.size())) Sites[Count++]={P,Depth};
        else if (Depth>Sites[Shallow].Depth) Sites[Shallow]={P,Depth};
    }
    bool Find(const HoodFace& Face,Vec& Point) const
    {
        double Best=-1.;
        for (int I=0;I<Count;++I)
        {
            const auto& S=Sites[I];
            if (S.Depth>Best && Face.Covered(S.At,S.Depth))
            {
                Best=S.Depth;
                Point=S.At;
            }
        }
        return Best>=0.;
    }
};
}
