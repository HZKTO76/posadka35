// P35W v1. Меняется только секция Body. Голова и профиль актёра всегда из P35H.
#pragma once
#include "PosadkaRig.h"
#include <utility>

namespace PosadkaWardrobe
{
inline constexpr int Count=4;
inline int Next(int Slot) { return Slot>=0 && Slot<Count-1 ? Slot+1:0; }
inline const char* Label(bool Utug,int Slot)
{
    static constexpr const char* Titles[2][Count]={
        {"Куртка","Север","Спорт","Клетка"},
        {"Смокинг","Бирюза","Бордо","Кардиган"}
    };
    return Titles[Utug][Slot>=0 && Slot<Count ? Slot:0];
}

inline bool Read(PosadkaRig::Section& Dest,bool Utug,int Slot,const uint8_t* Data,size_t Size)
{
    using namespace PosadkaRig;
    if (!Data || Size<28 || Slot<=0 || Slot>=Count || std::memcmp(Data,"P35W",4)) return false;
    uint32_t H[6];
    std::memcpy(H,Data+4,sizeof(H));
    const auto N=H[3],I=H[4];
    if (H[0]!=1 || H[1]!=uint32_t(Utug) || H[2]!=uint32_t(Slot) || H[5] ||
        !N || N>65536 || !I || I>12*N || I%3 || Size!=28+sizeof(Vertex)*N+sizeof(int32_t)*I) return false;
    Section Garment;
    Garment.Rest.resize(N);
    Garment.Index.resize(I);
    std::memcpy(Garment.Rest.data(),Data+28,sizeof(Vertex)*N);
    std::memcpy(Garment.Index.data(),Data+28+sizeof(Vertex)*N,sizeof(int32_t)*I);
    for (const auto Index:Garment.Index) if (uint32_t(Index)>=N) return false;
    for (const auto& V:Garment.Rest)
    {
        if (!V.P.Valid(2.5f) || !V.N.Valid(1.01f) || V.N.Size2()<.99f ||
            !V.T.Valid(1.01f) || V.T.Size2()<.99f || std::abs(V.Sign)!=1 ||
            !(std::abs(V.U)<=2 && std::abs(V.V)<=2)) return false;
        unsigned Sum=0;
        for (int J=0;J<4;++J)
        {
            if (V.Joint[J]>=25) return false;
            Sum+=V.Weight[J];
        }
        if (Sum!=255) return false;
    }
    Dest=std::move(Garment);
    return true;
}
}
