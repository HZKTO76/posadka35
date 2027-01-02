// Development smoke only. Pin known recordings independently of the files
// present on a build machine. Later subtitle-only scenes stay optional.
#pragma once
#include "PosadkaAdler32.h"

namespace PosadkaMountedVoices
{
struct Take
{
    const char* Path;
    int32_t Bytes;
    uint32_t Adler;

    bool Matches(const uint8_t* Samples,int32_t Length) const
    {
        return Samples && Length==Bytes && PosadkaAdler32::Checksum(Samples,Bytes)==Adler;
    }
};

inline constexpr Take Required[]={
#include "PosadkaMountedVoices.inl"
};
inline constexpr int32_t Count=sizeof(Required)/sizeof(Take);
static_assert(Count==653);

template<class Reader>
const Take* FirstFailure(Reader&& Read)
{
    for (const Take& Clip:Required)
        if (!Read(Clip)) return &Clip;
    return nullptr;
}
}
