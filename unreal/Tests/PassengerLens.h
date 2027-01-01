// Дополнительная матрица StationRun и StationTraffic. После traffic.bin
// передать --physical для повторения заездов с камерой в руках пассажира.
// Кузова на плоской дороге. Здесь нет рендера, салона и трасс UE.
#pragma once
#include "../Source/Posadka35/PosadkaHandset.h"
#include "../Source/Posadka35/PosadkaStationPose.h"
#include "../Source/Posadka35/PosadkaTraffic.h"
#include <cassert>
#include <cstdio>

struct PassengerLens
{
    using Pose=PosadkaTraffic::Pose;
    using Campaign=PosadkaStory::Campaign;
    using Lens=PosadkaStory::StationLens;
    using Point=PosadkaStory::Handset::Point;
    bool Physical=false;
    PosadkaStory::PhoneTake Take{};
    Point Eye{Lens::EyeX,Lens::EyeY,Lens::EyeZ};

    static Point Target(const Pose& P,const Pose& T,PosadkaStory::NumberView Plate)
    {
        const double X=100.*(T.X-P.X)+std::cos(T.Heading)*Lens::X(Plate);
        const double Y=100.*(T.Y-P.Y)+std::sin(T.Heading)*Lens::X(Plate);
        const double C=std::cos(P.Heading),S=std::sin(P.Heading);
        return {C*X+S*Y,C*Y-S*X,Lens::CentreZ};
    }

    // Как в TickPassenger, после Advance. На следующем кадре StationEye
    // берёт позицию уже поднятого телефона. До этого остаётся взгляд героя.
    void Tick(const Campaign& C,double Dt,const Pose& P,const Pose* Taxi)
    {
        if (!Physical) return;
        float H=Take.Yaw,V=Take.Pitch;
        if (C.Mode==PosadkaStory::Phase::Brake && Taxi)
        {
            const auto Goal=Target(P,*Taxi,C.Framing);
            const double X=Goal.X-8.,Y=Goal.Y-30.;
            if (X>0.)
            {
                H=float(std::atan2(Y,X)/PosadkaPassenger::Rad);
                V=float(std::atan2(Goal.Z-115.,std::hypot(X,Y))/PosadkaPassenger::Rad);
            }
        }
        Take.Tick(C,float(Dt),H,V);
        assert(Take.Actor==C.Partner());
        if (C.Brake.Open()) assert(Take.Ready());
        if (!Take.Ready()) { Eye={Lens::EyeX,Lens::EyeY,Lens::EyeZ}; return; }
        using namespace PosadkaStory::Handset;
        const auto F=PosadkaPassenger::Compose(C,Take);
        const auto Aim=PosadkaPassenger::At(Take.Actor==PosadkaStory::Hero::Utyug,Take.Raise(),
                                           Take.Yaw,Take.Pitch,Take.Seconds,Take.Turn);
        assert(F==Aim && F.Lift==1.f);
        // FRotator(Pitch,Yaw,0) переводит центр стекла в систему кузова.
        assert(F.Roll==0.);
        const double Yaw=F.Yaw*PosadkaPassenger::Rad,Pitch=F.Pitch*PosadkaPassenger::Rad;
        const double Forward=LensX*std::cos(Pitch)-LensZ*std::sin(Pitch);
        Eye={F.X+Forward*std::cos(Yaw)-LensY*std::sin(Yaw),
             F.Y+Forward*std::sin(Yaw)+LensY*std::cos(Yaw),
             F.Z+LensX*std::sin(Pitch)+LensZ*std::cos(Pitch)};
        // Независимая проверка по базису рук P35H и посадке 2114.
        const auto A=PosadkaPassenger::Mount(F).Point(float(LensX),float(LensY),float(LensZ));
        assert(std::hypot(Eye.X+30.-100.*A.Z,Eye.Y-36.+100.*A.X,Eye.Z-24.5-100.*A.Y)<.0001);
    }

    static void Header()
    {
        std::puts("lane,hz,wet,mode,slow_at_m,kmh,driver,passenger,seconds,caught,plate,lift,"
                  "lens_x_cm,lens_y_cm,lens_z_cm,yaw_deg,pitch_deg,centre_m,fov_deg,aim_error_deg,"
                  "player_x,player_y,player_yaw,taxi_x,taxi_y,taxi_yaw");
    }
    void Report(const Campaign& C,PosadkaStory::NumberView Plate,const Pose& P,const Pose* Taxi,
                int Lane,int Hz,bool Wet,const char* Mode,int Slow,double Kmh,double Seconds) const
    {
        assert(Take.Ready() && Take.Actor==C.Partner() && C.StationDriver==C.Lead);
        const auto Name=[](PosadkaStory::Hero Who){return Who==PosadkaStory::Hero::Tsarev ? "tsarev":"utyug";};
        double Range=0.,Field=0.,Error=-1.;
        if (C.Caught)
        {
            assert(Taxi && Plate!=PosadkaStory::NumberView::Hidden);
            const auto Aim=Target(P,*Taxi,Plate);
            const double X=Aim.X-Eye.X,Y=Aim.Y-Eye.Y,Z=Aim.Z-Eye.Z;
            Range=std::hypot(X,Y,Z);
            Field=Lens::Field(Range);
            const double H=Take.Yaw*PosadkaPassenger::Rad,V=Take.Pitch*PosadkaPassenger::Rad;
            const double Dot=((X*std::cos(H)+Y*std::sin(H))*std::cos(V)+Z*std::sin(V))/Range;
            Error=std::acos(std::clamp(Dot,-1.,1.))/PosadkaPassenger::Rad;
            assert(Lens::Fits(Dot,Range) && Field>0. && Error<Field*.5);
        }
        std::printf("%d,%d,%d,%s,%d,%g,%s,%s,%.6f,%d,%d,%.3f,%.6f,%.6f,%.6f,"
                    "%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.8f,%.6f,%.6f,%.8f\n",
            Lane,Hz,int(Wet),Mode,Slow,Kmh,Name(C.Lead),Name(Take.Actor),Seconds,int(C.Caught),
            int(Plate),Take.Raise(),Eye.X,Eye.Y,Eye.Z,Take.Yaw,Take.Pitch,Range*.01,Field,Error,
            P.X,P.Y,P.Heading,Taxi ? Taxi->X:0.,Taxi ? Taxi->Y:0.,Taxi ? Taxi->Heading:0.);
    }
};
