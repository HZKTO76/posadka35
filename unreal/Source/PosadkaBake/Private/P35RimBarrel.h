// Наружная стенка барабана, которую раньше целиком закрывала шина.
// Только для двух открытых колец известного профиля, без заделки окон диска.
#pragma once

#include "P35WheelTrim.h"
#include <array>

namespace PosadkaBake::RimBarrel
{
// Вызывается после разделения резины и металла, до передачи сетки в UE.
// Неизвестный, неполный или уже замкнутый профиль сохраняет исходную секцию.
inline bool Close(std::string_view Name,bool SplitStock,const FSection& S,FRefinedSection& Out)
{
    const bool Custom=Name.starts_with("mod_rims_") && (S.Material==14 || S.Material==15 || S.Material==46);
    const bool Factory=(Name.starts_with("stock_steel_rim") || Name.starts_with("stock_alloy_rim")) && S.Material==15;
    const bool Whole=SplitStock && Name.find("_wheel_")!=Name.npos && S.Material==1;
    if (!Custom && !Factory && !Whole) return false;
    const int Side=Name.ends_with('r') ? 1 : Name.ends_with('l') ? -1 : 0;
    if (!Side || !S.NumVertices || S.NumIndices%3) return false;

    double Lip=0.;
    for (unsigned I=0;I<S.NumVertices;++I) Lip=std::max(Lip,FactoryRim::Radius(S.Vertex(I)));
    Lip=std::round(Lip*10.)*.1;
    if (Lip<19. || Lip>24.) return false;
    const int Count=Custom ? 64 : 48;
    const double Pitch=WheelTrim::Builder::Circle/Count;
    const double Rear=Custom ? -9. : Factory ? -7.68 : -7.7;
    const double Front=Custom ? 8.6 : 7.525;
    const double RearRadius=Factory ? Lip : Lip-.2;
    // На P35M углы одного стыка могут принадлежать разным вершинам.
    // Ищем ровно одно граничное ребро на сектор и проверяем его обход.
    std::array<std::array<unsigned,64>,2> Edge{};
    for (unsigned I=0;I<S.NumIndices;I+=3)
    for (unsigned J=0;J<3;++J)
    {
        const unsigned A=S.IndexAt(I+J),B=S.IndexAt(I+(J+1)%3);
        const auto P=S.Vertex(A),Q=S.Vertex(B);
        const int End=P.Position[1]*Side>0.;
        const double H=End ? Front : Rear,R=End ? Lip : RearRadius;
        if (std::abs(P.Position[1]*Side-H)>.001 || std::abs(Q.Position[1]*Side-H)>.001 ||
            std::abs(FactoryRim::Radius(P)-R)>.001 || std::abs(FactoryRim::Radius(Q)-R)>.001) continue;
        const int K=int(std::lround(std::atan2(P.Position[2],Side*P.Position[0])/Pitch));
        const auto Match=[&](const FVertex& V,int Step)
        {
            return std::abs(V.Position[0]-Side*R*std::cos(Step*Pitch))<.001 &&
                   std::abs(V.Position[2]-R*std::sin(Step*Pitch))<.001;
        };
        auto& Slot=Edge[End][(K+Count)%Count];
        if (Slot || !Match(P,K) || !Match(Q,K+(End ? 1 : -1))) return false;
        Slot=A+1;
    }
    for (const auto& Ring:Edge)
        for (int I=0;I<Count;++I) if (!Ring[I]) return false;

    Out.Vertices.resize(S.NumVertices);
    Out.Indices.resize(S.NumIndices);
    std::memcpy(Out.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Out.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
    WheelTrim::Builder Barrel{Out,Side};
    constexpr WheelTrim::Finish Inside{0x707070,.46f,.61f};
    // WPO не меняет радиус ниже 5,4 см и достигает полной глубины на 7,2 см.
    // Раздельные опоры не позволяют вмятине утянуть заднюю полку.
    double R=RearRadius,H=Rear;
    auto Band=[&](double Radius,double Height)
    {
        WheelTrim::RimHub::Ring(Barrel,R,H,Radius,Height,Count,Inside);
        R=Radius;
        H=Height;
    };
    if (Factory) Band(Lip-.2,-6.88);
    for (double Y:{5.4,6.3,7.2}) Band(Lip-.2,Y);
    if (Custom) Band(Lip-.2,8.2);
    Band(Lip,Front);
    // Сохранить координаты сварного стыка бит в бит после Resize.
    for (int I=0;I<Count;++I)
    for (int End=0;End<2;++End)
    {
        const auto V=S.Vertex(Edge[End][I]-1);
        const auto Start=End ? Out.Vertices.size()-2*Count+1 : S.NumVertices;
        auto& To=Out.Vertices[Start+2*I];
        std::memcpy(To.Position,V.Position,sizeof(V.Position));
    }
    return true;
}
}
