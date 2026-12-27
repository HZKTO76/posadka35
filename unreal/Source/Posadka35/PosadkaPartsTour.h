// Облёт -PartsTour. Команды передаются в обычное управление мастерской.
// Примерка трёх узлов без подтверждения, даже в демонстрационном сохранении.
#pragma once
#include "PosadkaStyle.h"

namespace PosadkaRail
{
struct PartEvent
{
    double At;
    PosadkaStyle::Action Action;
    int Arrow=-1;
};

struct PartsTour
{
    using Act=PosadkaStyle::Action;

    // Начинаем над капотом. Через фару и переднее колесо переходим на борт,
    // заканчиваем у спойлера и возвращаемся на исходный ракурс.
    static constexpr PartEvent Script[] = {
        {.85,Act::TogglePins}, {2.20,Act::None,3}, {3.40,Act::None,0},
        {4.90,Act::Open}, {6.30,Act::NextOption}, {7.70,Act::NextOption}, {9.00,Act::Close},
        {10.25,Act::None,3}, {11.50,Act::None,0},
        // Колесо → диск → каталог. На каждом уровне оставляем время на
        // перелёт и подпись. Три возврата ведут к той же метке на кузове.
        {12.90,Act::Open}, {14.35,Act::Open}, {15.50,Act::Open},
        {16.80,Act::NextOption}, {17.85,Act::NextOption},
        {19.25,Act::Close}, {20.50,Act::Close}, {21.75,Act::Close},
        {22.95,Act::None,0}, {24.35,Act::None,0}, {25.65,Act::None,2},
        {26.90,Act::None,0}, {28.20,Act::None,0}, {29.50,Act::None,2},
        {30.70,Act::None,2}, {32.10,Act::Open}, {33.60,Act::NextOption},
        {35.10,Act::Close}, {36.60,Act::TogglePins}
    };

    bool Running=false;
    double Elapsed=0;
    int Next=0;

    PartEvent Advance(double Dt)
    {
        if (Running)
        {
            Elapsed+=std::clamp(Dt,0.,.1);
            if (Elapsed+1.e-8>=Script[Next].At)
            {
                const auto E=Script[Next++];
                Running=Next<int(sizeof(Script)/sizeof(Script[0]));
                return E;
            }
        }
        return {0,Act::None};
    }
};
}
