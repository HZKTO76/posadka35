// Shared checks for the two town entrance surface replacements.
#pragma once
#include "P35StreetNormals.h"
#include "StadiumIO.h"

namespace StadiumTests
{
inline void Inspect(const FSection& A,const FSection& B,unsigned First,unsigned Length)
{
    Check(A.Material==B.Material && B.NumVertices>=A.NumVertices && B.NumIndices>=A.NumIndices);
    Check(!std::memcmp(A.Indices,B.Indices,A.NumIndices*sizeof(uint32_t)));
    for(unsigned J=0;J<A.NumVertices;++J)
        Check((J>=First && J<First+Length)==bool(std::memcmp(A.Vertices+J*sizeof(FVertex),
              B.Vertices+J*sizeof(FVertex),sizeof(FVertex))));
    if(B.NumVertices==A.NumVertices)
    {
        Check(!Length && B.NumIndices==A.NumIndices);
        return;
    }
    using StreetNormals::Read;
    double MinArea=1.e9,MinDot=1.;
    std::vector<bool> Seen(B.NumVertices);
    for(unsigned J=0;J<B.NumIndices;J+=3)
    {
        const auto I=B.IndexAt(J);
        if(J<A.NumIndices && (I<First || I>=First+Length)) continue;
        FVertex V[3];
        for(unsigned K=0;K<3;++K)
        {
            const auto Id=B.IndexAt(J+K);
            Check(Id<B.NumVertices && (Id>=A.NumVertices || (Id>=First && Id<First+Length)));
            Seen[Id]=true;
            V[K]=B.Vertex(Id);
        }
        const auto P=Read(V[0].Position);
        const auto N=(Read(V[2].Position)-P).Cross(Read(V[1].Position)-P);
        MinArea=std::min(MinArea,.5*N.Length());
        for(auto& Corner:V)
        {
            const auto U=Read(Corner.Normal);
            Check(std::abs(U.Length()-1.)<1.e-5 && std::isfinite(Corner.UV[0]) && std::isfinite(Corner.UV[1]));
            MinDot=std::min(MinDot,N.Unit().Dot(U));
        }
    }
    std::cout<<"MI"<<B.Material<<" vertices +"<<B.NumVertices-A.NumVertices
             <<" faces +"<<(B.NumIndices-A.NumIndices)/3<<" min area mm2 "<<MinArea*100.
             <<" normal dot "<<MinDot<<std::endl;
    Check(MinDot>.90 && MinArea>.001);
    Check(std::all_of(Seen.begin()+A.NumVertices,Seen.end(),[](bool V){return V;}));
}
}
