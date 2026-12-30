// Только шумы из «На спор». Бубенец слева, два удара по крыше в ответ.
#pragma once
#include "PosadkaEncoreFoley.h"
#include <vector>

namespace PosadkaChapters
{
inline std::vector<int16_t> RoofReply(bool Bell)
{
    using namespace PosadkaEncore::Detail;
    static const Sounds Effects;
    const int First=Bell ? 705*Ms:55*Ms;
    const int Second=First+278*Ms;
    const int End=Second+340*Ms;
    std::vector<int16_t> Pcm(End*2);
    for (int I=0;I<End;++I)
    {
        const double Call=Bell ? Read(Effects.Bell,I-44*Ms):0.;
        const double Answer=.86*Read(Effects.Body,I-First)+.69*Read(Effects.Body,I-Second);
        Pcm[I*2]=int16_t(std::clamp(Call+.56*Answer,-32767.,32767.));
        Pcm[I*2+1]=int16_t(std::clamp(Answer,-32767.,32767.));
    }
    return Pcm;
}
}
