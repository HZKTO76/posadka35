// Башня вымышленная. Координаты UE в сантиметрах от центра посадочной
// площадки, +X в сторону входа. Кабина и пассажиры двигаются одной группой.
#pragma once
#include "PosadkaSummitRun.h"
#include "PosadkaSummitWalk.h"
#include "PosadkaRotorStage.h"
#include "PosadkaDiscStage.h"
#include "PosadkaCrossStage.h"
#include "PosadkaWaveStage.h"
#include "PosadkaApartStage.h"
#include "PosadkaTwoYearsStage.h"
#include "PosadkaTapeStage.h"
#include "PosadkaLegacyStage.h"

namespace PosadkaSummit
{
namespace Craft=PosadkaRotor::Craft;
using PosadkaFirst::Point;
using PosadkaFirst::Mark;
using PosadkaFirst::Shot;
enum Piece {Horizon=Craft::Total,City,Tower,House,Door,Room,Outside=Room+int(PosadkaDisc::Total),Weapons=Outside+3,Splash=Weapons+3,Yard=Splash+2*int(PosadkaWave::Layers),Shutter,Total};
// У башни и у разошедшихся друзей нет крупных сеток пены.
inline int LegacyBase(const Take& V){return V.CanMeet() ? Total:V.CanReach() ? Yard+1:Yard;}
inline int Pieces(const Take& V)
{
    if (V.AtTower()) return Splash+PosadkaTape::Count;
    if (!V.AtBridge()) return Splash;
    return LegacyBase(V)+(V.CanLegacy() ? PosadkaLegacy::Count:0);
}
inline constexpr int FinalLight=PosadkaDisc::RoofLamps+10;
inline constexpr int FlareLight=FinalLight+13;
inline constexpr int DawnLight=FlareLight+1;
inline constexpr int HardDisk=Room+int(PosadkaDisc::Drive);
inline Point Flight(const Take& V)
{
    const double A=V.Now==Phase::Approach ? 1.-std::clamp(V.T/9.,0.,1.):0.;
    const double Up=V.Now==Phase::Abort ? std::pow(std::sin(V.T*1.0471975512),2.):0.;
    const double Float=V.Walking() ? 0.:V.Now==Phase::Land ? 1.-Smooth(V.T/4.5):1.;
    const double Z=-Craft::Ground+Float*(334.+735.*A*A+184.*Up+
        2.7*std::sin(V.Clock*1.96)+1.21*std::cos(V.Clock*3.6));
    return {-6250.*A*A-131.*Up,-31.+V.Offset,Z};
}
inline double Turns(const Take& V)
{
    if (!V.Walking()) return V.Clock*5.2;
    const double T=std::max(0.,V.Clock-V.WalkAt);
    const double X=std::min(1.,T/6.);
    // Интеграл падения оборотов за шесть секунд. Непрерывная фаза.
    return (V.Clock-.43*(6.*X*X*X*(1.-.5*X)+std::max(0.,T-6.)))*5.2;
}
inline Mark Where(const Take& V,bool Friend)
{
    if (V.AtStay() && Friend) return PosadkaStay::Where(V.StayTime());
    if (V.AtShore()) return PosadkaShore::Where(V.ShoreTime(),Friend);
    if (V.AtYears()) return PosadkaTwoYears::Where(V.YearsTime(),Friend);
    if (V.AtApart()) return PosadkaApart::Where(V,Friend);
    if (V.AtWave()) return PosadkaWave::Where(V,Friend);
    if (V.AtStairs()) return PosadkaStairs::Where(V,Friend);
    if (V.LastScene()) return PosadkaCross::Where(V,Friend);
    if (V.Interior()) return PosadkaDisc::Where(V,Friend);
    if (V.Walking()) return Walk::Where(V.WalkTime(),Friend);
    const auto P=Flight(V);
    return {float(P.X),float(P.Y)+(Friend ? 62.f:0.f),float(P.Z),0.f};
}
inline bool Visible(const Take& V,int I)
{
    if (V.AtLegacy()) return I>=Yard && I>=LegacyBase(V) && I<Pieces(V);
    if (V.AtTape()) return PosadkaTape::Visible(V,I-Splash);
    if (V.AtStay()) return PosadkaStay::Visible(V,I-Splash);
    if (V.AtBog()) return PosadkaBog::Visible(V,I-Splash);
    if (V.AtTower() && I>=Splash) return false;
    if (V.AtShore() && I>=Yard) return I==Yard;
    if (V.AtYears() || I>=Yard) return V.AtYears() && (I==Yard || I==Shutter);
    if (I>=Splash) return PosadkaWave::Surface(V,I-Splash).Show;
    if (I>=Weapons) return I<Total && PosadkaStairs::ItemVisible(V,I-Weapons);
    if (V.LastScene()) return (I>=Outside && I<Weapons) || I==HardDisk;
    return V.Interior() ? I>=Room && I<Outside:I>=0 && I<Room;
}
inline bool Moves(const Take& V,int I)
{
    // Без склейки меняется также видимость лампы и подписей на мониторе.
    if (V.AtLegacy()) return I>=Yard && PosadkaLegacy::Moves(I-LegacyBase(V));
    if (V.AtTape()) return I>=Splash+int(PosadkaTape::Supply);
    if (V.AtStay()) return I>=Splash+PosadkaStay::Handset;
    if (V.AtTower() && I>=Splash) return V.AtBog() && I>=Splash+int(PosadkaBog::Driver);
    if (I>=Yard) return I==Shutter && V.AtYears();
    if (I>=Splash) return V.AtWave() || V.AtShore();
    if (V.LastScene()) return I==HardDisk || (V.AtStairs() && I>=Weapons);
    if (!V.Interior()) return I<Craft::Total || I==Door;
    const int J=I-Room;
    return J==PosadkaDisc::Drive || J==PosadkaDisc::Pendulum || J==PosadkaDisc::Host;
}
template<class Prop> inline Prop Motion(const Take& V,int I)
{
    if (V.AtLegacy()) return PosadkaLegacy::Motion<Prop>(V.LegacyTime(),I-LegacyBase(V));
    if (V.AtTape()) return PosadkaTape::Motion<Prop>(V,I-Splash);
    if (V.AtTower() && I>=Splash) return PosadkaBog::Motion<Prop>(V,I-Splash);
    if (I==Shutter) return {{0.,230.*PosadkaTwoYears::Open(V.YearsTime()),0.}};
    if (I==Yard) return {};
    if (I>=Splash)
    {
        const auto S=PosadkaWave::Surface(V,I-Splash);
        return {S.At,S.Yaw};
    }
    if (I==HardDisk && V.AtShore()) {auto W=V;W.T=12.;return {PosadkaStairs::DiskPlace(PosadkaWave::Opening(W))};}
    if (I==HardDisk && V.AtWave()) return {PosadkaStairs::DiskPlace(PosadkaWave::Opening(V))};
    if (I>=Weapons) return PosadkaStairs::Item<Prop>(V,I-Weapons);
    if (I==HardDisk && (V.AtStairs() || V.AtApart())) return {PosadkaStairs::DiskPlace(V)};
    if (V.LastScene() && I==HardDisk) return {PosadkaCross::DiskPlace(V)};
    if (I>=Room)
    {
        switch (I-Room)
        {
        case PosadkaDisc::Host:return {{0.,0.,.22*std::sin(V.Clock*1.48)}};
        case PosadkaDisc::Drive:return {PosadkaDisc::DiskPlace(V)};
        case PosadkaDisc::Pendulum:return {{208.,382.,176.},0.,PosadkaDisc::Swing(V.T)};
        default:return {};
        }
    }
    if (I<Craft::Total)
    {
        auto M=Craft::Motion<Prop>(I,Turns(V));
        const auto P=Flight(V);
        M.P={M.P.X+P.X,M.P.Y+P.Y,M.P.Z+P.Z};
        return M;
    }
    if (I==Door && V.Now==Phase::End) return {{0.,185.,0.}};
    if (I==Door && V.Now>=Phase::Unlock) return {{0.,185.*Smooth((V.T-1.8)/.9),0.}};
    if (I==City) return {{-24300.,0.,-3440.}};
    return {};
}

template<class Light> inline constexpr auto Lights()
{
    const std::array<Light,PosadkaDisc::RoofLamps> Roof{{
        {{-1840.,-851.,2064.},.64f,.74f,1.f,185000.f,6140.f,false},
        {{1030.,1273.,1251.},1.f,.64f,.37f,61200.f,3000.f,false},
        {{1374.,-202.,183.},1.f,.56f,.28f,664.f,371.f,false},
        {{1374.,202.,183.},1.f,.56f,.28f,714.f,371.f,false},
        {{1581.,0.,210.},1.f,.74f,.44f,1017.f,371.f,false},
        {{-613.,-607.,48.},.07f,1.f,.74f,553.f,276.f,false},
        {{-613.,607.,48.},.07f,1.f,.74f,553.f,276.f,false},
        {{49.,31.,137.},1.f,.68f,.47f,46.f,160.f,false},
        {{-22.,-35.,109.},.12f,.66f,1.f,51.f,164.f,false},
        {{1272.,27.,238.},.64f,.79f,1.f,304.f,288.f,false},
        {{211.,-406.,481.},.58f,.79f,1.f,8450.f,1150.f,false},
        {{-5140.,-6560.,2106.},.65f,.69f,1.f,192000.f,17400.f,false},
        {{3920.,6820.,1279.},1.f,.69f,.47f,185000.f,18000.f,false},
        {{1375.,-153.,122.},.09f,1.f,.67f,11.f,24.f,false}
    }};
    constexpr auto Suite=PosadkaDisc::LampsInside<Light>();
    constexpr auto Street=PosadkaCross::LampsOutside<Light>();
    static_assert(Roof.size()+Suite.size()==FinalLight);
    static_assert(FinalLight+Street.size()==FlareLight);
    constexpr auto Morning=PosadkaTwoYears::Lamps<Light>();
    std::array<Light,DawnLight+Morning.size()> Both{};
    for (int I=0;I<int(Morning.size());++I) Both[DawnLight+I]=Morning[I];
    Both[FlareLight]={{},1.f,.48f,.18f,355.f,196.f,false};
    for (int I=0;I<int(Street.size());++I) Both[FinalLight+I]=Street[I];
    for (int I=0;I<int(Roof.size());++I) Both[I]=Roof[I];
    for (int I=0;I<int(Suite.size());++I) Both[Roof.size()+I]=Suite[I];
    return Both;
}
inline bool Travels(int I,bool Cut=false){return (Cut && I>=DawnLight) || I==7 || I==8 || I==10 || I==FlareLight || I==FinalLight+2 || I==FinalLight+5 || (I>=FinalLight+10 && I<=FinalLight+12);}
inline bool Pulses(int I){return I==5 || I==6 || I==9 || I==13 || I==FinalLight-1 || (I>=FinalLight+8 && I<=FinalLight+12) || I==FlareLight || I>=DawnLight+5;}
inline Point LightAt(const Take& V,int I,Point P)
{
    if (V.AtLegacy() && I>=DawnLight) return PosadkaLegacy::Lamp(I-DawnLight);
    if (V.AtStay())
    {
        if (I==FinalLight+5) return {-7.,72.,144.};
        if (I==FinalLight+11) return {-28.,29.,108.};
        if (I==FinalLight+12) return {-236.,-147.+86.*(V.StayTime()-8.),107.};
    }
    if (V.AtBog() || V.AtStay() || V.AtTape())
    {
        if (I==FinalLight+2) return {-12.,0.,189.};
        if (I==FinalLight+10) return {-92.,-216.,169.};
        if (I==FinalLight+5) return {-201.,135.,149.};
        if (I==FinalLight+11) return {6.,-20.,124.};
        return P;
    }
    if (V.AtShore())
    {
        // Прожектор остаётся у Царёва. Два дальних фонаря подсвечивают пристань.
        if (I==FinalLight+10) return {279.,795.,-307.};
        if (I==FinalLight+11) return {-434.,5620.,-165.};
        if (I==FinalLight+12) return {318.,6080.,-204.};
    }
    if (I==FinalLight+10) return PosadkaWave::Light(V,10,P);
    if (I==FlareLight && V.AtApart()) return {766.,68.,138.};
    if (I==FlareLight && V.AtWave())
        return V.WaveTime()<5.3 ? Point{766.,68.,138.}:Point{809.,-91.,138.};
    if (I==FlareLight) return PosadkaStairs::Flare(V);
    if (I>=FinalLight || !Travels(I)) return P;
    const auto H=Flight(V);
    return {P.X+H.X,P.Y+H.Y,P.Z+H.Z};
}
inline float Dimmer(const Take& V,int I)
{
    if (V.AtLegacy()) return PosadkaLegacy::Power(V.LegacyTime(),I-DawnLight);
    if (V.AtStay())
    {
        if (I==FinalLight+5) return .0024f;
        if (I==FinalLight+11) return PosadkaStay::Message(V) ? .00024f:0.f;
        if (I==FinalLight+12) return .029f*PosadkaStay::Headlights(V.StayTime());
    }
    if (V.AtBog() || V.AtStay() || V.AtTape())
    {
        if (I==FinalLight+2) return .112f;
        if (I==FinalLight+5) return .006f;
        if (I==FinalLight+10) return .16f;
        if (I==FinalLight+11) return .00016f;
        return 0.f;
    }
    if (V.AtYears())
    {
        if (I<DawnLight) return 0.f;
        return I<DawnLight+5 ? 1.f:PosadkaTwoYears::Indicator(V.YearsTime());
    }
    if (I>=DawnLight) return 0.f;
    if (V.AtShore())
    {
        if (I==FinalLight+10) return 1.75f;
        if (I==FinalLight+11) return .13f;
        if (I==FinalLight+12) return .18f;
        if (I==FlareLight) return 0.f;
    }
    if (I==FlareLight && V.AtApart()) return 8.f*PosadkaApart::Flash(V);
    if (I==FlareLight) return V.AtWave() ? 16.f*PosadkaWave::Flash(V):PosadkaStairs::Pulse(V);
    if (V.LastScene()) return I<FinalLight ? 0.f:PosadkaCross::Power(V,I-FinalLight);
    if (I>=FinalLight) return 0.f;
    if (I==FinalLight-1)
    {
        if (V.Now!=Phase::Leave || V.DealMade || V.T+1.e-6<1.) return 0.f;
        return float(1.-Smooth((V.T-1.)/.083));
    }
    if (I>=PosadkaDisc::RoofLamps) return V.Interior() ? 1.f:0.f;
    if (V.Interior()) return 0.f;
    if (I==5 || I==6) return V.Ready() ? 1.f:(.26f+.69f*float(std::pow(std::cos(4.1*V.Clock),2.)));
    if (I==13) return V.CodeUsed && V.Now==Phase::Unlock && V.T>=.94 ? 1.f:0.f;
    if (I==9) return V.Now==Phase::Listen && V.OnBeat() ? 1.f:.36f;
    return 1.f;
}
inline Shot Camera(const Take& V)
{
    if (V.AtLegacy()) return PosadkaLegacy::Camera(V.LegacyTime());
    if (V.AtTape()) return PosadkaTape::Camera(V);
    if (V.AtStay()) return PosadkaStay::Camera(V);
    if (V.AtBog()) return PosadkaBog::Camera(V);
    if (V.AtShore())
    {
        const double T=V.ShoreTime();
        if (T<1.6) return {{193.-51.*T,5544.+99.*T,-570.},{-97.,5852.,-603.},43.,1115};
        if (T<2.90) return {{19.,5967.-14.*(T-1.6),-549.},{-88.,5850.,-592.},39.,1116};
        if (T<PosadkaShore::Heard) return {{-221.,5834.,-555.},{-115.,5883.,-604.},44.,1117};
        return {{137.-18.*(T-PosadkaShore::Heard),719.,-596.},{90.,551.,-606.},43.,1118};
    }
    if (V.AtYears()) return PosadkaTwoYears::Camera(V.YearsTime());
    if (V.AtApart()) return PosadkaApart::Camera(V);
    if (V.AtWave()) return PosadkaWave::Camera(V);
    if (V.AtStairs()) return PosadkaStairs::Camera(V);
    if (V.LastScene()) return PosadkaCross::Camera(V);
    if (V.Interior()) return PosadkaDisc::Camera(V);
    const auto H=Flight(V);
    const double T=V.T;
    const auto At=[&](double X,double Y,double Z)->Point{return {H.X+X,H.Y+Y,H.Z+Z};};
    const auto Cabin=[&](int Id)->Shot{return {At(64.,31.,128.),At(10.,31.,124.),107.,Id};};
    if (V.Now==Phase::Approach)
    {
        if (T<3.) return {At(-1520.-17.*T,-1289.+88.*T,789.-44.*T),At(416.,183.,-36.),54.,1030};
        if (T<6.) return Cabin(1031);
        return {At(-1042.,-657.,584.),{322.,0.,133.},68.,1032};
    }
    if (V.Now==Phase::Hold || V.Now==Phase::Abort)
        return {{-1127.,-94.,1740.},{-110.,0.,180.},72.,1033};
    if (V.Now==Phase::Land)
    {
        if (T<2.35) return {At(62.,26.,129.),At(10.,0.,127.),78.,1034};
        return {{844.-32.*T,793.,107.},{-70.,0.,99.},54.,1035};
    }
    const auto A=Where(V,false),B=Where(V,true);
    if (V.Now==Phase::Cross)
    {
        if (T<2.3) return {{893.+50.*T,-224.,109.},{A.X-106.,8.,112.},61.,1036};
        if (T<4.5) return {{A.X-323.,164.,141.},{A.X+161.,-11.,127.},63.,1037};
        return {{A.X-248.,-243.,176.},{(A.X+B.X)*.5+51.,23.,128.},64.,1038};
    }
    if (V.Now==Phase::Relay)
        return {{1348.,-301.,165.},{1283.,-23.,146.},59.,1039};
    if (V.Now==Phase::Listen)
        return {{1103.,147.,162.},{1331.,15.,139.},55.,1040};
    if (T<1.54 && V.Now==Phase::Unlock && V.CodeUsed)
        return {{1329.+5.*T,-179.,120.},{1382.,-153.,115.},67.,1043};
    if (T<1.54 && V.Now==Phase::Unlock) return {{1321.,-99.,158.},{1370.,47.,146.},54.,1041};
    return {{1020.+76.*(T-1.54),3.,150.},{1514.,0.,134.},54.,1042};
}
inline PosadkaFace::Cue Face(const Take& V,bool Friend)
{
    if (V.AtStay() && Friend) return PosadkaStay::Face(V.StayTime(),V.ShareRun);
    if (V.AtShore()) return PosadkaShore::Face(V.ShoreTime(),Friend,V.Knocked,V.Answered);
    if (V.AtYears()) return PosadkaTwoYears::Face(V.YearsTime(),Friend);
    if (V.AtApart()) return PosadkaApart::Face(V,Friend);
    if (V.AtWave()) return PosadkaWave::Face(V,Friend);
    if (V.AtStairs()) return PosadkaStairs::Face(V,Friend);
    if (V.LastScene()) return PosadkaCross::Face(V,Friend);
    if (V.Interior()) return PosadkaDisc::Face(V,Friend);
    PosadkaFace::Cue F;
    const float B=float(std::sin(2.41*V.Clock+double(Friend)));
    F.Glance=.04f*B+(Friend ? .17f:-.11f);
    if (V.Now==Phase::Relay || V.Now==Phase::Listen) F.Glance+=Friend ? .35f:-.37f;
    F.Pitch=V.Walking() ? .013f*B:-.17f+.017f*B;
    F.Downturn=Friend ? .77f:.18f;
    F.Brow=V.Now==Phase::Abort ? .48f:-.15f+.04f*B;
    F.Tension=V.Now==Phase::Abort ? .9f:.46f;
    F.Squint=V.Walking() ? .27f:.16f;
    const auto& L=V.Speak();
    if (L.Actor==int(Friend)) PosadkaFace::Say(F,L.Text,float(std::fmod(V.T,3.)),LimitMs*.001f);
    return F;
}
inline float Pose(const Take& V,bool Friend,const PosadkaGait::Library& Gait,
                  const PosadkaRig::Model& Rig,float* Bones)
{
    if (V.AtStay() && Friend) return PosadkaStay::Pose(V.StayTime(),V.ShareRun,Gait,Rig,Bones);
    if (V.AtShore()) return PosadkaShore::Pose(V.ShoreTime(),Friend,V.Knocked,Gait,Rig,Bones,V.Answered);
    if (V.AtYears()) return PosadkaTwoYears::Pose(V.YearsTime(),Friend,Gait,Rig,Bones);
    if (V.AtApart()) return PosadkaApart::Pose(V,Friend,Gait,Rig,Bones);
    if (V.AtWave()) return PosadkaWave::Pose(V,Friend,Gait,Rig,Bones);
    if (V.AtStairs()) return PosadkaStairs::Pose(V,Friend,Gait,Rig,Bones);
    if (V.LastScene()) return PosadkaCross::Pose(V,Friend,Gait,Rig,Bones);
    if (V.Interior()) return PosadkaDisc::Pose(V,Friend,Gait,Rig,Bones);
    if (V.Walking()) return Walk::Pose(V.WalkTime(),Friend,Gait,Rig,Bones);
    PosadkaRotor::Take Cabin;
    Cabin.Now=PosadkaRotor::Phase::Hover;Cabin.T=V.T;Cabin.Clock=V.Clock;
    Cabin.Offset=V.Offset*.01;Cabin.Speed=V.Speed*.01;
    return PosadkaRotor::Pose(Cabin,Friend,Gait,Rig,Bones);
}
}
