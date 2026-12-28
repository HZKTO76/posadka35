// Грань под 0…31° на стыке двух плоскостей. Измеряем передачу импульса.
#include "BeadRig.h"
#include <iostream>
#include <iomanip>

namespace
{
using namespace BeadTest;
using V=PosadkaDamage::Point;
constexpr double Pi=std::numbers::pi;

struct Street
{
    V Axis,Slope;
    double Rise;

    V Up() const
    {
        const V Z=V{0.,0.,1.}-Slope;
        return Z*(1./Z.Length());
    }
    double Height(V P) const {return Slope.Dot(P)+(Axis.Dot(P)>=0.?Rise:0.);}
    bool Trace(V A,V B,V& Hit,V& Normal) const
    {
        const V D=B-A;
        double First=2.;
        const auto Offer=[&](double T,V N)
        {
            if (!(T>=0. && T<=1. && T<First)) return;
            First=T;
            Hit=A+D*T;
            Normal=N;
        };
        const double Dx=D.Dot(Axis),Dz=D.Z-D.Dot(Slope);
        if (std::abs(Dx)>1.e-12)
        {
            const double T=-A.Dot(Axis)/Dx;
            const auto P=A+D*T;
            if (P.Z>=P.Dot(Slope) && P.Z<=P.Dot(Slope)+Rise) Offer(T,Axis*(Dx>0.?-1.:1.));
        }
        if (std::abs(Dz)>1.e-12)
            for (int High:{0,1})
            {
                const double T=(A.Dot(Slope)-A.Z+High*Rise)/Dz;
                if (((A+D*T).Dot(Axis)>=0.)==bool(High)) Offer(T,Up());
            }
        return First<=1.;
    }
};

struct Trial
{
    const char* Name;
    int Expected=1;
    double Across=6.,Along=12.,Height=.08,Degrees=0.,Air=1.,Phase=0.,Slope=0.,Gap=.24;
    bool Support=true,Clip=false,Repair=false;
    double Rate=0.;
};

bool Run(int Id,int I,const Trial& C)
{
    const int Sign=I%2 ? 1 : -1;
    Rig R(Id,Sign,0,Impact::Stock);
    auto& D=R.D;
    auto& W=R.Arch.Wheel[I];
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Tyres.Air[I]=C.Air;
    if (C.Air<1.) D.Tyres.Mask=1u<<I;
    if (!C.Air) { D.Tyres.Belt[I].Wear=1.; D.Tyres.Carcass[I].Tear=1.; }
    const double Angle=Sign*C.Degrees*Pi/180.;
    const V T{std::cos(Angle),std::sin(Angle),0.},N=V{-T.Y,T.X,0.}*Sign;
    const Street Geo{N,(N-T*.6)*C.Slope,C.Height};
    const auto Ray=[&](V A,V B,V& X,V& Y){return Geo.Trace(A,B,X,Y);};
    const auto Edge=[&](double X0,double Y0,double X1,double Y1,double Z,double& Nx,double& Ny)
    {
        V Hit,Normal;
        if (!Ray({X0,Y0,Z},{X1,Y1,Z},Hit,Normal)) return false;
        Nx=Normal.X; Ny=Normal.Y;
        return true;
    };
    // Фаза задаёт время первого касания в долях шага при исходной скорости.
    // Для динамического прогона после контакта скорость уже не задаём.
    const bool Drive=C.Phase>0.;
    const double Radius=D.Tyres.RollingRadius(I,D.Spec.WheelRadius);
    const double Reach=Drive ? SideKerb::Envelope(Id,.01*W.Width,D.Tyres.RimScale,.01*D.Tyres.Flange(I),
        false,!C.Air,Radius,C.Height,0.,0.,1.,.2808*D.Tyres.RimScale*D.Tyres.Collapse(I)).Reach : 0.;
    const double Start=Drive ? Reach+C.Phase*StepTime*C.Across : C.Across>0. ? .26 : .06;
    const V Hub{R.H[I].X,R.H[I].Y,0.};
    V Origin=N*(-Start)-Hub;
    W.WasDown=false;
    PosadkaDrive::Contact H[4]{};
    bool Touch[4]{};
    for (int K=0;K<4;++K)
    {
        Touch[K]=Drive || (K==I && C.Support);
        H[K]={R.H[K].X,R.H[K].Y,0.,Touch[K]};
    }
    int Events=0;
    double First=0.,Sum=0.,Site=0.,Error=0.,Gain=0.,Deviation=0.;
    bool Crossed=false,Ok=true;
    for (int Tick=0;Tick<(C.Expected==2 ? 36 : 12);++Tick)
    {
        if (Tick==24 && C.Repair)
        {
            const double Width=W.Width;
            D.Tyres.Restore();
            R.Arch={};
            W.Width=Width; W.Side=Hub.Y;
        }
        const V Speed=T*C.Along+N*(Tick>=12 && Tick<24 ? -C.Across : C.Across);
        if (!Drive || !Tick)
        {
            D.YawRate=C.Rate*Sign;
            D.Vx=Speed.X+D.YawRate*Hub.Y; D.Vy=Speed.Y-D.YawRate*Hub.X; D.Vz=Geo.Slope.Dot(Speed);
        }
        const double CS=std::cos(D.Yaw),SN=std::sin(D.Yaw);
        const V Arm{CS*Hub.X-SN*Hub.Y,SN*Hub.X+CS*Hub.Y,0.};
        auto Foot=Origin+Arm;
        H[I].Height=Foot.Z=Geo.Height(Foot);
        Crossed|=Foot.Dot(N)>=0.;
        R.Arch.RoadSample(D,I,Foot.Z,Touch[I],R.Spin[I],D.Vz,Foot.X,Foot.Y,{},Edge,Arm.X,Arm.Y);
        if (Drive) { PosadkaDrive::Road Road(H,D.Pitch,D.Roll); D.Advance({},Road,R.Z); }
        R.Arch.SideSample(D,I,{Foot,Geo.Up(),C.Gap,Radius,0.,Id,Hub},Touch[I],R.Spin[I],false,Ray);
        const V Entry{D.Vx,D.Vy,0.};
        const auto Energy=[&](){return .5*D.Spec.Kg*(D.Vx*D.Vx+D.Vy*D.Vy+1.35*D.YawRate*D.YawRate);};
        const double Before=Energy(),Time=W.Kerb.Pending.Time;
        R.Arch.Step(D,H,Touch,R.Travel,R.Spin,false);
        const V Exit{D.Vx,D.Vy,0.};
        const auto& B=W.Kerb;
        Ok&=std::isfinite(B.J) && std::isfinite(Energy()) && std::isfinite(R.Arch.BeforeHit.Length());
        Gain=std::max(Gain,Energy()-Before);
        Error=std::max(Error,((Entry-Exit)*D.Spec.Kg-N*B.J).Length());
        Deviation=std::max(Deviation,((Entry-Exit)*Time-R.Arch.BeforeHit).Length());
        if (B.J>0.)
        {
            if (!Events++) { First=B.J; Site=B.Site; }
            Ok&=std::abs(B.Rise-C.Height)<1.e-7;
            Sum+=B.J;
        }
        if (!C.Air) Ok&=W.RimImpulse==B.J;
        // При ограничении пути кузова даже потеря части смещения за первый
        // подшаг не должна превратить одно препятствие в два последовательных удара.
        Origin=Origin+(Drive ? Exit*StepTime+(C.Clip ? V{} : R.Arch.BeforeHit) : Speed*StepTime);
        R.Spin[I]+=StepTime*D.HubSpeed(H[I],W.Side,0.)*W.Roll*D.Spec.WheelRadius/Radius;
    }
    if (!Drive && C.Along==0. && C.Expected) Ok&=std::abs(Site+Pi/2.)<1.e-5;
    Ok&=Events==C.Expected && Error<1.e-7 && Gain<1.e-7 && Deviation<1.e-10 && (C.Across<=0. || Crossed);
    std::cout<<Id<<','<<I<<','<<C.Name<<','<<C.Across<<','<<C.Along<<','<<C.Height<<','<<C.Degrees<<','
             <<C.Air<<','<<C.Phase<<','<<Events<<','<<First<<','<<Sum<<','<<Site<<','<<Error<<','
             <<Gain<<','<<Deviation<<','<<Ok<<'\n';
    return Ok;
}
}

