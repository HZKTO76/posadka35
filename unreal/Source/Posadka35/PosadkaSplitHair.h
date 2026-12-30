// Split animated strands by triangle. Both sides retain their original
// winding, UVs and normals. Border vertices have zero displacement.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaFace
{
template<class Predicate>
PosadkaRig::Section SplitHair(PosadkaRig::Section& Hair,Predicate Affected)
{
    PosadkaRig::Section Active;
    std::vector<int32_t> Index(Hair.Rest.size(),-1);
    size_t Keep=0;
    for (size_t K=0;K<Hair.Index.size();K+=3)
    {
        bool Moving=false;
        for (int J=0;J<3 && !Moving;++J)
        {
            const auto& V=Hair.Rest[Hair.Index[K+J]];
            Moving=Affected(V);
        }
        for (int J=0;J<3;++J)
        {
            const auto Id=Hair.Index[K+J];
            if (!Moving) { Hair.Index[Keep++]=Id; continue; }
            if (Index[Id]<0)
            {
                Index[Id]=int32_t(Active.Rest.size());
                Active.Rest.push_back(Hair.Rest[Id]);
            }
            Active.Index.push_back(Index[Id]);
        }
    }
    Hair.Index.resize(Keep);
    // Static upload should not include a second copy of the moving hair.
    // P35H hair has no blink keys, so only the triangle indices need remapping.
    std::fill(Index.begin(),Index.end(),-1);
    for (auto Id:Hair.Index) Index[Id]=0;
    size_t Count=0;
    for (size_t I=0;I<Index.size();++I)
    {
        if (Index[I]<0) continue;
        if (Count!=I) Hair.Rest[Count]=Hair.Rest[I];
        Index[I]=int32_t(Count++);
    }
    Hair.Rest.resize(Count);
    for (auto& Id:Hair.Index) Id=Index[Id];
    return Active;
}
}
