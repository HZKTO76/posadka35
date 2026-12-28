// Выемки в настиле багажника ВАЗ-2108 «Наташа» и 21106 ДПС.
// Обшивка и наружные панели имеют другие материалы.
#pragma once
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaStrut.h"

namespace PosadkaBake::RearClearance
{
inline bool BootLiner(const FVertex& V)
{
    return V.Color[0]==7 && V.Color[1]==6 && V.Color[2]==6 &&
        std::abs(V.UV[0]+12.93f)<.001f && std::abs(V.UV[1]+12.f)<.001f &&
        V.Position[0]<-105.f && V.Position[2]>46.f && V.Position[2]<53.f;
}

inline bool Fit(int Id,int Panel,const std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel!=0 || (Id!=8 && Id!=19)) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Hub=PosadkaDamage::StockHub(Id,3);
    for (std::size_t K=0;K<Parts.size();++K)
    {
        if (Parts[K].Material!=1) continue;
        auto& S=Storage[K];
        double Width=0.,AtAxle=0.;
        for (const auto& V:S.Vertices) if (BootLiner(V))
        {
            const double Y=std::abs(double(V.Position[1]));
            Width=std::max(Width,Y);
            if (std::abs(V.Position[0]-Hub.X)<=31.) AtAxle=std::max(AtAxle,Y);
        }
        // Штатный настил доходит до оси с отступом 50 мм.
        // Повторно не меняем уже обработанный край.
        if (AtAxle<Hub.Y-6.) continue;
        if (Width>Hub.Y-3.) return false;
        for (std::size_t I=0;I<S.Indices.size();I+=3)
        {
            const bool OnFloor=BootLiner(S.Vertices[S.Indices[I]]);
            for (int J=1;J<3;++J)
                if (BootLiner(S.Vertices[S.Indices[I+J]])!=OnFloor) return false;
        }
        // 89,25 мм полуширины шины, запас на крен кузова и зазор.
        const auto Form=[&](Vintage::V3 P)
        {
            const double D=std::clamp((std::abs(P.X-Hub.X)-31.)/17.,0.,1.);
            const double F=std::max(0.,std::abs(P.Y)-42.)/(Width-42.);
            P.Y-=std::copysign((Width-Hub.Y+11.5)*F*(1.-D*D*(3.-2.*D)),P.Y);
            return P;
        };
        for (auto& V:S.Vertices)
            if (BootLiner(V) && std::abs(V.Position[1])>42.f && std::abs(V.Position[0]-Hub.X)<48. &&
                !Vintage::Transform(V,Form)) return false;
    }
    return true;
}
}
