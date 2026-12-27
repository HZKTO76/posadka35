// Осмотр покрытия. Точка интереса задана в метрах в системе мастерской.
// Приближаем оптикой, чтобы на максимальном увеличении объектив не оказался внутри обвеса.
#pragma once

#include "PosadkaOrbit.h"
#include <string_view>

namespace PosadkaInspection
{
using PosadkaOrbit::View;
struct Detail
{
    std::string_view Id;
    View Shot;
};

inline constexpr Detail Angles[] = {
    {"hood",       {-.58,.685,1.69,{.605,.844,1.825},.83,1.90}},
    {"headlight",  {-.525,.165,1.05,{.54,.635,2.105},.72,.97}},
    {"fbumper",    {-.58,.126,1.19,{.524,.348,2.128},.85,.93}},
    {"splitter",   {-.71,.241,1.07,{.665,.175,2.114},.78,.91}},
    {"fcanard",    {-1.012,.307,.816,{.878,.368,1.966},.73,.94}},
    {"skirt",      {-1.171,.22,1.12,{.822,.222,.636},.91,.77}},
    {"rcanard",    {-2.102,.221,.896,{.877,.376,-1.992},.73,.97}},
    {"spoiler",    {-2.392,.389,1.53,{.422,1.507,-1.91},.87,.84}},
    {"taillight",  {-2.634,.16,1.07,{.686,.686,-2.073},.74,.95}},
    {"rbumper",    {-2.54,.13,1.37,{.506,.378,-2.104},.88,.97}},
    {"trunk",      {-2.779,.095,1.14,{.352,.755,-2.064},.79,.77}},
    {"plateFrame", {-2.913,.091,.99,{0,.555,-2.115},.67,.54}},
    {"diffuser",   {-2.69,-.044,1.13,{.257,.167,-2.143},.87,.69}}
};

// Для выносных зеркал, колёс с проставками и разной колеи учитываем
// установленную деталь и положение оси из обычного плана карточки.
inline View Close(std::string_view Id, View Normal, bool Wheel=false)
{
    if (Wheel)
    {
        Normal.Yaw=Normal.T.Z>0 ? -1.262 : 1.262-PosadkaOrbit::Pi;
        Normal.Pitch=.115;
        Normal.Dist=.968;
        Normal.Duration=.69;
        Normal.Lens=1.19;
        return Normal;
    }
    if (Id=="mirror")
    {
        const bool Wing=Normal.T.Z>1.;
        return {-.92,.194,.583,{Wing ? .842 : .932,1.045,Wing ? 1.369 : .637},.945,.78};
    }
    for (const auto& D:Angles) if (D.Id==Id) return D.Shot;
    return {};
}
}
