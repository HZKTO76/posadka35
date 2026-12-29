#pragma once
#include "PosadkaRig.h"

namespace PosadkaKasper
{
// Keep the original four events and their opening/closing speeds. Ease
// the final 10% of travel into a seal lasting just over one 30 Hz tick.
// Hermite slopes are 1 at 90% and 0 at the fully closed plateau.
inline float Blink(float Seconds)
{
    const float Weight=PosadkaRig::Blink(Seconds);
    if(Weight<=.90f) return Weight;
    if(Weight>=.96f) return 1.f;
    const float T=(Weight-.90f)/.06f;
    return std::min(1.f,.90f+.10f*T*(.60f+T*(1.80f-1.40f*T)));
}
}
