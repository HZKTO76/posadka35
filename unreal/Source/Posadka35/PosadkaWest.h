// №22. Движение по проверенному коридору с контролем тяги, тормоза,
// положения в полосе и сигналов. Расстояния и скорости в СИ.
#pragma once
#include "PosadkaWard.h"
#include <cmath>
#include <algorithm>

namespace PosadkaWest
{
// В сантиметрах от оси фургона. Край протектора должен уйти с плиты.
inline constexpr double HalfTrack=73.,HalfTread=10.,PlateStart=58.5;
inline constexpr double SafeOffset=(HalfTrack+HalfTread-PlateStart)*.01;
enum class Stage { Waiting, Loading, Roadway, Question, Reply, Finish };
struct View
{
    double X,Y,Z,Yaw,Grade,Bank;
};
inline const char* Line(int Pick,bool Second)
{
    if (Pick==1) return Second ? "А я думал, ты забыл.":"Я тут, брат. Давай вторую строчку.";
    if (Pick==2) return Second ? "Я за тебя боюсь, дурень.":"Хватит командовать. Молчи.";
    if (Pick==3) return Second ? "Второй ключ у меня.":"Пускай первый сгорит…";
    return "Брось меня у съезда. За тобой не поедут.";
}
struct Input
{
    bool Gas=false,Brake=false;
    int Side=0;
};
inline double Unit(double X){return std::clamp(X,0.,1.);}
inline double Ease(double X){return PosadkaWard::Rescue::Smooth(X);}
inline double Window(double T,double A,double B,double C,double D){return Ease((T-A)/(B-A))*Ease((D-T)/(D-C));}
inline double Approach(double Value,double Goal,double Limit){return Value+std::clamp(Goal-Value,-Limit,Limit);}
struct Escape
{
    Stage Now=Stage::Waiting;
    bool Ready=false,Near=false,InPlace=false,Hurt=false,Duet=false;
    bool Strapped=false,Loud=false,Siren=false;
    double Handle=-1.,Time=0.,Ride=0.,Debt=0.,At=0.,Speed=0.,Lane=0.,Steering=0.;
    double Shake=0.,Turn=0.,Limit=0.,Next=-1.,Stop=0.,End=0.;
    int Pick=0,Jolts=0,Avoided=0,Patch=0,Signal=0;
    bool Active() const {return Now!=Stage::Waiting;}
    bool Running() const {return Now==Stage::Roadway;}
    bool Moving() const {return Active() && Now!=Stage::Loading;}
    bool NeedHelp() const {return Now==Stage::Question && Time>=2.4-1.e-6;}
    bool CanSecure() const {return Now==Stage::Loading && Time>=1.1-1.e-6 && Time<4.2-1.e-6;}
    bool Quiet() const {return !Loud;}
    int Pass() const {return 8+int(Quiet())+2*int(Jolts==0)+4*int(Strapped);}
    double Remaining() const {return std::max(0.,Stop-At);}
    void Begin(bool Bruised,bool Song,double Distance)
    {
        *this={};
        Ready=Near=InPlace=true;
        Now=Stage::Loading;
        Hurt=Bruised;
        Duet=Song;
        End=Distance;
        Stop=End*.46;
    }
    void PressBelt(){if (CanSecure()) Strapped=true;}
    void Honk()
    {
        if (!Running()) return;
        Siren=!Siren;
        Loud=true;
    }
    bool Answer(int Option)
    {
        if (!NeedHelp() || Option<1 || Option>(Duet ? 3:2)) return false;
        Pick=Option;
        Now=Stage::Reply;
        Time=0.;
        return true;
    }
    void Halt()
    {
        Speed=Lane=Steering=Turn=Shake=Time=0.;
        Siren=false;
        Now=Pick ? Stage::Finish:Stage::Question;
    }
    // Один и тот же таймлайн для камеры, дверей, сумки и каталки.
    double LoadTime() const {return Now==Stage::Loading ? Time:Moving() ? 7.:0.;}
    double Door() const {return 100.*Window(LoadTime(),.08,1.12,4.80,5.39);}
    double Hoist() const {return Ease((LoadTime()-1.15)/1.22);}
    double Slide() const {return Ease((LoadTime()-2.37)/1.21);}
    double Bag() const {return Ease((LoadTime()-3.53)/.76);}
    double Ramp() const {return 1.-Ease((LoadTime()-3.91)/.69);}
    double Flash() const {return Siren ? std::fmod(Ride, .54):1.;}
    double LeftLight() const {const double S=Flash();return (S<.078 || (S>.122 && S<.20)) ? 1.:0.;}
    double RightLight() const {const double S=Flash()-.27;return ((S>=0 && S<.078) || (S>.122 && S<.20)) ? 1.:0.;}
};
}
