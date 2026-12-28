// Обратная сторона центральной части штатного диска. Вращается с колесом.
// Добавляется только к металлической секции после разметки крепежа.
#pragma once
#include "P35BrakeCasting.h"
#include <cstring>

namespace PosadkaBake::WheelCarrier
{
inline bool Fit(std::string_view Name,bool Whole,const FSection& S,FRefinedSection& Out)
{
    if (S.Material!=1 || !S.NumVertices || !S.NumIndices || S.NumIndices%3) return false;
    const bool Steel=Name.starts_with(Whole ? "klassik_wheel_" : "stock_steel_rim");
    const bool Alloy=Whole ? Name.starts_with("klin_wheel_") || Name.starts_with("dps_wheel_") ||
        Name.starts_with("torp_wheel_") || Name.starts_with("partner_wheel_") ||
        Name.starts_with("granit_wheel_") : Name.starts_with("stock_alloy_rim");
    const bool Trail=!Whole && Name.starts_with("stock_niva_rim");
    if (!Steel && !Alloy && !Trail && (Whole || (!Name.starts_with("stock_m150_rim") &&
        !Name.starts_with("stock_tico_rim") && !Name.starts_with("stock_lanos_rim") &&
        !Name.starts_with("stock_samara_rim") && !Name.starts_with("stock_vaz2112_rim")))) return false;
    const int Side=Name.ends_with('r') ? 1 : Name.ends_with('l') ? -1 : 0;
    if (!Side) return false;

    // Опознаём реальный торец крышки или втулки. Для уже дополненного
    // диска повторно полку не строим.
    const bool Cap=Steel || Alloy;
    const double End=Cap ? (Steel ? 3.312 : 1.155) : (Trail ? .02 : .09);
    double Bore=0.;
    for (unsigned I=0;I<S.NumVertices;++I)
    {
        const auto V=S.Vertex(I);
        const double R=FactoryRim::Radius(V),Y=Side*V.Position[1];
        if (std::abs(R-5.06)<.001 && std::abs(Y+1.195)<.001) return false;
        if (std::abs(Y-End)<.002 && (Cap ? std::abs(R-3.4)<.002 : R<4.1))
            Bore=std::max(Bore,R);
    }
    if (Bore<2.8 || Bore>4.05) return false;
    Out.Vertices.resize(S.NumVertices);
    Out.Indices.resize(S.NumIndices);
    std::memcpy(Out.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Out.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));

    // Технологический зазор 0,05 мм до плоскости Y=-12 мм. За фаской
    // цилиндрический пояс входит в тыльную часть тарелки под болтами.
    using namespace BrakeCasting;
    if (Cap)
    {
        const double Neck=Steel ? 2.158 : .710,Shoulder=Steel ? .939 : .842;
        const Ring P[]={
            {0.,-.92,Bell},{2.45,-.92,Bell},{2.76,-1.195,Cast},{5.06,-1.195,Burnish},
            {5.28,-.98,Cast},{5.28,Shoulder-.18,Bell},{Steel ? 5.083 : 4.833,Shoulder-.014,Cast},
            {3.517,Steel ? 1.580 : .749,Bell},{2.20,Neck-.014,Cast},
            {2.16,Neck-.006,Burnish},{2.06,Neck+.11,Bell},
            {2.06,End-.12,Bell},{3.38,End-.005,Cast},{0.,End-.005,Bell}};
        Turn(Out,P,48);
    }
    else
    {
        const double Face=Trail ? 3.41 : 2.47;
        const Ring P[]={
            {Bore,End,Bell},{Bore,-1.05,Bell},{Bore+.13,-1.195,Cast},{5.06,-1.195,Burnish},
            {5.28,-.98,Cast},{5.28,-.46,Bell},{5.16,-.36,Cast},{5.16,Face-.18,Bell},
            {5.30,Face-.005,Cast},{Bore+.02,Face-.005,Bell},{Bore+.02,End,Cast},{Bore,End,Cast}};
        Turn(Out,P,48);
    }
    if (Side<0)
        for (auto I=S.NumVertices;I<Out.Vertices.size();++I)
            for (int Axis:{0,1})
            {
                Out.Vertices[I].Position[Axis]*=-1.f;
                Out.Vertices[I].Normal[Axis]*=-1.f;
            }
    return true;
}
}
