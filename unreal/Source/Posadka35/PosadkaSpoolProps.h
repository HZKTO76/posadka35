// №78. Лежащий на столе транспорт МК. Плоскость деки XY, оси втулок +Z.
// Лента идёт от левой втулки к правой по нижнему краю окна.
#pragma once
#include "PosadkaSpoolRun.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaExpression.h"
#include <array>
#include <numbers>

namespace PosadkaSpool
{
using Site=PosadkaFirst::Point;
enum Prop {Room,Desk,Deck,Cell,SourceCard,VoiceLine,CueKey,Supply,TakeUp,Marker,Total};
inline constexpr double WheelX=57.,CentreY=22.,KeyX=46.,KeyZ=107.82;
inline constexpr double Step=2.13,LeftRadius=1.87,RightRadius=1.54;
inline float LocalTime(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double RunTime(const Take& V)
{
    // Вал выходит на 4,76 см/с за 0,32 с. После прослушивания инерция
    // выбирает ещё 0,76 см. Пауза в записи не останавливает мотор.
    constexpr double Ease=.32;
    const auto Accel=[](double T){return T<=0. ? 0.:T<Ease ? T*T/(2.*Ease):T-.5*Ease;};
    const double T=V.Now==Phase::Source ? V.T-4.7:V.Now==Phase::Listen ? .9+V.T:
        V.Now==Phase::After ? 4.9+V.T:V.Now==Phase::Review ? 6.:0.;
    return Accel(T)-Accel(T-4.9);
}
// До соприкосновения утопить клавишу нельзя. Такт ввода остаётся в Hit.
inline constexpr float Contact=.10f,Release=.37f;
inline double Press(const Take& V)
{
    if (!V.Caught || V.Now!=Phase::Listen || V.Hit<0.) return 0.;
    return PosadkaFace::Beat(float(V.T-V.Hit),Contact,.154f,.258f,Release);
}
inline double Pitch(const Take&,int){return 0.;}
inline double Turn(const Take& V,int I)
{
    if (I==Cell || I==SourceCard || I==VoiceLine) return -9.;
    if (I!=Supply && I!=TakeUp) return 0.;
    return -4.76*RunTime(V)*180./(std::numbers::pi*(I==Supply ? LeftRadius:RightRadius));
}
inline Site Place(const Take& V,int I)
{
    switch (I)
    {
    case Cell:case SourceCard:case VoiceLine:return {58.,-16.,100.434};
    case Supply:case TakeUp:return {WheelX,CentreY+(I==Supply ? -Step:Step),109.87};
    case CueKey:return {KeyX,CentreY,KeyZ-.36*Press(V)};
    case Marker:return {50.,CentreY,108.23};
    default:return {};
    }
}
inline bool Visible(const Take& V,int I)
{
    if (I==SourceCard || I==VoiceLine)
    {
        if (V.Now<Phase::Source || V.Now>Phase::After) return false;
        if (I==VoiceLine) return V.Pick==3;
        return V.Pick==2 || (V.Pick==1 && (!V.Recorded || V.Now>=Phase::Listen));
    }
    if (I==Marker) return V.Caught && V.Now>=Phase::Listen;
    return I>=0 && I<Total;
}
template<class Lamp> inline constexpr auto Lights()
{
    return std::array<Lamp,9>{{
        {{69.,-78.,246.},.31f,.56f,1.f,654.f,365.f,false},
        {{91.,89.,189.},1.f,.44f,.15f,413.f,272.f,false},
        {{-120.,18.,213.},.19f,.49f,1.f,566.f,262.f,false},
        {{-193.,-19.,221.},.17f,.23f,.38f,34.f,109.f,false},
        {{268.,24.,225.},.28f,.55f,1.f,649.f,312.f,false},
        {{61.,-18.,116.},.29f,.73f,1.f,2.31f,26.f,false},
        {{51.,22.,114.},.25f,.93f,.72f,1.44f,19.f,false},
        {{57.,24.,120.},1.f,.69f,.34f,3.8f,29.f,false},
        {{-29.,-167.,122.},1.f,.49f,.17f,222.f,249.f,false}
    }};
}
inline float Dimmer(const Take& V,int I)
{
    if (I==5) return Visible(V,SourceCard) || Visible(V,VoiceLine) ? .52f:0.f;
    if (I==6) return Visible(V,Marker) ? .88f:V.Window() ? .58f+.25f*float(std::sin(23.*V.T)):.031f;
    if (I==7) return V.Now==Phase::Listen || V.Now==Phase::Source ? 1.f:.31f;
    return 1.f;
}
}