int main()
{
    std::cout<<std::setprecision(12)<<"id,corner,case,across,along,height,deg,air,phase,events,first_ns,total_ns,"
        "site_rad,momentum_error_ns,gain_j,path_error_m,ok\n";
    int Failed=0;
    for (int Id=0;Id<24;++Id) for (int I=0;I<4;++I)
    {
        for (auto C: {Trial{"ordinary"},Trial{"repeat",2},Trial{"tiny",0,6.,12.,.024},Trial{"min",1,6.,12.,.025},
            Trial{"max",1,6.,12.,.209},Trial{"tall",0,6.,12.,.22},Trial{.Name="body",.Expected=0,.Gap=.081},
            Trial{"away",0,-8.},Trial{"along",0,0.,28.},Trial{.Name="loft",.Expected=0,.Support=false},
            Trial{.Name="slope",.Slope=.15},Trial{.Name="limit",.Degrees=30.},Trial{.Name="beyond",.Expected=0,.Degrees=31.},
            Trial{.Name="repair",.Expected=2,.Repair=true},Trial{.Name="yaw",.Rate=1.7}})
            Failed+=!Run(Id,I,C);
        for (double Air:{1.,.2,0.})
        {
            for (double A:{-1.e-7,0.,1.e-7}) Failed+=!Run(Id,I,{"parallel",1,11.,0.,.08,A,Air});
            for (double Phase:{.85,.88,.97}) for (double Along:{0.,20.}) for (bool Clip:{false,true})
                Failed+=!Run(Id,I,{Clip ? "clipped" : "drive",1,32.,Along,.08,0.,Air,Phase,0.,.24,true,Clip});
        }
    }
    std::cerr<<"failed "<<Failed<<'\n';
    return Failed!=0;
}
