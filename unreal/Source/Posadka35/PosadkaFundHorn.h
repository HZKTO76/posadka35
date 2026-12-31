// №59. Сигналы со стоянки у стадиона. Моно PCM16 48 кГц,
// положение источника в мире и затухание рассчитывает UE.
#pragma once
#include "PosadkaBulletinSound.h"

namespace PosadkaFund::Foley
{
inline std::vector<int16_t> Horn(int Reply)
{
    using PosadkaBulletin::Foley::Detail::Horn;
    using namespace PosadkaCafe::WindowSound;
    if (Reply<0 || Reply>3) return {};
    // Сорванное нажатие, короткий гудок, длинный, затем парный ответ.
    const int Span=Reply==3 ? 409:Reply==2 ? 204:139;
    Pcm Stereo(2*Span*Ms);
    for (int Ch:{0,1})
    {
        Horn(Stereo,8,Ch,Reply==2);
        if (Reply==3) Horn(Stereo,213,Ch,true);
    }
    Pcm Out((Reply ? Span:74)*Ms);
    for (int I=0;I<int(Out.size());++I)
    {
        const double Gain=Reply ? 1.:.61*Soft(69*Ms-I,31*Ms);
        Out[I]=Add(0,.5*Gain*(Stereo[2*I]+Stereo[2*I+1]));
    }
    return Out;
}
}
