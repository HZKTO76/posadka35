// Удар игрока и машины потока в горизонтальной плоскости. Метры UE.
// У обеих машин один импульс с разным знаком и свой рычаг до пятна контакта.
#pragma once
#include "PosadkaTraffic.h"
#include "PosadkaLineup.h"
#include "PosadkaCabin.h"
#include "PosadkaSoft.h"
#include <algorithm>
#include <cmath>

namespace PosadkaPair
{
struct XY
{
    double X=0,Y=0;
    XY operator+(XY B) const { return {X+B.X,Y+B.Y}; }
    XY operator-(XY B) const { return {X-B.X,Y-B.Y}; }
    XY operator*(double S) const { return {X*S,Y*S}; }
    double Dot(XY B) const { return X*B.X+Y*B.Y; }
    double Cross(XY B) const { return X*B.Y-Y*B.X; }
    XY Side() const { return {-Y,X}; }
};

struct Patch
{
    PosadkaSoft::Vec Point,Normal;
    double Speed=0.,Slip=0.;
};
struct Contact
{
    Patch Player,Other;
    double Width=0,Closing=0;
    XY Axis; // из машины игрока к другой машине
    double Depth=0;
};

struct Box
{
    XY Center,Forward,Right;
    double L,W;
    Box(int Model,XY Origin,double Yaw)
        : Center(Origin), Forward{std::cos(Yaw),std::sin(Yaw)}, Right(Forward.Side())
    {
        const auto& E=PosadkaLineup::Layout(Model).Extent;
        L=E.X*.01;
        W=E.Y*.01;
    }
    double Reach(XY Axis) const
    {
        return L*std::abs(Forward.Dot(Axis))+W*std::abs(Right.Dot(Axis));
    }
    // Отбросить углы, которые за первые 16 см смятия не дойдут до препятствия.
    // При косом ударе центр пересечения габаритов сильно смещён от зоны удара.
    void Clip(XY N,XY T,double& Lo,double& Hi) const
    {
        const XY U=Forward*(Forward.Dot(N)>=0 ? L : -L);
        const XY V=Right*(Right.Dot(N)>=0 ? W : -W);
        const XY Tip=Center+U+V;
        const double A=Tip.Dot(T);
        const double B=(Tip-U*std::min(2.,.16/std::max(.001,U.Dot(N)))).Dot(T);
        const double C=(Tip-V*std::min(2.,.16/std::max(.001,V.Dot(N)))).Dot(T);
        Lo=std::max(Lo,std::min({A,B,C}));
        Hi=std::min(Hi,std::max({A,B,C}));
    }
    Patch Local(XY R,XY Inward,double Speed) const
    {
        return {{-std::clamp(R.Dot(Right),-W,W),.56,std::clamp(R.Dot(Forward),-L,L)},
                {-Inward.Dot(Right),0.,Inward.Dot(Forward)},Speed};
    }
};

// В UE внешнюю нормаль даёт Sweep. В стенде нормаль выбирает ось наименьшего проникновения.
inline bool Resolve(PosadkaDrive::State& Drive,int Model,XY Origin,PosadkaTraffic::Pose& P,
                    Contact& Out,XY Sweep={},int Version=-1,int Other=-1)
{
    if (Model<0 || Model>=int(PosadkaDrive::Fleet.size()) || P.Type<=0 || P.Type>=int(PosadkaDrive::Fleet.size())) return false;
    const XY Delta=XY{P.X,P.Y}-Origin;
    if (Delta.Dot(Delta)>36.) return false;
    if (Version<0) Version=Model;
    if (Other<0) Other=P.Type;
    if (Version>=PosadkaLineup::Count || Other>=PosadkaLineup::Count) return false;
    const Box A(Version,Origin,Drive.Yaw),B(Other,{P.X,P.Y},P.Heading);
    const bool External=Sweep.Dot(Sweep)>.99;
    XY N=Sweep;
    double Depth=10.;
    for (XY Axis:{A.Forward,A.Right,B.Forward,B.Right})
    {
        const double D=Delta.Dot(Axis);
        const double Margin=A.Reach(Axis)+B.Reach(Axis)-std::abs(D);
        if (Margin<(External ? -.4 : 0.)) return false;
        if (Margin<Depth)
        {
            Depth=Margin;
            if (!External) N=Axis*(D>0 ? 1. : -1.);
        }
    }
    const XY T=N.Side();
    double Lo=std::max(A.Center.Dot(T)-A.Reach(T),B.Center.Dot(T)-B.Reach(T));
    double Hi=std::min(A.Center.Dot(T)+A.Reach(T),B.Center.Dot(T)+B.Reach(T));
    const double FullLo=Lo,FullHi=Hi;
    A.Clip(N,T,Lo,Hi);
    B.Clip(N*(-1.),T,Lo,Hi);
    const double Across=FullLo<FullHi ? std::clamp(.5*(Lo+Hi),FullLo,FullHi) : .5*(FullLo+FullHi);
    const XY At=T*Across+N*(.5*(N.Dot(A.Center+B.Center)+A.Reach(N)-B.Reach(N)));
    const XY RA=At-A.Center,RB=At-B.Center;
    const double ArmA=RA.Cross(N),ArmB=RB.Cross(N);
    const XY VA{Drive.Vx,Drive.Vy};
    const XY VB=P.Wreck ? XY{P.SlideX,P.SlideY} : B.Forward*P.SignedSpeed();
    const double V=(VA-VB).Dot(N)+ArmA*Drive.YawRate-ArmB*P.Spin;
    const double Slide=(VB-VA).Dot(T)+RB.Cross(T)*P.Spin-RA.Cross(T)*Drive.YawRate;
    if (!(V>1.e-8)) return false;
    const double MA=Drive.Spec.Kg, MB=PosadkaLineup::Cars[Other].Spec.Kg;
    const double IA=MA*(A.L*A.L+A.W*A.W)/3., IB=MB*(B.L*B.L+B.W*B.W)/3.;
    const double InvA=1./MA+ArmA*ArmA/IA,InvB=1./MB+ArmB*ArmB/IB;
    if (V<1.5 && !P.Wreck)
    {
        // Парковочное касание не сбивает фоновый автомобиль с маршрута.
        Drive.Impact(-N.X,-N.Y,RA.X,RA.Y,VB.X,VB.Y);
        Out={{},{},0.,V,N,Depth};
        return true;
    }
    // При ограничении угловой скорости часть ответа теряется. Ищем импульс
    // для фактической скорости точек контакта, иначе кузова снова сближаются.
    const auto YawA=[&](double J){ return std::clamp(Drive.YawRate-ArmA*J/IA,-4.,4.); };
    const auto YawB=[&](double J){ return std::clamp(P.Spin+ArmB*J/IB,-4.,4.); };
    const double Wanted=1.10*V;
    double J=Wanted/(InvA+InvB);
    if (std::abs(YawA(J))>=4. || std::abs(YawB(J))>=4.)
    {
        double Lower=J,Upper=Wanted/(1./MA+1./MB);
        for (int K=0;K<28;++K)
        {
            const double Mid=.5*(Lower+Upper);
            const double Change=Mid*(1./MA+1./MB)+ArmA*(Drive.YawRate-YawA(Mid))+ArmB*(YawB(Mid)-P.Spin);
            if (Change<Wanted) Lower=Mid;
            else Upper=Mid;
        }
        J=Upper;
    }
    const XY AfterA=VA-N*(J/MA), AfterB=VB+N*(J/MB);
    Drive.Vx=AfterA.X;Drive.Vy=AfterA.Y;
    Drive.YawRate=YawA(J);
    P.SlideX=AfterB.X;P.SlideY=AfterB.Y;
    P.Spin=YawB(J);
    P.Speed=std::hypot(P.SlideX,P.SlideY);
    P.Brake=P.Wreck=true;
    // Эквивалентная скорость до неподвижной плоскости у каждого кузова своя.
    Out={A.Local(RA,N*(-1.),V*InvA/(InvA+InvB)),B.Local(RB,N,V*InvB/(InvA+InvB)),
         std::clamp((Hi-Lo)*.5+.04,.14,1.12),V,N,Depth};
    Out.Player.Slip=Out.Other.Slip=Slide;
    return true;
}
}
