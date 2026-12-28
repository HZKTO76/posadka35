// Свет в Харовске. Оси исходной карты — восток/юг, после экспорта +X на юг, +Y на запад.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace PosadkaWeather
{
enum class Phase { Day, Sunset, Blue, Night, Dawn };
inline constexpr std::array<int,5> Minutes = {780,1217,1240,30,387};
inline constexpr double Rad=3.14159265358979323846/180.;

inline double Smooth(double From,double To,double Value)
{
    const double X=std::clamp((Value-From)/(To-From),0.,1.);
    return X*X*(3.-2.*X);
}
struct Lighting
{
    double Hour, Elevation, Azimuth, SunLux;
    std::array<double,3> SunColor;
    double Sky, MoonLux, Fog, Wet, Lamps;
    bool Headlights;
    int Clock() const { return int(std::lround(Hour*60.))%1440; }
};

// Харовск, 7 апреля 2005. На эту дату московское летнее время UTC+4.
// Параметры суточного хода и источники контрольных точек в Docs/Sun.md.
inline Lighting Sample(double Hour,double Wet)
{
    constexpr double Lat=59.95*Rad, Lon=40.2, Meridian=4.*15.;
    Hour-=24.*std::floor(Hour/24.);
    Wet=std::clamp(Wet,0.,1.);
    // Интерполируем склонение и уравнение времени между местными полуночами.
    // После окончания сумерек плавно возвращаем их к началу тех же суток.
    // Часовой угол продолжает расти, поэтому тени не скачут в полночь.
    const double Fraction=Hour/24.-Smooth(22.,24.,Hour);
    const double Decl=(6.721043437+Fraction*(7.096772886-6.721043437))*Rad;
    const double EqMinutes=-2.276503834+Fraction*(-1.997161993+2.276503834);
    const double Angle=(15.*(Hour-12.)+Lon-Meridian+EqMinutes/4.)*Rad;
    const double Elevation=std::asin(std::sin(Lat)*std::sin(Decl)+std::cos(Lat)*std::cos(Decl)*std::cos(Angle))/Rad;
    const double Azimuth=180.+std::atan2(std::sin(Angle),std::cos(Angle)*std::sin(Lat)-std::tan(Decl)*std::cos(Lat))/Rad;
    // В сумерках освещён верхний слой атмосферы, землю затеняет сама планета.
    const double High=Smooth(0.,36.,Elevation), Bright=Smooth(-10.,2.,Elevation);
    const double Cool=Smooth(-1.,24.,Elevation), Evening=1.-Smooth(-4.,2.,Elevation);
    const double Fill=Smooth(-11.,1.,Elevation);
    const double Sun=(61000.*High+4000.*Bright)*(1.-.16*Wet);
    const double Haze=.0055+.007*(1.-High)+Wet*(.008+.009*Evening);
    return {Hour,Elevation,Azimuth,Sun,{1.,.57+.345*Cool,.29+.53*Cool},
            .30+.70*Fill,.25*(1.-Smooth(-12.,-4.,Elevation)),Haze,Wet,
            1.-Smooth(-3.,2.5,Elevation), Elevation<3.5};
}

// Диапазон гистограммы адаптации камеры в EV100. Солнце на асфальте,
// фары в темноте и белый кузов в боксе не должны сами определять экспозицию.
struct Exposure
{
    float MinEV, MaxEV, Bias, Saturation, Contrast, Bloom;
};
inline Exposure Meter(const Lighting& Sky,bool Garage)
{
    if (Garage) return {4.6f,7.6f,-.30f,.94f,1.055f,.28f};
    const double Day=Smooth(-9.,12.,Sky.Elevation);
    const double Rain=Sky.Wet;
    return {float(-5.+10.*Day),float(6.+11.*Day),
        float(-.36+.51*Day+.10*Rain),float(.965+.025*Day-.035*Rain),
        float(1.008+.027*Day),float(.29-.14*Day+.035*Rain)};
}

// Независимые переходы. Новое нажатие во время смены начинает переход
// с текущего состояния, а не с ещё не достигнутого значения.
struct Blend
{
    double Start=0., End=0., T=0., Duration=0.;
    double Value() const { return T>=Duration ? End : Start+(End-Start)*Smooth(0.,Duration,T); }
    void Reset(double V) { Start=End=V; T=Duration=0.; }
    void Move(double V,double Seconds) { Start=Value(); End=V; T=0.; Duration=Seconds; }
    bool Tick(double Dt)
    {
        if (T>=Duration || !(Dt>0.)) return false;
        T=std::min(T+Dt,Duration);
        return true;
    }
};

struct Climate
{
    Phase Target=Phase::Day;
    Blend Hours, Film, Rain;
    Climate() { Reset(Phase::Day,false); }
    void Reset(Phase P,bool Wet,bool Showers=false)
    {
        Target=P;
        Hours.Reset(Minutes[int(P)]/60.);
        Film.Reset(Wet || Showers ? 1. : 0.);
        Rain.Reset(Showers ? 1. : 0.);
    }
    void Select(Phase P)
    {
        Target=P;
        const double H=Hours.Value();
        const double Delta=std::remainder(Minutes[int(P)]/60.-H,24.);
        Hours.Reset(H-24.*std::floor(H/24.));
        Hours.Move(Hours.End+Delta,2.5+.46*std::abs(Delta));
    }
    void Next() { Select(Phase((int(Target)+1)%int(Minutes.size()))); }
    void ToggleNight() { Select(Target==Phase::Night ? Phase::Day : Phase::Night); }
    // После ливня асфальт ещё мокрый. B позволяет отдельно высушить дорогу.
    void ToggleRain()
    {
        const bool Start=Rain.End==0.;
        Rain.Move(Start ? 1. : 0.,Start?2.3:1.8);
        if (Start && Film.End<1.) Film.Move(1.,7.);
    }
    void ToggleWet()
    {
        if (Rain.End>0.) ToggleRain();
        Film.Move(Film.End==0. ? 1. : 0.,3.8);
    }
    bool Tick(double Dt)
    {
        const bool Clock=Hours.Tick(Dt);
        const bool Surface=Film.Tick(Dt);
        return Rain.Tick(Dt) || Surface || Clock;
    }
    Lighting Read() const { return Sample(Hours.Value(),Film.Value()); }
};
}
