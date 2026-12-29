// Вертикальное сечение бокового контакта в координатах кузова (м).
#pragma once
#include <algorithm>
#include <cmath>

namespace PosadkaImpact
{
struct HeightBand
{
    double Centre=0.,Half=0.; // ноль сохраняет режим высокой стены
};

// Covered принимает высоту в кузове и проверяет именно грань первого удара.
// Ищем первый разрыв с каждой стороны, а не весь габарит объекта.
template<class Query>
HeightBand Measure(double HitZ,double Bottom,double Top,const Query& Covered)
{
    if (!(Bottom>=0. && Top>Bottom && Top<=3. && HitZ>=Bottom-.01 && HitZ<=Top+.01)) return {};
    double Start=std::clamp(HitZ,Bottom,Top);
    if (!Covered(Start))
    {
        // Sweep может вернуть саму кромку, где луч уже проходит мимо.
        if (Start+.01<=Top && Covered(Start+.01)) Start+=.01;
        else if (Start-.01>=Bottom && Covered(Start-.01)) Start-=.01;
        else return {};
    }
    const auto Edge=[&](double Limit)
    {
        double Inside=Start;
        while (Inside!=Limit)
        {
            double Outside=Limit>Inside ? std::min(Limit,Inside+.10) : std::max(Limit,Inside-.10);
            if (Covered(Outside)) { Inside=Outside; continue; }
            for (int I=0;I<6;++I)
            {
                const double Mid=.5*(Inside+Outside);
                if (Covered(Mid)) Inside=Mid;
                else Outside=Mid;
            }
            return .5*(Inside+Outside);
        }
        return Limit;
    };
    const double Low=Edge(Bottom),High=Edge(Top);
    if (Low==Bottom && High==Top) return {};
    return {.5*(High+Low),std::max(.005,.5*(High-Low))};
}
}
