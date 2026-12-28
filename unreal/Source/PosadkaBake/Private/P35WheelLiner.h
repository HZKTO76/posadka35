// Профиль внутреннего подкрылка и стенок багажника 2108 «Наташа» и 21106 ДПС.
// Локальные координаты панели в сантиметрах UE. После RearClearance.
#pragma once
#include "P35Vintage.h"
#include "../../Posadka35/PosadkaStrut.h"

namespace PosadkaBake::WheelLiner
{
enum class Piece { Other,Arch,Side,Bulkhead };

inline Piece Classify(const FVertex& V)
{
    const auto Coat=[&](int R,int G,int B,float U,float T)
    {
        return V.Color[0]==R && V.Color[1]==G && V.Color[2]==B &&
            std::abs(V.UV[0]-U)<.001f && std::abs(V.UV[1]-T)<.001f;
    };
    if (V.Position[0]>-70.f) return Piece::Other;
    if (Coat(2,2,2,-12.92f,-12.f)) return Piece::Arch;
    if (Coat(7,6,6,-12.94f,-12.01f)) return Piece::Side;
    if (Coat(9,10,11,-12.87f,-12.f)) return Piece::Bulkhead;
    return Piece::Other;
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
        // Обе стенки и свод размечены в одной секции. Уже утопленную
        // относительно оси кромку оставляем в покое при повторной сборке.
        double Edge=0.;
        for (const auto& V:S.Vertices)
            if (Classify(V)==Piece::Side && V.Position[2]<64.f && std::abs(V.Position[0]-Hub.X)<30.)
                Edge=std::max(Edge,std::abs(double(V.Position[1])));
        if (Edge<Hub.Y-7.) continue;
        if (Edge>Hub.Y-3.) return false;
        for (std::size_t I=0;I<S.Indices.size();I+=3)
        {
            const auto Kind=Classify(S.Vertices[S.Indices[I]]);
            for (int J=1;J<3;++J) if (Kind!=Classify(S.Vertices[S.Indices[I+J]])) return false;
        }
        for (auto& V:S.Vertices)
        {
            const auto Kind=Classify(V);
            if (Kind==Piece::Other) continue;
            const auto Form=[&](Vintage::V3 P)
            {
                const double Y=std::abs(P.Y);
                if (Kind==Piece::Arch)
                {
                    // Оставляем обе границы на исходном месте. Выход к
                    // внешней кромке шире в верхней части выштамповки.
                    const double Z=P.Z-Hub.Z,W=Y-Hub.Y;
                    const double Lip=8.2+(Id==8 ? 1.15 : 1.6)*Coachwork::Step(10.,27.,Z);
                    const double F=Coachwork::Step(8.,31.,Z)*Coachwork::Step(-16.,-10.5,W)*
                        (1.-Coachwork::Step(6.45,Lip,W));
                    P.Z+=F*(Id==8 ? 3.55 : 6.1);
                }
                else
                {
                    // Обе сопряжённые стенки проходят за наружным краем
                    // настила. Высота полки и середина перегородки прежние.
                    const double F=Coachwork::Step(39.,58.,Y)*(1.-Coachwork::Step(68.,84.,P.Z))*
                        (1.-Coachwork::Step(31.,48.,std::abs(P.X-Hub.X)));
                    P.Y-=std::copysign(7.6*F,P.Y);
                }
                return P;
            };
            const auto P=Vintage::Point(V),Q=Form(P);
            if ((P.Z!=Q.Z || P.Y!=Q.Y) && !Vintage::Transform(V,Form)) return false;
        }
    }
    return true;
}
}
