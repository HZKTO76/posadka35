// Геометрия металлических корпусов вывесок в сантиметрах.
#pragma once
#include "P35StreetNormals.h"
#include <numbers>

namespace PosadkaBake::SignCase
{
using StreetNormals::Vec;
using RGB=std::array<uint8_t,3>;
struct Storage
{
    std::array<FVertex,4> Label{};
    std::vector<FVertex> Metal;
    std::vector<uint32_t> Indices;
};

struct Case
{
    Storage& Out;
    Vec Centre,X,N;
    static constexpr Vec Up{0,0,1};

    Vec At(double S,double H,double Offset) const
    {
        return Centre+X*S+Up*H+N*Offset;
    }

    void Vertex(Vec A,Vec Normal,RGB Colour,float U,float V)
    {
        Out.Metal.push_back({{float(A.X),float(A.Y),float(A.Z)},
            {float(Normal.X),float(Normal.Y),float(Normal.Z)},{U,V},
            {Colour[0],Colour[1],Colour[2],255}});
    }

    void Face(Vec A,Vec B,Vec C,Vec D,Vec Toward,RGB Colour,bool Tri=false)
    {
        const Vec Normal=(C-A).Cross(B-A).Unit();
        const bool Reverse=Normal.Dot(Toward)<0.;
        const Vec Axis=Reverse ? Normal*(-1.) : Normal;
        const auto I=uint32_t(Out.Metal.size());
        Vertex(A,Axis,Colour,0,0);
        Vertex(B,Axis,Colour,1,0);
        Vertex(C,Axis,Colour,1,1);
        if(!Tri) Vertex(D,Axis,Colour,0,1);
        for(uint32_t K=1;K<=(Tri ? 1u : 2u);++K)
            Out.Indices.insert(Out.Indices.end(),{I,I+K+unsigned(Reverse),I+K+unsigned(!Reverse)});
    }

    using Loop=std::array<Vec,4>;
    Loop Ring(double S,double W,double H,double Depth) const
    {
        return {At(S-W,H,Depth),At(S-W,-H,Depth),At(S+W,-H,Depth),At(S+W,H,Depth)};
    }

    void Wrap(const Loop& A,const Loop& B,double Delta,double Depth,RGB Colour)
    {
        const Vec Sides[]={X*(-1),Up*(-1),X,Up};
        for(int I=0;I<4;++I)
        {
            const int J=(I+1)%4;
            Face(A[I],A[J],B[J],B[I],N*Delta-Sides[I]*Depth,Colour);
        }
    }

    void Cap(double S,double H)
    {
        constexpr int Count=16;
        const Vec Origin=At(S,H,.42);
        const auto R=[&](int I)
        {
            const double A=2.*std::numbers::pi*(I%Count)/Count;
            return X*std::cos(A)+Up*std::sin(A);
        };
        for(int I=0;I<Count;++I)
        {
            const Vec A=R(I),B=R(I+1);
            const Vec L=Origin+A*.34+N*.23,T=Origin+B*.34+N*.23;
            Face(Origin+A*.48,Origin+B*.48,T,L,N,{76,86,95});
            Face(L,T,Origin+N*.29,{},N,{159,167,175},true);
        }
    }
};
}
