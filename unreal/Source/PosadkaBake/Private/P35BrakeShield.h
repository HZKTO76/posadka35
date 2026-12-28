// Боковые вырезы нижнего щитка моторного отсека. Размеры в сантиметрах UE.
#pragma once
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaStrut.h"

namespace PosadkaBake::BrakeShield
{
// В исходных панелях 4 горизонтальный лист и вертикальная перегородка
// имеют один цвет и отделку. Различаем их по нормали и высоте листа.
inline bool Sheet(const FVertex& V)
{
    return V.Color[0]==2 && V.Color[1]==2 && V.Color[2]==2 && V.Normal[2]>.95f &&
        std::abs(V.UV[0]+12.91f)<.001f && std::abs(V.UV[1]+12.f)<.001f &&
        V.Position[2]>26.f && V.Position[2]<32.f;
}

inline bool Fit(int Id,int Panel,const std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=4 || !(PosadkaLineup::ClassicStyle(Id) || Id==6 || Id==8 || Id==19)) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Hub=PosadkaDamage::StockHub(Id,1);
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material!=1) continue;
        auto& S=Storage[K];
        double Width=0.,AtAxle=0.;
        for (const auto& V:S.Vertices) if (Sheet(V))
        {
            const double Y=std::abs(double(V.Position[1]));
            Width=std::max(Width,Y);
            if (std::abs(V.Position[0]-Hub.X)<=31.) AtAxle=std::max(AtAxle,Y);
        }
        // Только старый лист до оси колеса. Уже суженный щиток пропускаем.
        if (AtAxle<Hub.Y-2.) continue;
        if (Width>Hub.Y+2.) return false;
        for (std::size_t I=0;I<S.Indices.size();I+=3)
        {
            const bool OnSheet=Sheet(S.Vertices[S.Indices[I]]);
            for (int J=1;J<3;++J)
                if (Sheet(S.Vertices[S.Indices[I+J]])!=OnSheet) return false;
        }
        // Для руления до 52° проверяем огибающую колеса вместе
        // с закраиной. Вне колеса плавно возвращаем исходный край.
        const double Limit=Hub.Y-27.;
        const auto Form=[&](Vintage::V3 P)
        {
            const double D=std::clamp((std::abs(P.X-Hub.X)-31.)/17.,0.,1.);
            const double T=D*D*(3.-2.*D);
            const double F=std::max(0.,std::abs(P.Y)-15.)/(Width-15.);
            P.Y-=std::copysign((Width-Limit)*F*(1.-T),P.Y);
            return P;
        };
        for (auto& V:S.Vertices)
            if (Sheet(V) && std::abs(V.Position[1])>15.f && std::abs(V.Position[0]-Hub.X)<48. &&
                !Vintage::Transform(V,Form)) return false;
    }
    return true;
}
}
