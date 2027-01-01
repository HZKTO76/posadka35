#pragma once
#include "PosadkaClashStage.h"
#include "PosadkaClashVan.h"

namespace PosadkaClash
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    switch (I)
    {
    case Coach:return Van::Body();
    case Pane:return PosadkaMedic::Windshield();
    case Flat:case Crushed:return Van::Panel(I==Crushed);
    case Left:case Right:return Van::Door(I==Left ? -1:1);
    default:return PosadkaMedic::Wheel((I-Tyre)%2 ? 1:-1);
    }
}
inline constexpr const char* Assets[]{"dps","dps_wheel_fl","dps_wheel_fr","dps_wheel_rl","dps_wheel_rr"};
}
