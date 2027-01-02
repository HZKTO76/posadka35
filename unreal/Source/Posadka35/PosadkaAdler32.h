// Matches zlib.adler32 used by the pose baker and the accepted speech index.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace PosadkaAdler32
{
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
}
