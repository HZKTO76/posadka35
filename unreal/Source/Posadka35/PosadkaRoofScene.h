// №86. На крыше. Ось X к парапету, Z вверх, сантиметры UE.
#pragma once
#include "PosadkaRoofCraft.h"

namespace PosadkaRoof
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    switch (I)
    {
    case Base:return Rooftop::Surface();
    case City:return Rooftop::Sky();
    case Plant:return Rooftop::Fans();
    case Signals:return Rooftop::Beacons();
    case Host:
    {
        auto M=PosadkaGrace::Part(PosadkaGrace::Host);
        Rooftop::FaceLug(M);
        return M;
    }
    case Lug:return Rooftop::Partner();
    case Cabinet:return Rooftop::Case();
    case Lid:return Rooftop::Panel();
    case Streamer:return Rooftop::Flag();
    case Keycap:return PosadkaPrice::Desk::Key();
    default:return {};
    }
}
}
