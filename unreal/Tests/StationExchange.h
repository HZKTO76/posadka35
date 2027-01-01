// Оба участника после реального перехода Campaign из Brake в Travel.
#pragma once
#include "StationDriver.h"
#include "../Source/Posadka35/PosadkaSeatReply.h"
#include "../Source/Posadka35/PosadkaStationPose.h"

namespace DriverReview
{
struct PassengerRun : DriverRun
{
    PhoneTake Phone;
    PosadkaPassenger::SeatReply Reply;
    PosadkaPassenger::Frame Base{},Pose{},Previous{};
    PosadkaFace::Cue Original{},LineNow{},Last{};
    float LastTime=0;
    bool Changed=false,Idle=false;

    PassengerRun(bool Utug,Route Way,int Hz,float Yaw=-12.f):
        DriverRun(!Utug,Way,Hz)
    {
        // Та же длительность подъёма, что при исходном прохождении.
        Campaign Aiming=C;
        Aiming.Place=Stop::Station;
        Aiming.Mode=Phase::Brake;
        for (int I=0;I<Steps;++I) Phone.Tick(Aiming,float(Dt),Yaw,-3.f);
        Sample();
    }
    void Sample()
    {
        const bool Update=Reply.Tick(C,Talk,float(Dt));
        const bool Regular=Phone.Tick(C,float(Dt),Phone.Yaw,Phone.Pitch);
        Idle=!Regular;
        Changed=Regular || Update;
        Base=PosadkaPassenger::Compose(C,Phone);
        Original=PosadkaFace::FramingPhoto(Base,PosadkaFace::Passing(C,C.Partner(),Talk));
        if (Regular)
        {
            // В #310 после опускания телефона компонент работал на 24 Гц.
            Previous=Base;
            Last=Original;
            LastTime=Phone.Seconds;
        }
        Pose=Base;
        LineNow=Original;
        Reply.Apply(Pose,LineNow);
    }
    void Next(double Speed=0.)
    {
        Step(Speed);
        Sample();
    }
};
}
