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
    bool Active=false;

    bool Here(const PosadkaStory::Campaign& C) const
    {
        using namespace PosadkaStory;
        return Active && C.Mode==Phase::Travel && C.Lead==Driver && C.Place==Destination &&
            (Destination==Stop::Station || (C.StationDriver==Driver && C.Caught==(Destination==Stop::Square)));
    }
public:
    // До Advance ещё есть часы сигнала и выдержки. После него уже известен
    // маршрут. Передаём предыдущий кадр только при выходе из съёмки.
    void Tick(const PosadkaStory::Campaign& C,const PosadkaStory::Input& In,double Dt,const Cue* Previous)
    {
        using namespace PosadkaStory;
        if (In.Skip) { Active=false; return; }
        if (Previous)
        {
            From=*Previous;
            Driver=C.Lead;
            Destination=C.Place;
            Active=C.Place==Stop::Station || C.Place==Stop::Paint || C.Place==Stop::Square;
            Age=0;
            Look=1.f;
        }
        else if (Active) Age+=float(std::clamp(Dt,0.,.1));
        if (Age>=1.1f || !Here(C)) { Active=false; return; }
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
