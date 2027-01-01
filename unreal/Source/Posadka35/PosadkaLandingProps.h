// №89. Общие точки монтажа в см UE. Доски кончаются на X=0, уровень воды −37.
// Круг, леер, руки и камеры вычисляются из одних и тех же моментов броска.
#pragma once
#include "PosadkaLandingRun.h"
#include "PosadkaRoccoDogPose.h"
#include "PosadkaExpression.h"
#include "PosadkaFirstCamera.h"
#include <array>

namespace PosadkaLanding
{
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
namespace Hound=PosadkaRocco::Dog;

enum Piece
{
    Deck,Goods,Gate,Broken,Slipway,Surface,Bank,Sky,Launch,
    Ring,Spume,WaveDog,WaveMan,Shoulders,Cap,ReachArm,HurtArm,Boots,Collar,
    Rope0,Rope1,Rope2,Rope3,Rope4,Rope5,Rope6,Rope7,RopeEnd,
    DogBase,Total=DogBase+Hound::Count
};
inline constexpr double WaterZ=-37.,Release=.48,Splash=1.36,GripTime=2.18,DropTime=5.9;
inline constexpr double Rad=std::numbers::pi/180.;
inline double Blend(double T,double A,double B)
{
    const double U=std::clamp((T-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}
inline double Window(double T,double A,double B,double C,double D)
{
    return Blend(T,A,B)*(1.-Blend(T,C,D));
}
inline Point Lerp(Point A,Point B,double U)
{
    return {A.X+(B.X-A.X)*U,A.Y+(B.Y-A.Y)*U,A.Z+(B.Z-A.Z)*U};
}
inline float Slot(const Take& V){return float(std::clamp(V.T-Seconds*V.Part(),0.,Seconds));}
inline double Rescue(const Take& V)
{
    return V.Now==Phase::Review ? 15.:V.Now==Phase::Pull ? V.T:0.;
}
inline bool LostDeck(const Take& V){return V.Now>Phase::Found || (V.Now==Phase::Found && V.T>=5.44);}
inline bool SavesDog(const Take& V){return V.Pick==2 || V.Pick==3;}
inline bool SavesMan(const Take& V){return V.Pick==1 || V.Pick==3;}
inline double Haul(const Take& V){return Blend(Rescue(V),2.55,7.6);}
inline double Bob(const Take& V){return .84*std::sin(2.95*V.Clock)+.46*std::sin(5.07*V.Clock);}
inline double Progress(const Take& V)
{
    if (V.Now<Phase::Trail) return 0.;
    if (V.Now<=Phase::Found) return V.Metres;
    return 7.5;
}
inline double Approach(const Take& V)
{
    return V.Now>Phase::Distress ? 1.:V.Now==Phase::Distress ? Blend(V.T,.2,2.87):0.;
}
inline double Steps(const Take& V)
{
    const double Metres=Progress(V);
    const double Along=100.*std::min(Metres,7.5);
    return Along;
}
// Смягчённые переходы от горизонтального настила к наклонному трапу.
// Высота задней и передней опоры задаёт наклон корпуса при выходе из воды.
inline double Drop(double X)
{
    if (X<=0.) return 0.;
    if (X<40.) return X*X/160.;
    if (X<=180.) return .5*(X-20.);
    if (X<220.) return 90.-(220.-X)*(220.-X)/160.;
    return 90.;
}

struct Trace
{
    Point At;
    double Heading,Slope,Stride,Walk,Swim,Fear,Listen,Look;
};
inline Trace Path(const Take& V)
{
    const double T=Rescue(V),D=Steps(V);
    if (!LostDeck(V))
    {
        const double Move=V.Now==Phase::Trail ? std::min(1.,std::abs(double(V.Speed))*2.5):0.;
        const double Sniff=V.Now==Phase::Found ? Window(V.T,.03,.84,2.01,2.87):0.;
        const double Turn=V.Now==Phase::Entry ? 28.*Window(V.T,.01,.54,2.89,4.04):0.;
        return {{-980.+D,79.,0.},0.,0.,D,Move*Blend(D,750.,731.),0.,.62*Sniff,
                (1.-Sniff)*(.86-.51*Move),Turn+8.*std::sin(2.83*V.Clock)*Sniff};
    }
    const double Drift=V.Now==Phase::Found ? Blend(V.T,DropTime,10.73):1.;
    const double Miss=V.Pick==1 ? Blend(T,1.81,11.54):0.;
    const double Home=SavesDog(V) ? Blend(T,7.38,10.71):0.;
    const double Tow=SavesDog(V) ? (V.Pick==3 ? Blend(T,3.62,7.45):Haul(V)):0.;
    const double X=242.+96.*Drift+411.*Miss-101.*Tow-(V.Pick==3 ? 325.1:318.)*Home;
    const double Y=98.+30.*Drift+232.*Miss;
    const double Swim=Blend(X,174.,232.);
    const double W=Home*(1.-Home)*4.;
    const double Attention=V.Pick==3 ? Blend(T,V.Signal==3 ? 1.75:3.14,4.3):0.;
    const double Shake=V.Pick==2 ? Blend(T,10.7,12.69):0.;
    // После подъёма Рокко поворачивается обратно к реке. Расстояние
    // даёт опорную фазу, поэтому пауза не сдвигает стоящую лапу.
    const double Front=Drop(X-24.),Back=Drop(X+24.);
    const double Grade=std::atan2(Back-Front,48.)/Rad;
    const double Pitch=(1.-Swim)*Grade;
    const double H=-.5*(Front+Back)+Swim*(Bob(V)+.97*std::sin(V.Clock*7.36));
    const double Shiver=Window(T,10.72,10.92,11.52,11.88);
    return {{X,Y,H},180.-180.*Shake,Pitch,237.-X+Shake*45.,
            std::min(1.,W*3.5+3.86*Shake*(1.-Shake)),Swim,.15*Swim,
            Swim*(.36+.23*Attention)+.67*Shake,Shiver*23.*std::sin(T*29.)+6.8*Shake};
}

// Гребок передней лапой проходит глубже и длиннее заднего. Сохраняем
// длины звеньев. Конец каждой кости вычисляем от уже повёрнутой предыдущей.
inline Hound::Transform StrokePose(const Trace& P,double Clock,int I)
{
    using namespace Hound;
    auto Rest=Pose(I,Clock,P.Stride,P.Walk,P.Fear,P.Listen,P.Look);
    if (I<ArmL || P.Swim<=0.) return Rest;
    const bool Rear=I>=ThighL;
    const int Base=Rear ? (I>=ThighR ? ThighR:ThighL):(I>=ArmR ? ArmR:ArmL);
    const double Cycle=Clock*8.3+(Motion::Joint[Base].Y<0. ? 0.:std::numbers::pi)+(Rear ? 2.18:0.);
    const double Power=std::sin(Cycle),Curl=std::cos(Cycle);
    const auto Bend=[&](int K)
    {
        if (K==Base) return Rear ? -23.+29.*Power:36.+44.*Power;
        if (K==Base+1) return Rear ? -18.+24.*Power-26.*Curl:9.+47.*Power-32.*Curl;
        if (Rear && K==Base+2) return -12.+29.*Power-11.*Curl;
        return -27.+46.*Power-19.*Curl;
    };
    auto Limb=Pose(Base,Clock,P.Stride,P.Walk,P.Fear,P.Listen,P.Look);
    for (int K=Base;K<=I;++K)
    {
        const auto A=K==Base ? Limb:Pose(K,Clock,P.Stride,P.Walk,P.Fear,P.Listen,P.Look);
        Limb.Pitch=A.Pitch+(Bend(K)-A.Pitch)*P.Swim;
        Limb.Yaw=A.Yaw*(1.-P.Swim);
        if (K<I) Limb.At=Motion::Attach(Limb,Motion::Joint[K],Motion::Joint[K+1]);
    }
    return Limb;
}
inline Hound::Transform BodyPart(const Take& V,int I)
{
    const auto P=Path(V);
    const auto Bone=StrokePose(P,V.Clock,I);
    const auto At=Hound::Motion::Attach({P.At,P.Heading,P.Slope},{},Bone.At);
    return {At,P.Heading+Bone.Yaw,P.Slope+Bone.Pitch};
}
inline Point Bite(const Take& V)
{
    const auto Head=BodyPart(V,Hound::Head);
    return Hound::Motion::Attach(Head,{},Point{20.86,0.,-3.57});
}

struct Actor
{
    Point P;
    double Yaw=0.,Pitch=0.;
};
inline Point Mount(Actor A,Point B)
{
    return Hound::Motion::Attach({A.P,A.Yaw,A.Pitch},{},B);
}
inline Actor Captain(const Take& V)
{
    const double T=Rescue(V);
    const double Slip=V.Pick==2 ? Blend(T,1.64,10.29):0.;
    const double Tow=SavesMan(V) ? Haul(V):0.;
    const double Turn=SavesMan(V) ? Blend(T,7.4,8.28):0.;
    const double Rise=SavesMan(V) ? Blend(T,8.18,9.42):0.;
    const double Over=SavesMan(V) ? Blend(T,9.43,10.79):0.;
    const double Z=WaterZ+3.9+Bob(V)+1.48*std::sin(V.Clock*3.17);
    const double Low=467.-345.*Tow-54.*Turn;
    return {{Low+(19.-Low)*Rise-61.38*std::sin(77.*Over*Rad)+378.*Slip,
             -46.+47.*Turn-174.*Slip,Z+(54.-Z)*Rise-30.*Over},180.,-77.*Over};
}
inline Actor Seafarer(const Take& V,int I)
{
    const double T=Rescue(V),C=V.Clock;
    const auto Q=Captain(V);
    const double Catch=SavesMan(V) ? Blend(T,1.32,GripTime):0.;
    const double Ladder=SavesMan(V) ? Blend(T,7.48,8.28):0.;
    const double Chest=SavesMan(V) ? Blend(T,8.37,9.26):0.;
    const double Decked=SavesMan(V) ? Blend(T,9.43,10.79):0.;
    switch (I)
    {
    case Cap:return {Mount(Q,{0.,0.,7.}),Q.Yaw+12.*std::sin(C*1.87)*(1.-Ladder)+57.*Decked,
                     7.+3.2*std::sin(C*3.4)-18.*Decked};
    case ReachArm:return {Mount(Q,{0.,-17.,0.}),Q.Yaw,
        (-16.+19.*std::sin(C*3.6))*(1.-Catch)+2.*Catch+7.*Ladder-39.*Chest+14.*Decked};
    case HurtArm:return {Mount(Q,{0.,17.,0.}),Q.Yaw-7.,-63.+4.*std::sin(C*2.13)+39.*Decked};
    case Boots:return {Mount(Q,{0.,0.,-63.}),Q.Yaw,0.};
    default:return Q;
    }
}
inline double AimMove(const Take& V)
{
    return V.Now==Phase::Aim ? .5+.5*std::cos(V.Cycle()*2.*std::numbers::pi/3.):0.;
}
inline Point Hoop(const Take& V)
{
    const double T=Rescue(V);
    const double Draw=Window(T,0.,.21,.22,Release),Swing=Blend(T,.22,Release);
    constexpr Point From{30.,-25.,117.};
    if (T<=Release)
    {
        const double Aim=AimMove(V);
        return Lerp({14.-11.*Draw,-34.+16.*Draw+3.*Aim,111.-9.*Draw+2.*Aim},From,Swing);
    }
    const auto Q=Captain(V);
    const bool ToDog=V.Pick==2;
    const auto Mouth=Bite(V);
    const Point Land=ToDog ? Point{241.,128.,WaterZ}:Point{391.,-29.,WaterZ};
    if (T<Splash)
    {
        constexpr double Flight=Splash-Release;
        const double D=T-Release;
        const double Up=(WaterZ-From.Z+.5*981.*Flight*Flight)/Flight;
        auto Air=Lerp(From,Land,D/Flight);
        Air.Z=From.Z+D*(Up-.5*981.*D);
        return Air;
    }
    const double Free=ToDog ? Blend(T,7.27,8.43):Blend(T,7.45,8.63);
    Point Held=ToDog ? Point{Mouth.X-37.3,Mouth.Y,Mouth.Z-5.26}:
                       Point{Q.P.X-76.,Q.P.Y+17.,WaterZ+2.47+Bob(V)};
    Held=Lerp(Land,Held,Blend(T,Splash,GripTime));
    const Point Drift{64.+3.12*std::cos(V.Clock),ToDog ? 50.:-126.,WaterZ+1.8+Bob(V)};
    return Lerp(Held,Drift,Free);
}
inline double Tilt(const Take& V)
{
    const double T=Rescue(V);
    return 6.*Window(T,.21,.44,.54,Splash)+
        (V.Pick==2 ? 8.*Window(T,Splash,GripTime,7.27,8.43):0.);
}
inline Point LeftHand(const Take& V)
{
    const double T=Rescue(V);
    const double Pull=Window(T,2.41,2.71,7.09,7.63);
    return {-18.+12.*Pull*std::sin(T*5.3),-72.,108.+5.*Pull*std::sin(T*5.3+.68)};
}
inline Point CordBase(const Take& V)
{
    return Lerp(LeftHand(V),{-16.,-113.,23.},Blend(Rescue(V),7.53,8.29));
}
inline double LineLength(int I)
{
    return 2.25*(1<<std::max(0,int(Rope7)-I));
}
inline Actor Cable(const Take& V,int I,bool& Show)
{
    const auto Grip=CordBase(V);
    const Point End=Mount({Hoop(V),0.,Tilt(V)},{-20.5,-20.5,1.});
    const Point D{End.X-Grip.X,End.Y-Grip.Y,End.Z-Grip.Z};
    const double R=std::hypot(D.X,D.Y,D.Z);
    const double L=LineLength(I),Begin=R-std::fmod(R,2.*L);
    Show=I==RopeEnd || R>=Begin+L;
    return {Lerp(Grip,End,(I==RopeEnd ? R-L:Begin)/R),std::atan2(D.Y,D.X)/Rad,
            std::atan2(D.Z,std::hypot(D.X,D.Y))/Rad};
}
inline double WakeAt(const Take& V)
{
    return V.Now==Phase::Found ? V.T-DropTime:V.Now==Phase::Pull ? V.T-Splash:-1.;
}
inline bool ActorVisible(const Take& V,bool Friend){return Friend || V.Now>=Phase::Distress;}
inline bool Visible(const Take& V,int I)
{
    if (I<0 || I>=Total) return false;
    const double T=Rescue(V);
    if (I==Goods) return V.Now<=Phase::Trail || (V.Now==Phase::Found && V.T<3.);
    if (I==Gate) return !LostDeck(V);
    if (I==Broken || I==Slipway) return LostDeck(V);
    if (I==Launch) return V.Crew;
    if (I==Ring) return V.Now>=Phase::Distress;
    if (I==Spume) return WakeAt(V)>=0. && WakeAt(V)<.62;
    if (I==WaveDog) return LostDeck(V) && Path(V).Swim>.52 && !(V.Pick==1 && T>11.);
    if (I==WaveMan || (I>=Shoulders && I<=Boots))
        return LostDeck(V) && !(V.Pick==2 && T>10.4) && (I!=WaveMan || T<8.57);
    if (I==Collar) return V.Pick==1 && T>11.6;
    if (I>=Rope0 && I<=RopeEnd)
    {
        bool Show=false;
        Cable(V,I,Show);
        return V.Now>=Phase::Distress && Show;
    }
    if (I>=DogBase) return !(V.Pick==1 && T>11.);
    return true;
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    if (I>=DogBase && I<Total)
    {
        const auto A=BodyPart(V,I-DogBase);
        return {A.At,A.Yaw,A.Pitch};
    }
    if (I>=Rope0 && I<=RopeEnd)
    {
        bool Show=false;
        const auto A=Cable(V,I,Show);
        return {A.P,A.Yaw,A.Pitch};
    }
    if (I>=Shoulders && I<=Boots)
    {
        const auto A=Seafarer(V,I);
        return {A.P,A.Yaw,A.Pitch};
    }
    const double T=Rescue(V);
    switch (I)
    {
    case Surface:return {{16.*std::sin(.64*V.Clock),11.*std::sin(.97*V.Clock),0.},0.,0.};
    case Launch:return {{901.-293.*Blend(T,1.,9.),436.+7.*std::sin(V.Clock),WaterZ+Bob(V)},-158.,1.4*Bob(V)};
    case Ring:return {Hoop(V),0.,Tilt(V)};
    case WaveMan:return {{Captain(V).P.X,Captain(V).P.Y,WaterZ+Bob(V)},V.Clock*12.,0.};
    case WaveDog:return {{Path(V).At.X,Path(V).At.Y,WaterZ+.9*Bob(V)},-V.Clock*18.,0.};
    case Spume:
    {
        const double U=WakeAt(V);
        auto P=V.Now==Phase::Found ? Path(V).At:Hoop(V);
        P.Z=WaterZ-3.+188.*U-432.*U*U;
        return {P,23.*U,0.};
    }
    case Collar:return {{-149.,109.,100.+.73*std::sin(V.Clock*3.)},-24.,68.};
    default:return {};
    }
}
}
