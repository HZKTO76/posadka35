// Детали штатных колёс. Сборка один раз при запекании, компоненты
// тормозов остаются на неподвижной ступице. Сантиметры, +Y наружу справа.
#pragma once
#include "P35Refine.h"
#include "../../Posadka35/PosadkaWheelMount.h"
#include "P35Sidewall.h"
#include "P35FactoryRim.h"
#include "P35CastSpokes.h"
#include "P35RoadTyre.h"
#include <string_view>

namespace PosadkaBake::WheelTrim
{
struct Finish
{
    unsigned RGB; // Линейный цвет материала M_Surface.
    float Rough,Metal;
};
inline constexpr Finish Alloy{0x949692,.28f,.84f}, Edge{0xc0c2c3,.18f,.92f},
    Dark{0x08090a,.41f,.48f}, Steel{0x525759,.33f,.88f}, Red{0x770505,.24f,.14f},
    Rubber{0x050506,.64f,.04f};

struct Builder
{
    FRefinedSection& Mesh;
    int Side;
    double X=0,Z=0;
    using Index=std::uint32_t;
    static constexpr double Circle=6.283185307179586;

    Index Point(double U,double H,double V,double NX,double NY,double NZ,Finish M)
    {
        Mesh.Vertices.push_back({{float(Side*(X+U)),float(Side*H),float(Z+V)},
            {float(Side*NX),float(Side*NY),float(NZ)}, {-12.f-M.Rough,-12.f-M.Metal},
            {std::uint8_t(M.RGB>>16),std::uint8_t(M.RGB>>8),std::uint8_t(M.RGB),255}});
        return Index(Mesh.Vertices.size()-1);
    }

    // Профиль вращения от наружной кромки к центру. На плоскостях
    // шестигранника общая нормаль в пределах одной грани.
    void Band(double R0,double H0,double R1,double H1,int N,Finish M)
    {
        const double Length=std::hypot(R0-R1,H1-H0);
        const double Radial=(H1-H0)/Length, Axial=(R0-R1)/Length;
        for (int I=0;I<N;++I)
        {
            auto V=[&](int K,double R,double H)
            {
                const double A=Circle*(K%N)/N, B=N<=8 ? Circle*(I+.5)/N : A;
                return Point(R*std::cos(A),H,R*std::sin(A),Radial*std::cos(B),Axial,Radial*std::sin(B),M);
            };
            const auto A=V(I,R0,H0),B=V(I+1,R0,H0),C=V(I,R1,H1);
            Mesh.Indices.insert(Mesh.Indices.end(),{A,B,C});
            if (R1>0) Mesh.Indices.insert(Mesh.Indices.end(),{C,B,V(I+1,R1,H1)});
        }
    }

    void Cap(double H)
    {
        Band(3.43,H-.20,3.43,H+.05,40,Dark);
        Band(3.43,H+.05,3.17,H+.18,40,Alloy);
        Band(3.17,H+.18,2.92,H+.18,40,Edge);
        Band(2.92,H+.18,2.73,H+.10,40,Steel);
        Band(2.73,H+.10,2.51,H+.10,40,Dark);
        Band(2.51,H+.10,2.37,H+.19,40,Edge);
        Band(2.37,H+.19,2.18,H+.22,40,Red);
        Band(2.18,H+.22,0,H+.22,40,Red);
        // Вставка «Т» поверх эмали под прозрачным лаком.
        auto Strip=[&](double W,double V,double Top)
        {
            auto P=[&](double U,double Z0){return Point(U,H+.255,Z0,0,1,0,Edge);};
            const auto A=P(-W,V),B=P(W,V),C=P(W,Top),D=P(-W,Top);
            Mesh.Indices.insert(Mesh.Indices.end(),{A,B,C,A,C,D});
        };
        Strip(1.52,.82,1.36);
        Strip(.32,-1.64,.82);
    }

    // Хромированный колпак ранней 2106 накрывает четыре болта. Отдельный
    // металлический профиль не меняет цвет вместе с краской штамповки.
    void ClassicCover()
    {
        constexpr Finish Chrome{0xbec3c7,.145f,.98f},Satin{0x888e94,.24f,.92f};
        constexpr int N=64;
        Band(10.24,.08,10.44,3.76,N,Steel);
        Band(10.44,3.76,10.82,4.65,N,Satin);
        Band(10.82,4.65,10.82,4.92,N,Chrome);
        Band(10.82,4.92,10.64,5.10,N,Edge);
        Band(10.64,5.10,10.31,5.10,N,Chrome);
        Band(10.31,5.10,10.14,4.94,N,Steel);
        Band(10.14,4.94,9.91,4.94,N,Dark);
        Band(9.91,4.94,9.56,5.15,N,Chrome);
        Band(9.56,5.15,9.22,5.55,N,Chrome);
        Band(9.22,5.55,8.67,5.96,N,Chrome);
        Band(8.67,5.96,7.54,6.34,N,Chrome);
        Band(7.54,6.34,5.93,6.61,N,Chrome);
        Band(5.93,6.61,4.25,6.82,N,Chrome);
        Band(4.25,6.82,2.45,6.94,N,Chrome);
        Band(2.45,6.94,0,6.99,N,Chrome);
    }

