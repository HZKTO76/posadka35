// №27. Три секции подъёмной решётки в отдельных направляющих.
// Глубина секции с заклёпками не превышает межосевые 4 см.
#pragma once
#include "PosadkaStarletCraft.h"

namespace PosadkaBill::Props
{
inline PosadkaStory::Handset::Mesh PanelMesh()
{
    using namespace PosadkaStarlet::Room::Craft;
    PosadkaStory::Handset::Mesh M;
    const Finish Zinc{0x526664,.39f,.61f},Primer{0x223434,.55f,.2f},Worn{0x967045,.58f,.35f};
    for (int I=-8;I<=8;++I)
        Shell(M,{.4,10.9*I,38.55},Axis::Face,1.65,73.2,1.65,.66,Zinc,2);
    for (double Z:{1.7,38.55,75.4})
    {
        Shell(M,{1.5,0.,Z},Axis::Face,183.,3.29,3.05,.46,Primer,4);
        Plaque(M,{-1.55,0.,Z+.73},182.,.44,.1,.16,Zinc);
        for (int J=-8;J<=8;J+=2)
            Disk(M,{-1.56,10.9*J,Z-.23},.48,.18,J%3 ? Zinc:Worn,2);
    }
    Yaw(M,0,{},90.);
    return M;
}
}
