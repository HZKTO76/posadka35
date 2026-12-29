// Optional seated and carried postures for the grey jersey. All distances in P35H metres.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaKasper
{
namespace Seat
{
struct Frame
{
    PosadkaRig::Vec P,N,T;
    float Sign;
};
static_assert(sizeof(Frame)==40);

// Same Adler-32 as zlib in the baker. Check both the exact rest mesh and
// the whole payload before changing any vertex of the standing character.
inline uint32_t Checksum(const void* Data,size_t Bytes,uint32_t Initial=1)
{
    const auto* Ptr=static_cast<const uint8_t*>(Data);
    uint32_t A=Initial&65535u,B=Initial>>16;
    while(Bytes)
    {
        const size_t Block=std::min(Bytes,size_t(4096));
        for(size_t I=0;I<Block;++I)
        {
            A+=*Ptr++;
            B+=A;
        }
        A%=65521u;
        B%=65521u;
        Bytes-=Block;
    }
    return (B<<16)|A;
}

enum class Kind { Sitting, Carry };

inline bool Apply(PosadkaRig::Model& Model,const uint8_t* Data,size_t Size,Kind Expected=Kind::Sitting)
{
    constexpr size_t Header=20;
    if(!Data || Size<Header || std::memcmp(Data,Expected==Kind::Carry ? "P35C" : "P35S",4)) return false;
    uint32_t Fields[4];
    std::memcpy(Fields,Data+4,sizeof(Fields));
    auto& Body=Model.Parts[PosadkaRig::Body];
    const size_t Count=Body.Rest.size();
    if(Fields[0]!=1 || Count==0 || Count!=Fields[1] || Size!=Header+Count*sizeof(Frame)) return false;
    const auto Bind=Checksum(Body.Rest.data(),Count*sizeof(PosadkaRig::Vertex));
    if(Fields[2]!=Checksum(Body.Index.data(),Body.Index.size()*sizeof(int32_t),Bind) ||
       Fields[3]!=Checksum(Data+Header,Size-Header)) return false;
    auto Read=[&](size_t I)
    {
        Frame V;
        std::memcpy(&V,Data+Header+I*sizeof(V),sizeof(V));
        return V;
    };
    for(size_t I=0;I<Count;++I)
    {
        const auto V=Read(I);
        if(!V.P.Valid(2.5f) || !V.N.Valid(1.01f) || V.N.Size2()<.99f ||
           !V.T.Valid(1.01f) || V.T.Size2()<.99f || std::abs(V.Sign)!=1 ||
           std::abs(V.T.Dot(V.N))>.001f) return false;
    }
    for(size_t I=0;I<Count;++I)
    {
        const auto V=Read(I);
        auto& Out=Body.Rest[I];
        Out.P=V.P;Out.N=V.N;Out.T=V.T;Out.Sign=V.Sign;
    }
    return true;
}
}
}
