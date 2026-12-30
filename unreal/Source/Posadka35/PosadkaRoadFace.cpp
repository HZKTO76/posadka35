// Живая реакция в дороге. Слуховой сигнал прокола слабее удара.
// Плавающая частота отрисовки не меняет часы реакции и силу события.
#include "PosadkaRoadFace.h"
#include "PosadkaDynamics.h"
#include "PosadkaExpression.h"

namespace PosadkaFace
{
void RoadFace::Step(const PosadkaDrive::State& Drive)
{
    constexpr float Dt=float(PosadkaDrive::StepTime);
    const float Speed=float(std::hypot(Drive.Vx,Drive.Vy));
    const float Forward=float(Drive.Forward());
    const float Decel=Drive.Braking ? float(Drive.AxleAcceleration)*(Forward<0 ? 1.f:-1.f):0.f;
    // Не реагируем на обычную парковку и поворот руля стоя.
    const float Effort=Ramp(Speed,3.f,9.f)*std::max(Ramp(Decel,3.8f,8.8f),
        .78f*Ramp(std::abs(Forward*float(Drive.YawRate)),4.6f,9.2f));
    Brace+=std::clamp(Effort-Brace,-Dt/.56f,Dt/.17f);
    Age=std::min(2.f,Age+Dt);
    if (Age>=1.42f) Shock=0;
    if (Ready)
    {
        const float DeltaV=float(std::hypot(Drive.Vx-VX,Drive.Vy-VY));
        // Изменение скорости за один шаг, м/с. Обе оси проходят шипы
        // по очереди. Не перезапускаем моргание на второй паре колёс.
        const float Burst=(Drive.Tyres.Mask & ~Punctures) ? .53f*Ramp(Speed,2.f,14.f):0.f;
        const float Roll=Drive.Tyres.Overturned && !Inverted ? 1.f:0.f;
        const float Event=std::max({Burst,Roll,Ramp(DeltaV,1.f,6.4f)});
        if (Event>.05f && (Age>.42f || Event>Shock+.22f))
        {
            Shock=Event;
            Age=0;
        }
    }
    Ready=true;
    VX=Drive.Vx;
    VY=Drive.Vy;
    Punctures=Drive.Tyres.Mask;
    Inverted=Drive.Tyres.Overturned;
}

void RoadFace::Blend(Cue& Face,bool Passenger,bool Utug) const
{
    if (!Active()) return;
    const float T=Age-(Passenger ? .055f:.0f)-(Utug ? .017f:0.f);
    const float Blink=Shock*Beat(T,.028f,.066f,.10f,.204f);
    const float Flinch=Shock*Beat(T,.04f,.155f,.34f,1.34f);
    const float Alarm=Shock*Beat(T,.14f,.24f,.39f,.78f);
    const float Guard=Brace*(Passenger ? .32f:.42f);
    const float Strain=std::max(Guard,Flinch);
    if (Strain>0)
    {
        // Пассажир вскидывает брови. Водитель остаётся сосредоточенным
        // на дороге. Реплика и направление взгляда не меняются.
        Face.Smile*=1.f-Strain;
        Face.Tension=std::max(Face.Tension,Strain*(Utug ? .82f:.95f));
        const float Brow=(Passenger ? .98f:.25f)*Alarm-(Passenger ? .38f:.76f)*Strain;
        Face.Brow=std::clamp(Face.Brow*(1-Strain)+Brow,-1.f,1.f);
    }
    const float Eyes=std::max(Blink,.24f*Strain);
    Face.Squint+=(1-Face.Squint)*Eyes;
}
}