    void Nuts(double H)
    {
        for (int I=0; I<4; ++I)
        {
            const double A=Circle*I/4-.4;
            X=4.9*std::cos(A);
            Z=4.9*std::sin(A);
            Band(1.21,H-1.94,1.21,H-1.49,16,Dark);
            Band(1.21,H-1.49,1.09,H-1.38,16,Steel);
            Band(1.09,H-1.38,.82,H-1.38,16,Alloy);
            Band(.99,H-1.39,.99,H+.12,6,Steel);
            Band(.99,H+.12,.82,H+.24,6,Edge);
            Band(.82,H+.24,.42,H+.24,6,Alloy);
            Band(.42,H+.24,.37,H+.15,6,Steel);
            Band(.37,H+.15,0,H+.15,6,Dark);
        }
    }

    void Valve(double Radius)
    {
        X=Radius*std::cos(2.);
        Z=Radius*std::sin(2.);
        Band(.56,5.38,.55,6.12,16,Rubber);
        Band(.55,6.12,.36,6.25,16,Dark);
        Band(.36,6.25,.33,7.53,16,Rubber);
        Band(.33,7.53,.32,7.86,16,Alloy);
        Band(.39,7.86,.39,8.43,12,Dark);
        Band(.39,8.43,.31,8.50,12,Rubber);
        Band(.31,8.50,0,8.50,12,Dark);
    }
};

#include "P35RimHub.inl"

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,FRefinedSection& Out,std::string_view Size={})
{
    if (Name.starts_with("mod_rims_")) return RimHub::Prepare(Name,Sections,Out);
    if (Name.starts_with("mod_tyre_")) return FactoryRim::SeatTyre(Sections,Out);
    const auto I=Name.find("_wheel_");
    if (I==Name.npos) return true;
    const auto Car=Name.substr(0,I),Corner=Name.substr(I+7);
    const bool Stamped=Car=="klassik";
    if (!Stamped && Car!="klin" && Car!="torp" && Car!="partner" && Car!="granit" && Car!="dps") return true;
    if (Corner!="fl" && Corner!="fr" && Corner!="rl" && Corner!="rr") return true;
    // Иной профиль или импортированная модель сохраняют собственное колесо.
    if (Sections.size()!=1 || Sections[0].Material!=1) return true;
    const auto S=Sections[0];
    if (S.NumVertices!=(Stamped ? 20472u : 16872u) || S.NumIndices!=S.NumVertices) return true;
    const int Side=Corner[1]=='r' ? 1 : -1;
    double Face=0,Hex=0;
    unsigned Nuts=0;
    for (unsigned K=0; K<S.NumVertices; ++K)
    {
        const auto V=S.Vertex(K);
        const double R=std::hypot(V.Position[0],V.Position[2]),H=V.Position[1]*Side;
        if (R<3.41) Face=std::max(Face,H);
        if (V.Color[0]==115 && R>3.90 && R<5.9)
        {
            ++Nuts;
            Hex=std::max(Hex,H);
            const double Angle=std::atan2(V.Position[2],Side*V.Position[0])+.4;
            if (std::abs(std::remainder(Angle,Builder::Circle/4))>.21) return true;
        }
    }
    if (Nuts!=288 || std::abs(Face-Hex-.6)>.01 || std::abs(Hex-(Stamped ? 5.51 : 3.36))>.01) return true;
    Out.Vertices.resize(S.NumVertices);
    Out.Indices.resize(S.NumIndices);
    std::memcpy(Out.Vertices.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Out.Indices.data(),S.Indices,S.NumIndices*sizeof(std::uint32_t));
    // Литые спицы покрыты матовым лаком. Полированная фаска остаётся ярче.
    if (!Stamped) for (auto& V:Out.Vertices)
        if (V.Color[0]==96 || V.Color[0]==128)
        {
            V.UV[0]=-12.30f;
            V.UV[1]=-12.83f;
        }
    if (!Stamped && !CastSpokes::Build(Out,Side)) return false;
    Builder B{Out,Side};
    if (Stamped) B.ClassicCover();
    else
    {
        B.Cap(Face);
        B.Nuts(Hex);
    }
    B.Valve(Stamped ? 17.68 : 20.68);
    std::vector<FVertex> Tyre;
    if (!Sidewall::Detail(Side,Sections,Tyre,Size) || Tyre.empty() || Tyre.size()%3) return false;
    for (const auto& V:Tyre)
    {
        Out.Indices.push_back(std::uint32_t(Out.Vertices.size()));
        Out.Vertices.push_back(V);
    }
    Sections.front()=Out.View(S.Material);
    return true;
}

// Сначала подготовка диска и посадки, затем единая дорожная поверхность.
// Исключаем импортированные колёса и сменные профили из каталога.
inline bool Bake(std::string_view Name,std::vector<FSection>& Parts,FRefinedSection& Out,std::string_view Size={})
{
    if (!Prepare(Name,Parts,Out,Size)) return false;
    const bool Wagon=Name=="saray_wheel_fl" || Name=="saray_wheel_fr" ||
                     Name=="saray_wheel_rl" || Name=="saray_wheel_rr";
    const bool Original=Name=="mod_tyre_0_l" || Name=="mod_tyre_0_r";
    if (Wagon && (Parts.size()!=4 || Parts.front().Material!=13 || Parts.front().NumVertices!=11136)) return true;
    if (!Wagon && !Original && (Out.Vertices.empty() || Name.find("_wheel_")==Name.npos)) return true;
    return RoadTyre::Rebuild(Parts,Out,Wagon || Original);
}
}
