// Prescribed contacts and stock P35M triangle measurements for hood tests.
#pragma once
#include "../Source/Posadka35/PosadkaPanels.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace HoodFoldFixture
{
using namespace PosadkaPanels;
using namespace PosadkaBake;

struct Fence final : Scene
{
    bool Trace(Vec,Vec,Plane&) const override { return false; }
    bool TraceHood(Vec A,Vec B,unsigned Key,Plane& P) const override
    {
        if (Key!=17 || !(A.X*B.X<0.)) return false;
        P={{0,A.Y,A.Z},{A.X>0. ? 1.:-1.,0,0}};
        return true;
    }
};

inline void Strike(HoodSlide& Sheet,Vec Rest)
{
    const Vec At=Rest+Sheet.Shift(Rest);
    const double Side=Rest.X<0. ? 1.:-1.;
    Pose R;
    R.Origin={-.23*Side-At.X,0,0};
    Sheet.Start({{{0,Rest.Y,Rest.Z},{Side,0,0}},17},40.);
    Sheet.Follow(Fence{},1./120.,R,[&](auto Visit){ Visit(Rest,At);return true; });
}

inline Vec Local(const float* V) { return {-V[1],V[2],V[0]}; }
inline void Store(float* V,Vec P)
{
    V[0]=float(P.Z);
    V[1]=float(-P.X);
    V[2]=float(P.Y);
}

template<class T>
Vec Normal(const T& Sheet,Vec P,Vec N)
{
    // Cofactor of the local deformation gradient. Preserve the original
    // smooth normal and the sharp splits of the pressed return flange.
    const auto Tangent=[&](Vec Axis)
    {
        constexpr double H=.0001;
        return Axis+(Sheet.Shift(P+Axis*H)-Sheet.Shift(P-Axis*H))*(.5/H);
    };
    const auto A=Tangent({1,0,0}),B=Tangent({0,1,0}),C=Tangent({0,0,1});
    const Vec M=Cross(B,C)*N.X+Cross(C,A)*N.Y+Cross(A,B)*N.Z;
    return M.Squared()>1.e-18 ? M*(1./std::sqrt(M.Squared())):N;
}

struct Face
{
    double Area,Height,Longest,Angle,Fraction;
};

struct Stats
{
    int Moved=0,Valid=0,Flipped=0,Small=0;
    double Ratio=1.,Peak=0.;
    template<class T>
    void Measure(const T& Sheet,const FSection& In,std::uint8_t* Out,
                 std::vector<Face>* Details=nullptr)
    {
        std::vector<Vec> Rest(In.NumVertices),After(In.NumVertices);
        for (unsigned I=0;I<In.NumVertices;++I)
        {
            FVertex V=In.Vertex(I);
            Rest[I]=Local(V.Position)*.01;
            const Vec P=Rest[I],D=Sheet.Shift(P);
            Store(V.Position,(P+D)*100.);
            if (Out)
            {
                Store(V.Normal,Normal(Sheet,P,Local(V.Normal)));
                std::memcpy(Out+sizeof(V)*I,&V,sizeof(V));
            }
            After[I]=Local(V.Position)*.01; // quantify the exported float positions
            const double MM=1000.*std::sqrt((After[I]-P).Squared());
            Moved+=MM>.1;
            Peak=std::max(Peak,MM);
        }
        for (unsigned I=0;I<In.NumIndices;I+=3)
        {
            const auto A=In.IndexAt(I),B=In.IndexAt(I+1),C=In.IndexAt(I+2);
            const Vec V=Cross(Rest[B]-Rest[A],Rest[C]-Rest[A]);
            if (V.Squared()<=1.e-18) continue;
            const Vec W=Cross(After[B]-After[A],After[C]-After[A]);
            const double Fraction=std::sqrt(W.Squared()/V.Squared());
            ++Valid;
            Flipped+=V.Dot(W)<0.;
            Small+=Fraction<.01;
            Ratio=std::min(Ratio,Fraction);
            if (Details)
            {
                const double Base=std::sqrt(std::max({(Rest[B]-Rest[A]).Squared(),
                    (Rest[C]-Rest[B]).Squared(),(Rest[A]-Rest[C]).Squared()}));
                const double Size=std::sqrt(V.Squared());
                const double Angle=Fraction>0. ?
                    std::acos(std::clamp(V.Dot(W)/(V.Squared()*Fraction),-1.,1.))*57.295779513:180.;
                (*Details)[I/3]={Size*5.e5,Size*1000./Base,Base*1000.,Angle,Fraction};
            }
        }
    }
};
}
