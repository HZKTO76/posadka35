// Фильтр повторных сообщений Sweep и ДПС об одном контакте.
// Время в секундах симуляции, точки и нормали в локальной системе Soft.
#pragma once

#include "PosadkaPair.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaImpact
{
class History
{
    struct Entry
    {
        unsigned Key=0;
        PosadkaSoft::Vec Point,Normal;
        double Speed=0.,Remaining=0.,HalfHeight=0.;
    };
    std::array<Entry,8> Recent{};
public:
    void Step(double Dt)
    {
        if (!(Dt>0.)) return;
        for (auto& E:Recent)
            if (E.Remaining>0.) E.Remaining-=Dt;
    }
    bool AcceptPair(unsigned Key,const PosadkaPair::Contact& Pair)
    {
        // После распределения импульса скорости обоих кузовов могут
        // остаться ниже порога деформации. Не занимаем тогда интервал.
        return Pair.Width>0. && (Pair.Player.Speed>=1.5 || Pair.Other.Speed>=1.5) &&
            Accept(Key,Pair.Player.Point,Pair.Player.Normal,Pair.Closing);
    }
    bool Accept(unsigned Key,PosadkaSoft::Vec Point,PosadkaSoft::Vec Normal,double Speed,double HalfHeight=0.)
    {
        if (!(Speed>=1.5 && Speed<1000. && std::isfinite(HalfHeight) && HalfHeight>=0. && Point.Squared()<36. &&
              Normal.Squared()>.99 && Normal.Squared()<1.01)) return false;
        Entry* Slot=&Recent.front();
        for (auto& E:Recent)
        {
            if (E.Remaining<Slot->Remaining) Slot=&E;
            // Другой участник, другая грань или более сильное сближение
            // после нового импульса должны пройти даже на том же шаге.
            if (E.Remaining<=0. || E.Key!=Key || E.Normal.Dot(Normal)<.85 ||
                (E.Point-Point).Squared()>.55*.55) continue;
            if (HalfHeight>0. && E.HalfHeight>0. && std::abs(E.Point.Y-Point.Y)>HalfHeight+E.HalfHeight) continue;
            if (Speed<=E.Speed+std::max(1.5,.25*E.Speed)) return false;
            Slot=&E;
            break;
        }
        *Slot={Key,Point,Normal,Speed,.085,HalfHeight};
        return true;
    }
};
}
