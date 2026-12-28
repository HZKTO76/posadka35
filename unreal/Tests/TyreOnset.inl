// Первые 2,2 секунды заезда ReleaseActor. Тот же удар по боковине, но
// состояния пятки и давления берутся с каждого шага, включая начало утечки.
static void Capture(int Id,int Side,int Wet,int Camber,int Hz,bool Partial)
{
    APosadkaCar Car;
    Setup(Car,Id,Camber);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    Car.bRackFitted=Id==PosadkaNiva::Model;
    // Ускорение реакции сравниваем при одинаковой начальной прорези.
    // Находим порог одиночного удара по неповреждённой шине данной оси.
    double Speed=9.;
    if (Partial)
    {
        double Low=1.,High=16.;
        for (int K=0;K<25;++K)
        {
            const double Mid=.5*(Low+High);
            const BeadTest::Rig Probe(Id,Side,Wet,BeadTest::Impact::Sidewall,Mid);
            if (Probe.D.Tyres.Carcass[Probe.I].Tear>0.) High=Mid;
            else Low=Mid;
        }
        Speed=High*1.02;
    }
    BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall,Speed);
    const int I=Hit.I;
    auto& D=Car.Drive;
    D=Hit.D;
    D.Vx=65./3.6;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Arches=Hit.Arch;
    UProceduralMeshComponent Surface;
    Car.TornWheel[I]=&Surface;
    Car.TornState[I].bStamped=true;
    const bool Supported=Id==PosadkaLineup::Torp || Id==PosadkaNiva::Model;
    Car.TornState[I].bHeel=Supported;
    FVector Pos{};
    for (int Step=0;Step<264;++Step)
    {
        PosadkaDrive::Controls Input;
        if (Step>=60) Input.Steering=-Side;
        if (Step>=72 && Step<132) Input.Throttle=-1.;
        Car.Step(Pos,Input);
        Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
        Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
        if ((Step+1)%(120/Hz)) continue;
        Car.Present(Pos);
        const auto& T=D.Tyres;
        const auto& B=T.Bead[I];
        const auto& C=T.Carcass[I];
        if ((Partial ? !(C.Tear>.60 && C.Tear<.63) : C.Tear!=1.) || C.Angle!=0. || T.DentCM(I)!=0. || T.Bare(I) ||
            !Car.ContactPatch[I] || T.Overturned || T.Angle!=0.) throw std::runtime_error("invalid fixture");
        const auto Body=Car.RoadRotation().Quaternion();
        const auto& Hub=Car.Wheels[I]->pose;
        auto& P=Surface.Pose;
        P.Rotation=Body*Hub.GetRotation();
        P.Location=Pos+Body.RotateVector(Hub.GetLocation());
        P.Scale={T.RimScale,PosadkaLineup::WheelWidthScale(Id),T.RimScale};
        const auto Up=P.Rotation.UnrotateVector(FVector::UpVector);
        Car.SetTornContact(I,true);
        const auto& V=Surface.CPD;
        const double Late=PosadkaDrive::Smooth(.98,1.,B.Loss())*PosadkaDrive::Smooth(.01,.05,T.Belt[I].Wear);
        const double Goal=Supported ? std::max(Late,.975*(1.-std::pow(T.Air[I],3.))) : Late;
        if (std::abs(V[4]-Goal)>1.e-6) throw std::runtime_error("contact weight");
        if (V[4]>0. && (std::abs(V[0]-P.Scale.X*Up.X)>1.e-6 ||
            std::abs(V[1]-P.Scale.Y*Up.Y)>1.e-6 || std::abs(V[2]-P.Scale.Z*Up.Z)>1.e-6 ||
            std::abs(V[3]-P.Location.Z)>2.e-6)) throw std::runtime_error("road plane mismatch");
        std::cout<<Id<<','<<Side<<','<<Wet<<','<<Camber<<','<<Step+1<<','<<T.Belt[I].Wear<<','
                 <<P.Location.Z<<','<<PosadkaTyres::MaterialDrop(T,I)<<','<<T.Flange(I)<<','
                 <<P.Scale.Y<<','<<P.Scale.X<<','<<Up.X<<','<<Up.Y<<','<<Up.Z<<','
                 <<T.Air[I]<<','<<B.Loss()<<','<<B.Shift<<','<<B.Angle<<','<<B.Arc<<','<<V[4];
        if (Partial) std::cout<<','<<C.Tear<<','<<Speed;
        std::cout<<'\n';
    }
    D.Tyres.Restore();
    Car.SetTornContact(I,true);
    if (Surface.CPD[4]!=0.f || Car.TornState[I].bProjected) throw std::runtime_error("stale contact");
}

int main(int Argc,char**)
{
    std::cout<<std::setprecision(13);
    const bool Partial=Argc>1;
    for (int Id:{0,1,3,5,9,16,17,20,22,23})
    {
        if (Partial && Id!=PosadkaLineup::Torp && Id!=PosadkaNiva::Model) continue;
        for (int Side:{-1,1}) for (int Wet:{0,1}) for (int Camber:{0,10,20})
        for (int Hz:{120,60,30}) Capture(Id,Side,Wet,Camber,Hz,Partial);
    }
}
