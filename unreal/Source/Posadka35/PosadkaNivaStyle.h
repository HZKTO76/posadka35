// Обвес короткой гражданской 21214. В отличие от сборки по пресету
// выбор меняет один узел, не затрагивая диски, эмаль и оклейку.
#pragma once
#include "PosadkaStyle.h"
#include "PosadkaNivaParts.h"

namespace PosadkaNiva
{
inline void Populate(PosadkaStyle::Catalog& Menu,bool Installed)
{
    auto& Slot=Menu.Slots.emplace_back();
    Slot.Id=Id;
    Slot.Name="Обвес «Нивы»";
    Menu.Installed[Id]=int(Installed);
    for (bool Trail:{false,true})
    {
        auto& Option=Slot.Options.emplace_back();
        Option.Name=Trail ? "Экспедиция" : "Заводской";
        Option.Brand=Trail ? "4×4" : "21214";
        Option.Mesh=Asset(0,Trail);
        Option.Description=Trail ?
            "Оранжевые полосы, защита боковых окон, багажник на крыше с пятью дополнительными фарами и чёрные бамперы." :
            "Штатные бамперы и крыша без багажника. Диски и наклейки сохранятся.";
        // При сравнении камера остаётся на том же плане в три четверти.
        Option.Pose={-.98,.205,6.6,{0,.90,0},.92};
        Option.Pin={8.,58.,Trail ? 176. : 162.};
    }
}
}
