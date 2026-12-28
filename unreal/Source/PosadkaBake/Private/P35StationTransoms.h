// Horizontal glazing rails at Kharovskaya. Heights and the broad upper
// transom are estimated from the eleven trackside openings in August 2013.
#pragma once
#include "P35Mesh.h"
#include <cmath>

namespace PosadkaBake::StationTransoms
{
struct Point
{
    double T,Z; // millimetres in front of and above the lower glass edge
};

// Continuous cross-sections with mitres on the raised moulding. End
// faces are omitted where each rail butts against the masonry reveals.
inline constexpr Point Lower[]={
    {51.5,693},{54,690.5},{60.5,690.5},{63,693},{63,743},{60.5,745.5},{54,745.5},{51.5,743}};
inline constexpr Point Upper[]={
    {51.5,1313.5},{54,1311},{60.5,1311},{63,1313.5},{63,1443},{67,1447},
    {67,1473},{63,1477},{63,1491.5},{60.5,1494},{54,1494},{51.5,1491.5}};

struct Opening
{
    FVertex A,B;
    double Width,Nx,Ny;

    void Rail(std::span<const Point> Profile,std::vector<FVertex>& Vertices,
              std::vector<uint32_t>& Indices,uint32_t First,bool Broad) const
    {
        double Along=0.;
        for (size_t J=0;J<Profile.size();++J)
        {
            const Point P=Profile[J],Q=Profile[(J+1)%Profile.size()];
            const double Dt=Q.T-P.T,Dz=Q.Z-P.Z;
            const double Edge=std::hypot(Dt,Dz);
            // Reuse the three old quads on the two backs and the broad
            // front face. All other slots and all prior indices are stable.
            const bool Front=Broad && J==3;
            const bool Reuse=Front || J+1==Profile.size();
            const uint32_t Start=Reuse ? First+(Front ? 4u : 0u) : uint32_t(Vertices.size());
            for (uint32_t K=0;K<4;++K)
            {
                const auto& Origin=(K==1 || K==2) ? B : A;
                const Point R=K<2 ? P : Q;
                // Weathered light paint with some soiling of upper ledges.
                const uint8_t Shade=Dt<0. && Dz==0. ? 159 : (Broad && J==5 ? 202 : 192);
                const FVertex Vertex={
                    {float(Origin.Position[0]+Nx*R.T*.1),float(Origin.Position[1]+Ny*R.T*.1),
                     float(Origin.Position[2]+R.Z*.1)},
                    {float(Nx*Dz/Edge),float(Ny*Dz/Edge),float(-Dt/Edge)},
                    {float((K==1 || K==2) ? Width*.01 : 0.),float((Along+(K<2 ? 0. : Edge))*.001)},
                    {Shade,uint8_t(Shade+3),uint8_t(Shade-1),255}};
                if (Reuse) Vertices[Start+K]=Vertex;
                else Vertices.push_back(Vertex);
            }
            if (!Reuse) for (uint32_t I:{0u,1u,2u,0u,2u,3u}) Indices.push_back(Start+I);
            Along+=Edge;
        }
    }
};

inline bool Build(const FSection& Glass,std::vector<FVertex>& Vertices,std::vector<uint32_t>& Indices)
{
    if (Glass.Material!=84 || Glass.NumVertices<48 || Vertices.size()<2718 || Indices.size()<1332*3)
        return false;
    for (uint32_t Face:{0u,2u,8u,10u,12u,22u,14u,16u,18u,4u,6u})
    {
        const auto A=Glass.Vertex(2*Face),B=Glass.Vertex(2*Face+1);
        const double X=double(B.Position[0])-A.Position[0],Y=double(B.Position[1])-A.Position[1];
        const double Width=std::hypot(X,Y);
        if (std::abs(Width-(Face==22 ? 190. : 145.))>.01) return false;
        const uint32_t Slot=3*((Face==22 ? 1314 : 1082+11*Face)+12);
        const uint32_t Base=Indices[Slot];
        if (Base+12>Vertices.size()) return false;
        constexpr unsigned Order[]={0,1,2,0,2,3};
        for (uint32_t I=0;I<18;++I)
            if (Indices[Slot+I]!=Base+4*(I/6)+Order[I%6]) return false;
        const Opening Sash{A,B,Width,-Y/Width,X/Width};
        Sash.Rail(Lower,Vertices,Indices,Base,false);
        Sash.Rail(Upper,Vertices,Indices,Base+4,true);
    }
    return true;
}
}
