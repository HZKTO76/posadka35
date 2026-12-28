// Сравнение одного и того же положения ступицы на ровной площадке.
// Подставляем только профиль после удара обода о кромку, как в RimImpact.
// Импульс и движение машины на пороге в контрольный заезд не переносим.
static void DentRun(int Id,int Side,int Wet,int Camber,int Hz,int When,int Rise)
{
    using BeadTest::Check;
    APosadkaCar Car;
    Setup(Car,Id,Camber);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    Car.bRackFitted=Id==PosadkaNiva::Model;
    const BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall);
    const int I=Hit.I;
    auto& D=Car.Drive;
    D=Hit.D;
    D.Vx=65./3.6;
    auto& T=D.Tyres;
    T.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Arches=Hit.Arch;
    UProceduralMeshComponent Surface;
    Car.TornWheel[I]=&Surface;
    auto& State=Car.TornState[I];
    State.bStamped=State.bHeel=true;
    FVector Pos{};
    double Impulse=0.,Work=0.,Speed=0.;
    for (int Tick=1;Tick<=264;++Tick)
    {
        PosadkaDrive::Controls Input;
        if (Tick>60) Input.Steering=-Side;
        if (Tick>72 && Tick<=132) Input.Throttle=-1.;
        Car.Step(Pos,Input);
        Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
        Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
        if (Tick%(120/Hz)) continue;
        Car.Present(Pos);
        const auto& C=T.Carcass[I];
        const auto& B=T.Bead[I];
        Check(C.Tear==1. && C.Angle==0. && !T.Bare(I) && !T.Overturned && T.Angle==0. &&
              Car.ContactPatch[I] && Car.SupportDrop[I]>=0.,"invalid wheel fixture");
        const auto Body=Car.RoadRotation().Quaternion();
        const auto& Hub=Car.Wheels[I]->pose;
        auto& P=Surface.Pose;
        P.Rotation=Body*Hub.GetRotation();
        P.Location=Pos+Body.RotateVector(Hub.GetLocation());
        P.Scale={T.RimScale,PosadkaLineup::WheelWidthScale(Id),T.RimScale};
        const auto Up=P.Rotation.UnrotateVector(FVector::UpVector);
        const auto Plane=Up*P.Scale;
        const auto& V=Surface.CPD;
        if (Tick==When)
        {
            Car.SetTornContact(I,true);
            Check(V[4]>.97 && State.bProjected && !T.DentCM(I),"missing pre-impact contact");
            auto Probe=D;
            auto Arch=Car.Arches;
            PosadkaDrive::Contact Arms[4]{};
            const auto Heading=FQuat(FVector::UpVector,D.Yaw);
            for (int K=0;K<4;++K)
            {
                const auto Base=Car.WheelBase(K);
                const auto A=Heading.UnrotateVector(Body.RotateVector({Base.X,Base.Y,0.}));
                Arms[K]={.01*A.X,.01*A.Y,0.,Car.ContactPatch[K],0.};
            }
            Arch.RoadHit(Probe,I,.001*Rise,true,Car.Spin[I],0.);
            Arch.Step(Probe,Arms,Car.ContactPatch,Car.Travel,Car.Spin,false);
            const auto& W=Arch.Wheel[I];
            Impulse=W.RimImpulse;
            Work=W.RimWork;
            Speed=D.Forward();
            T.Rims[I]=Probe.Tyres.Rims[I];
            Check(T.DentCM(I)>0. && T.Rims[I].Count()==1 && Impulse>0. && Work>0. &&
                  T.Rims[I].Angle==W.RimAngle,"no plastic deformation");
        }
        const int Before=Surface.Writes;
        const bool Active=State.bProjected;
        Car.SetTornContact(I,true);
        Check((V[4]>0.)==State.bProjected && Surface.Writes-Before==(State.bProjected ? 5 : Active ? 1 : 0),
              "stale plane");
        if (V[4]>0.) Check(std::abs(V[0]-Plane.X)<1.e-6 && std::abs(V[1]-Plane.Y)<1.e-6 &&
                           std::abs(V[2]-Plane.Z)<1.e-6 && std::abs(V[3]-P.Location.Z)<2.e-6,"bad plane");
        const bool Dented=When && Tick>=When;
        const double Late=PosadkaDrive::Smooth(.98,1.,B.Loss())*PosadkaDrive::Smooth(.01,.05,T.Belt[I].Wear);
        const double Full=std::max(Late,.975*(1.-std::pow(T.Air[I],3.)));
        Check(Dented==(T.DentCM(I)>0.) && V[4]>=Late-1.e-6 && V[4]<=Full+1.e-6 &&
              (Dented || std::abs(V[4]-Full)<1.e-6),"contact outside range");
        std::cout<<Id<<','<<Side<<','<<Wet<<','<<Camber<<','<<Tick<<','<<T.Belt[I].Wear<<','
                 <<P.Location.Z<<','<<PosadkaTyres::MaterialDrop(T,I)<<','<<T.Flange(I)<<','
                 <<P.Scale.Y<<','<<P.Scale.X<<','<<Up.X<<','<<Up.Y<<','<<Up.Z<<','
                 <<T.Air[I]<<','<<B.Loss()<<','<<B.Shift<<','<<B.Angle<<','<<B.Arc<<','<<V[4]<<','
                 <<When<<','<<Rise<<','<<Speed<<','<<Impulse<<','<<Work<<','<<Car.Spin[I]<<','
                 <<C.Tear<<','<<C.Angle<<','<<Plane.X<<','<<Plane.Y<<','<<Plane.Z<<','
                 <<(Id==PosadkaNiva::Model)<<','<<Late<<','<<Full<<','<<Car.Travel[I]<<','<<Car.SupportDrop[I];
        for (const auto Value:T.RimProfile(I)) std::cout<<','<<Value;
        std::cout<<'\n';
    }
    const auto Flange=T.Flange(I);
    Check(RepairError(Car,I,Pos)<1.e-7,"wrong repaired travel");
    T.Restore();
    Car.SetTornContact(I,true);
    Check(!State.bProjected && Surface.CPD[4]==0.f && !T.Damaged() && T.RimProfile(I)==PosadkaTyres::Damage::RimData{} &&
          T.Flange(I)==Flange && !T.DentCM(I) && T.Air[I]==1.,"repair failed");
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    int Rise=0;
    const auto End=Argv[1]+std::string_view(Argv[1]).size();
    const auto Parsed=std::from_chars(Argv[1],End,Rise);
    if (Parsed.ec!=std::errc{} || Parsed.ptr!=End || Rise<60 || Rise>140) return 2;
    std::cout<<std::setprecision(13);
    for (int Id:{PosadkaLineup::Torp,PosadkaNiva::Model}) for (int Side:{-1,1}) for (int Wet:{0,1})
    for (int Camber:{0,10,20}) for (int When:{0,24,28,32,36,40}) for (int Hz:{120,60,30})
        DentRun(Id,Side,Wet,Camber,Hz,When,When ? Rise : 0);
    return std::cout ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
