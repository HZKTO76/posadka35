// Одинаковые грани на клиенте и при контрольном экспорте. Фаски на
// обеих плоскостях, излом вдоль короткой стороны, изгиб пружинной скобы.
#pragma once
#include "PosadkaClips.h"

namespace PosadkaPanels
{
template<class Triangle>
inline void ClipMesh(const Clip& P,Triangle&& Face)
{
    const Vec Up=Cross(P.Along,P.Across);
    const auto Surface=[&](double U,double V,double H)
    {
        const double Bend=P.Steel ? .11*U*U : .018*U*U;
        return P.Position+P.Along*(P.Length*.5*U)+P.Across*(P.Width*.5*V)+
            Up*(P.Thickness*.5*H+P.Length*Bend);
    };
    const double BreakLine=.07*(1+P.Pin);
    Vec Last[8]{};
    // Две плоскости, срез шириной порядка 0,5 мм и стенка.
    for (int I=0;I<=5;++I)
    {
        const double U=-1.+.4*I;
        const double EndCut=I==5 ? BreakLine : 0.;
        const double V=I==0 ? .74 : 1.-.16*(I%3==2);
        const double T=std::min(.16,.001/P.Width);
        const Vec Here[]={
            Surface(U-EndCut,-V+T,1.),Surface(U,V-T,1.),
            Surface(U,V,.52),Surface(U,V,-.52),
            Surface(U,V-T,-1.),Surface(U-EndCut,-V+T,-1.),
            Surface(U-EndCut,-V,-.52),Surface(U-EndCut,-V,.52)};
        if (I)
            for (int J=0;J<8;++J)
            {
                const int Next=(J+1)%8;
                Face(Last[J],Here[J],Here[Next],J);
                Face(Last[J],Here[Next],Last[Next],J);
            }
        if (I==0 || I==5)
            for (int J=1;J<7;++J)
                Face(Here[0],Here[I ? J+1 : J],Here[I ? J : J+1],8);
        for (int J=0;J<8;++J) Last[J]=Here[J];
    }
}
}
