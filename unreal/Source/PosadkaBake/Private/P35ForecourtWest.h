// Западная площадка у вокзала. После Platform::Prepare, до StreetLamps.
// Привязки и измерения пересечений в Tests/ForecourtGrade.py.
#pragma once
#include "P35KharovskStation.h"

namespace PosadkaBake::ForecourtWest
{
using Storage=KharovskStation::Buffer;

inline bool Prepare(std::string_view Name,std::vector<FSection>& Sections,Storage& Out)
{
    if(Name!="city_39" || Sections.size()!=19) return false;
    auto& S=Sections[0];
    if(S.Material!=63 || S.NumVertices!=2644 || S.NumIndices!=8619 ||
       !S.Vertices || !S.Indices) return false;
    // Every index is checked, including faces outside the patch that must
    // not reference its vertices. The height pass at the platform is separate.
    if(KharovskStation::Hash({S.Vertices+2483*sizeof(FVertex),36*sizeof(FVertex)})!=0x8e951b5aa909a661ULL ||
       KharovskStation::Hash({S.Indices,S.NumIndices*sizeof(uint32_t)})!=0x8807a45b0e5e4dd5ULL)
        return false;
    Storage Next;
    Next.V.resize(S.NumVertices);
    Next.I.resize(S.NumIndices);
    std::memcpy(Next.V.data(),S.Vertices,S.NumVertices*sizeof(FVertex));
    std::memcpy(Next.I.data(),S.Indices,S.NumIndices*sizeof(uint32_t));

    // Lower the first two interior rows 6 mm into the existing larger apron.
    // Keep the twenty perimeter vertices and all XY, shading and UVs intact.
    for(unsigned Id:{2486u,2488u,2490u,2492u,2496u,2497u,2498u,2499u})
        Next.V[Id].Position[2]-=.6f;

    // Original corner cells put three boundary points on one face at
    // ground height. Connect the outer corner to the inner point instead.
    for(unsigned Face:{2688u,2736u})
    {
        auto* F=Next.I.data()+3*Face;
        const uint32_t A=F[0],D=F[4];
        F[2]=D;
        F[3]=A;
    }
    Out=std::move(Next);
    S.Vertices=reinterpret_cast<const uint8_t*>(Out.V.data());
    S.Indices=reinterpret_cast<const uint8_t*>(Out.I.data());
    return true;
}
}
