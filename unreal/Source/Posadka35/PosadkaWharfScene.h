// №83. «Зимородок над Кубеной» из №24 и тот же диск, что в кинозале.
#pragma once
#include "PosadkaWharfSet.h"
#include "PosadkaBronze.h"
namespace PosadkaWharf
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    if (I==Bronze) return PosadkaStarlet::Find::Statuette();
    if (I!=Drive) return SetPiece(I);
    auto M=PosadkaStarlet::Find::Disk();
    // Плашмя этикеткой вверх. Опора на стол по задним винтам корпуса.
    float Back=0.f;
    for (const auto& V:M.Vertices) Back=std::max(Back,V.Position[0]);
    for (auto& V:M.Vertices)
    {
        const float X=V.Position[0],NX=V.Normal[0];
        V.Position[0]=V.Position[2]-5.f;V.Position[2]=Back-X;
        V.Normal[0]=V.Normal[2];V.Normal[2]=-NX;
    }
    return M;
}
}
