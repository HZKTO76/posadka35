// Нижняя точка обуви полного P35H, в метрах. Вращения, длины костей,
// фаза шага и игровая капсула не меняются. Глаза локальны относительно головы.
#pragma once
#include "PosadkaRig.h"

namespace PosadkaFooting
{
inline float Align(const PosadkaRig::Model& Model,float* Matrices,float Run,float Air,float GapCm)
{
    if (Air>=1.f || !Matrices) return 0.f;
    float Low=1.f;
    for (const auto& V:Model.Parts[PosadkaRig::Body].Rest)
    {
        if (V.P.Y>.125f) continue;
        // Для контакта достаточно вертикальной строки взвешенной матрицы.
        float Height=0.f;
        for (int I=0;I<4;++I)
        {
            if (!V.Weight[I]) continue;
            const float* R=Matrices+V.Joint[I]*12+4;
            Height+=(R[0]*V.P.X+R[1]*V.P.Y+R[2]*V.P.Z+R[3])*(V.Weight[I]*(1.f/255.f));
        }
        Low=std::min(Low,Height);
    }
    if (Low>.12f || Low<-.12f) return 0.f;
    // В полёте между беговыми шагами не притягиваем обувь к земле.
    const float Contact=Low>0.f ? 1.f-std::clamp(Run,0.f,1.f) : 1.f;
    const float Offset=-(Low*Contact+.01f*std::clamp(GapCm,0.f,4.f))*(1.f-std::clamp(Air,0.f,1.f));
    for (int I=0;I<25;++I) Matrices[12*I+7]+=Offset;
    return Offset;
}
}
