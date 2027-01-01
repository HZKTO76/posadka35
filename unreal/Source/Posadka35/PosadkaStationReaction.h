// «Два ключа». Реакция водителя, общая для съёмки с места и с хода.
// Время и последняя поза живут только в текущем дубле, вне Campaign.
#pragma once
#include "PosadkaExpression.h"
#include "PosadkaStory.h"

namespace PosadkaFace
{
class StationReaction
{
    Cue From;
    PosadkaStory::Hero Driver{};
    PosadkaStory::Stop Destination{};
    float Age=0,Look=0;
    bool Active=false,OnBrake=false;
    double Reach=0.;

    static bool MovingShot(const PosadkaStory::Campaign& C)
    {
        using namespace PosadkaStory;
        return C.Mode==Phase::Brake && C.Place==Stop::Station && !C.Tripod;
    }

    bool Here(const PosadkaStory::Campaign& C) const
    {
        using namespace PosadkaStory;
        return Active && C.Mode==Phase::Travel && C.Lead==Driver && C.Place==Destination &&
            (Destination==Stop::Station || (C.StationDriver==Driver && C.Caught==(Destination==Stop::Square)));
    }
public:
    // Линейный ход руки. Кривую движения задаёт сама поза.
    float Hand(const PosadkaStory::Campaign& C) const
    {
        if (OnBrake) return MovingShot(C) && Driver==C.Lead && C.Brake.Time>0. ? float(Reach):0.f;
        return Here(C) ? float(Reach):0.f;
    }

    // До Advance ещё есть часы сигнала и выдержки. После него уже известен
    // маршрут. Передаём предыдущий кадр только при выходе из съёмки.
    void Tick(const PosadkaStory::Campaign& C,const PosadkaStory::Input& In,double Dt,const Cue* Previous)
    {
        using namespace PosadkaStory;
        if (In.Skip) { Active=OnBrake=false; Reach=0.; return; }
        const double Step=std::isfinite(Dt) ? std::clamp(Dt,0.,.1):0.;
        const bool Utug=C.Lead==Hero::Utyug;
        const double Back=Step/(Utug ? .59:.53);
        if (MovingShot(C))
        {
            // Физический ручник работает и до сигнала. При коротком
            // нажатии возвращаемся с достигнутой точки без полного взмаха.
            if (!OnBrake || C.Lead!=Driver || C.Brake.Time==0.) Reach=0.;
            Driver=C.Lead;
            Active=false;
            OnBrake=true;
            if (C.Brake.Time>0.)
                Reach=std::clamp(Reach+(In.Handbrake ? Step/(Utug ? .43:.40):-Back),0.,1.);
            return;
        }
        // В кадре смены фазы часы ручника уже сброшены. Сохраняем
        // положение кисти и со следующего шага ведём её обратно к рулю.
        if (Previous)
        {
            if (!OnBrake || C.Lead!=Driver || C.Place==Stop::Station) Reach=0.;
            From=*Previous;
            Driver=C.Lead;
            Destination=C.Place;
            Active=C.Place==Stop::Station || C.Place==Stop::Paint || C.Place==Stop::Square;
            Age=0;
            Look=1.f;
        }
        else if (Active)
        {
            Age+=float(Step);
            Reach=std::max(0.,Reach-Back);
        }
        OnBrake=false;
        if (Age>=1.1f || !Here(C)) { Active=false; Reach=0.; return; }
        // Только после фактической остановки. Разгон уводит глаза обратно
        // на дорогу. Новая остановка не повторяет этот взгляд.
        if (!(In.SpeedKmh>=0. && In.SpeedKmh<1.))
            Look=std::max(0.f,Look-12.f*float(std::clamp(Dt,0.,.1)));
    }

    Cue Apply(const PosadkaStory::Campaign& C,Cue Line) const
    {
        if (!Here(C)) return Line;
        using namespace PosadkaStory;
        const bool Utug=Driver==Hero::Utyug;
        const bool Got=Destination==Stop::Square;
        const float T=Age-(Utug ? .038f:0.f);
        const float Hold=1.f-Ramp(T,.025f,.46f);
        const float Check=Got ? Beat(T,.072f,.196f,.315f,.55f)*Look:0.f;
        const float Relief=Got ? Beat(T,.18f,.39f,.52f,1.02f):0.f;
        const float Miss=Destination==Stop::Paint ? Beat(T,.09f,.34f,.46f,1.05f):0.f;
        // При отмене на месте затухает только исходная поза. Слова
        // напарника и артикуляция самого водителя идут по своим часам.
        // Глаза обгоняют поворот головы и первыми возвращаются к дороге.
        const float Follow=Got ? Beat(T,.16f,.40f,.48f,.79f)*Look:0.f;
        const float Nod=Got ? Beat(T,.24f,.44f,.47f,.71f)*Look:0.f;
        Line.DriverYaw=(Utug ? 8.f:10.f)*Follow;
        Line.DriverPitch=-2.9f*Nod-3.5f*Miss;
        Line.Glance+=.173f*Check-.082f*Follow;
        Line.Pitch+=-.048f*Check+.027f*Nod+.046f*Miss;
        Line.Brow=std::clamp(Line.Brow*(1.f-Hold)+From.Brow*Hold+
            (Utug ? .32f:.24f)*Relief-.39f*Miss,-1.f,1.f);
        Line.Tension=std::max(Line.Tension,From.Tension*Hold+(Utug ? .34f:.46f)*Miss);
        Line.Squint=std::max(Line.Squint,From.Squint*Hold+.19f*Miss+.07f*Relief);
        Line.Downturn=std::max(Line.Downturn,(Utug ? .70f:.32f)*Miss);
        return Line;
    }
};
}
