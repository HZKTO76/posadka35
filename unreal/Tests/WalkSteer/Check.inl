namespace
{
using PosadkaTransfer::Frame;
using PosadkaLineup::Torp;

void Prepare(APosadkaCar& Car,int Variant,bool Utug,double Steering)
{
    Car.Hero.Utug=Utug;
    Car.Variant=Variant;
    Car.Wheel=Car.Drive.Steer=Steering;
    Car.Drive.Gear=-1;
    Car.Drive.Vx=-.15;
    Car.Drive.YawRate=.1;
    Car.Drive.Tank=.37;
    Car.Drive.SetRoadWetness(.8);
    // Leave while still moving an arm to the handbrake.
    Car.WheelHands.Step(float(3.2*Steering),Utug,1.f);
    assert(Car.WheelHands.Single);
}

void CheckReset(const APosadkaCar& Car)
{
    const auto& D=Car.Drive;
    assert(!Car.bGrounded && !Car.bInitialized && !Car.Accumulator);
    assert(D.Gear==1 && !D.Vx && !D.YawRate && !D.Pedal);
    assert(D.Tank==.37 && D.TargetWetness==.8 && D.Wetness==.8);
    assert(D.Spec.Kg==PosadkaLineup::Cars[Car.Variant].Spec.Kg);
    assert(D.AllWheelDrive==PosadkaLineup::Offroad(Car.Variant));
    const auto& F=Car.WheelHands;
    assert(!F.Single && !F.Returning && !F.LastBrake);
}

void CheckCar(APosadkaCar& Car,double Steering,bool Manual)
{
    CheckReset(Car);
    const auto& H=Car.Hero;
    assert(!Car.bParked && H.Visible && H.Calls==1);
    assert(Car.ParkedSteer()==0. && Car.Wheel==Steering && Car.Drive.Steer==Steering);
    assert(H.Input==float(Steering/.62) && H.HasFrame==Manual);
    const float Column=float(3.2*Steering);
    Frame Want(Column,H.Utug);
    for (auto& Hand:Want.Hands) Hand.Slide=0.f;
    auto& Feed=Car.WheelHands;
    assert(Feed.Last==Column && H.Grip==Want && Feed.Current==Want);
    assert(Feed.Partner==(Manual && H.Utug));
    // A frame without substeps must not twitch either hand.
    Feed.Batch(nullptr,0,H.Utug,0.f);
    assert(Feed.Current==Want);
}

void Resume(const APosadkaCar& Car)
{
    // Compare 60 fixed physics steps, displayed at 30, 60 or 120 Hz.
    const PosadkaDrive::Contact Axles[4]={{1,-.7,0,true},{1,.7,0,true},
                                          {-1,-.7,0,true},{-1,.7,0,true}};
    const PosadkaDrive::Road Level(Axles,0,0);
    PosadkaDrive::State D[3]={Car.Drive,Car.Drive,Car.Drive};
    PosadkaTransfer::Feed Feed[3]={Car.WheelHands,Car.WheelHands,Car.WheelHands};
    double Z[3]{};
    for (int Block=0;Block<15;++Block)
    {
        for (int I=0;I<3;++I)
        {
            const int Steps=4>>I;
            for (int FrameStep=0;FrameStep<4;FrameStep+=Steps)
            {
                float Columns[4]{};
                for (int Step=0;Step<Steps;++Step)
                {
                    const double Before=D[I].Steer;
                    D[I].Advance({},Level,Z[I]);
                    assert(std::abs(D[I].Steer-PosadkaDrive::Damp(Before,0.,10.))<1.e-12);
                    Columns[Step]=float(3.2*D[I].Steer);
                }
                Feed[I].Batch(Columns,Steps,Car.Hero.Utug,0.f);
            }
            assert(Feed[I].Last==float(3.2*D[I].Steer));
            assert(D[I].Steer==D[0].Steer && Feed[I].Current==Feed[0].Current);
        }
    }
}
}

int main()
{
    int Manual=0,Swaps=0,Rollbacks=0,Forced=0,Bay=0,Other=0;
    for (bool Utug:{false,true}) for (double Angle:{-.74,-.62,-.47,-.22,0.,.22,.47,.62,.74})
    {
        for (bool Tab:{false,true})
        {
            APosadkaCar Car;
            Prepare(Car,Torp,Utug,Angle);
            Leave(&Car,false);
            CheckReset(Car);
            assert(Car.bParked && !Car.Hero.Visible && !Car.Hero.Calls);
            assert(Car.Wheel==Angle && Car.ParkedSteer()==Angle);
            assert(!Car.WheelHands.Last && Car.WheelHands.Current==Frame{});
            if (Tab) {Car.Hero.Utug=!Utug; ++Swaps;}
            Return(&Car,false);
            CheckCar(Car,Angle,true);
            Resume(Car);
            ++Manual;
        }
        APosadkaCar Retry;
        Prepare(Retry,Torp,Utug,Angle);
        Leave(&Retry,true);
        CheckCar(Retry,Angle,true);
        ++Rollbacks;

        APosadkaCar Reset;
        Prepare(Reset,Torp,Utug,Angle);
        Leave(&Reset,false);
        Return(&Reset,true);
        CheckCar(Reset,0.,false);
        ++Forced;

        APosadkaCar Display;
        Prepare(Display,Torp,Utug,Angle);
        Display.SetParked(true);
        assert(Display.Wheel==Angle && !Display.ParkedSteer());
        Display.SetParked(false);
        CheckCar(Display,0.,false);
        ++Bay;

        for (int Model=0;Model<PosadkaLineup::Count;++Model) if (Model!=Torp)
        {
            APosadkaCar Stock;
            Prepare(Stock,Model,Utug,Angle);
            Leave(&Stock,false);
            assert(Stock.Wheel==Angle && !Stock.ParkedSteer());
            Return(&Stock,false);
            CheckCar(Stock,0.,false);
            ++Other;
        }
    }
    std::printf("WalkSteer 30/60/120 Hz: %d manual (incl. %d role changes), %d rollback, "
        "%d forced, %d showroom, %d other models' returns OK\n",Manual,Swaps,Rollbacks,Forced,Bay,Other);
}
