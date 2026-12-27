// Порядок vehicles в world.json, данные TYPES из js/car.js.
#pragma once
#include "PosadkaDynamics.h"
#include <array>

namespace PosadkaDrive
{
// Scale — игровой множитель тяги GCar. У ДПС усиленный мотор из js/ai.js.
inline constexpr std::array<StockSpec,7> Fleet{{
    Sarai,
    {"klassik",1030, 77,1.50,2.42,.285,43, .92,false},
    {"klin",    945, 80,1.50,2.46,.285,47, .98,true},
    {"torp",    970, 77,1.50,2.46,.285,50,1.02,true},
    {"partner",1090, 98,1.50,2.49,.285,52,1.00,true},
    {"granit", 1080, 87,1.50,2.48,.285,48,1.00,true},
    {"dps",    1150,128,1.75,2.49,.285,57,1.08,true}
}};

// Вызывать после сброса State, до настройки тюнинга «Сарая».
inline bool ConfigureStock(State& Drive,int Index)
{
    if (Index<0 || Index>=int(Fleet.size())) return false;
    Drive.Spec=Fleet[Index];
    return true;
}
}
