// Для сравнения с ревизиями до изменения обуви собираем с их заголовками.
#pragma once
#ifndef P35_ORIGINAL_SOLES
#include "PosadkaBridgeSoles.h"
inline void BridgeRig(PosadkaRig::Model& Rig)
{
    auto& Body=Rig.Parts[PosadkaRig::Body];
    PosadkaBridgeSoles::BindSoles(Body,Body,1.f);
}
#else
inline void BridgeRig(PosadkaRig::Model&) {}
#endif
