// Постановка у вокзала. Время и жесты не влияют на таймер ручника и сейв.
#pragma once
#include "PosadkaStory.h"

namespace PosadkaStory
{
struct PhoneTake
{
    float Lift=0,Seconds=0,Yaw=0,Pitch=-1,Pause=0,Idle=0,Turn=0;
    Hero Actor=Hero::Tsarev;
    bool Active=false,Shooting=false;

    static bool Seated(Stop Place)
    {
        return Place==Stop::Station || Place==Stop::Paint || Place==Stop::Square || Place==Stop::Garage;
    }
    static bool Seated(const Campaign& C)
    {
        return Seated(C.Place) || (C.Place==Stop::End && !C.Legacy && C.Mode==Phase::Scene &&
                                   (!C.Tragedy() || C.Time<12.));
    }
    float Raise() const { return Lift*Lift*(3.f-2.f*Lift); }
    bool Ready() const { return Active && Shooting && Lift>=1.f; }

    // Вызывается после шага истории. Никогда не отыгрываем второй спуск при
    // возврате к машине, подмене водителя или чтении контрольной точки.
    bool Tick(const Campaign& C,float Dt,float Horizontal,float Vertical)
    {
        const bool Fresh=!Active || Actor!=C.Partner();
        if (Fresh)
        {
            *this={};
            Actor=C.Partner();
            Active=true;
        }
        const float T=std::clamp(Dt,0.f,.1f);
        Seconds=std::fmod(Seconds+T,2512.f);
        // На площади пассажир отрывается от экрана и поворачивается к водителю.
        float Look=C.Place==Stop::Square && C.Framed() ? 1.f:0.f;
        if (C.Place==Stop::End && C.Mode==Phase::Scene && !C.Legacy)
        {
            // Проверка записи глазами, взгляд на друга перед ответом.
            // В секретной версии пассажир ловит второй стук, в трагической
            // отворачивается к стеклу до ухода камеры из салона.
            if (C.Time<3.6) Look=C.Live ? .22f:1.f;
            else if (C.Time<7.5) Look=C.Final==Ending::SecondTake ? .58f:.06f;
            // В конце спасения Утюг на скреже смотрит на друга. Слушая
            // Каспера, пассажир опускает взгляд к телефону. Царёв решает,
            // кого посадить в первый ряд, прежде чем ищет взгляд Утюга.
            else if (C.WitnessStopsLive() && C.Time>=20.)
            {
                const bool Answer=C.Time>=(Actor==Hero::Tsarev ? 28.18:28.52);
                const bool Scrape=C.Time>=20.94 && C.Time<24.;
                Look=Answer || Scrape ? 1.f:.18f;
            }
            else if (C.Tragedy()) Look=C.Time<10.9 ? 1.f:.12f;
            else Look=C.Time<12. || C.Time>=24. ? 1.f:.24f;
        }
        const bool Turning=Look!=Turn;
        Turn+=std::clamp(Look-Turn,-T/.64f,T/.64f);
        const bool Before=Shooting;
        Shooting=C.Mode==Phase::Brake;
        if (Before && !Shooting && C.Caught) Pause=.42f;
        const float Previous=Lift;
        if (Shooting)
        {
            // К сигналу на 0,60 с аппарат уже поднят и стабилизирован.
            Lift=std::min(1.f,Lift+T/.46f);
            const auto Follow=[T](float From,float To)
            {
                return From+std::clamp(To-From,-90.f*T,90.f*T);
            };
            Yaw=Follow(Yaw,std::clamp(Horizontal,-18.f,18.f));
            Pitch=Follow(Pitch,std::clamp(Vertical,-6.f,8.f));
        }
        else
        {
            const float Waiting=std::min(T,Pause);
            Pause-=Waiting;
            Lift=std::max(0.f,Lift-(T-Waiting)/.72f);
        }
        // В покое достаточно 24 обновлений мимики в секунду.
        Idle+=T;
        const bool Change=Fresh || Turning || Before || Shooting || Previous>0;
        if (!Change && Idle<1.f/24.f) return false;
        Idle=Change ? 0.f:std::fmod(Idle,1.f/24.f);
        return true;
    }
};
}
