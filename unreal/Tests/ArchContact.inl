// Удар о столб до начала первого кадра. Отдельный прогон для
// каждого расписания опроса. Состояние CPD проверяется после Tick.
static void Post(const std::filesystem::path& Root,int Side,double Speed,int Wet,int Hz)
{
    using BeadTest::Check;
    constexpr int Id=PosadkaLineup::Torp;
    APosadkaCar Car;
    Setup(Car,Id,0);
    const BeadTest::Rig Rig(Id,Side,Wet,BeadTest::Impact::Stock);
    const int I=Rig.I;
    auto& D=Car.Drive;
    D=Rig.D;
    D.Vx=12.;
    Car.Arches=Rig.Arch;
    auto& Body=Car.Bodies;
    Check(Body.Load(Id,DebrisFixture::Read(Root/"torp.soft")) && Body.Select(Id,Id),"torp");
    BumperTrials::Hit(Body,Id,Side,Speed,true);
    USceneComponent Stock,Cut;
    auto& Parts=Car.Wheels[I]->Children;
    Parts[0]=&Stock;
    UProceduralMeshComponent Surface;
    FVector Position{};
    bool Seen=false;
    int Tick=0;
    double Remaining=0.;
    for (int K=0;K<Hz;++K)
    {
        Remaining+=float(1./Hz);
        while (Remaining>=PosadkaDrive::StepTime)
        {
            ++Tick;
            Car.Step(Position,{});
            const bool Active=Body.Shell().Active();
            if (Active) Body.Shell().Step(PosadkaDrive::StepTime);
            if (Body.Panels().Active() || Body.Panels().HasDebris())
                Body.Panels().Step(PosadkaDrive::StepTime,Body.Shell(),{});
            Remaining-=PosadkaDrive::StepTime;
            if (Remaining>=PosadkaDrive::StepTime)
            {
                if (Active) Car.AlignMounts(true);
            }
            else
            {
                Check(Body.Refresh(),"grid");
                Car.AlignMounts(false);
            }
        }
        auto& T=D.Tyres;
        const auto& Cord=T.Carcass[I];
        const auto& Bead=T.Bead[I];
        const auto& W=Car.Arches.Wheel[I];
        Check(!T.Bare(I) && !T.Overturned && T.DentCM(I)==0. && !Cord.SecondTear &&
              !Bead.Shift && !(T.Mask&~(1u<<I)) && Car.ContactPatch[I],"outside fixture");
        if (Cord.Tear>0.)
        {
            Parts[1]=&Cut;
            Car.TornWheel[I]=&Surface;
            Car.TornState[I].bStamped=Car.TornState[I].bHeel=true;
        }
        const double Last=W.LastPinch;
        Car.Ride.Left=D.WheelAngle(Car.WheelBase(0).Y*.01);
        Car.Ride.Right=D.WheelAngle(Car.WheelBase(1).Y*.01);
        Car.Present(Position);
        const auto Road=Car.RoadRotation().Quaternion();
        const auto& Hub=Car.Wheels[I]->pose;
        auto& P=Surface.Pose;
        P.Rotation=Road*Hub.GetRotation();
        P.Location=Position+Road.RotateVector(Hub.GetLocation());
        P.Scale={T.RimScale,PosadkaLineup::WheelWidthScale(Id),T.RimScale};
        const auto Up=P.Rotation.UnrotateVector(FVector::UpVector);
        if (Cord.Tear>0.) Car.SetTornContact(I,true);
        const auto V=Stock.Press;
        Check(Last==W.LastPinch && (!Parts[1] || Cut.Press==V),"arch state");
        const double Depth=std::hypot(double(V[0]),double(V[1]));
        Seen|=Depth>0.;
        const double Spin=Car.Spin[I];
        if (Depth>0.)
        {
            const auto Dir=FQuat(FVector::RightVector,Spin).RotateVector({V[0],0.,V[1]});
            Check(std::abs(Dir.Z)<.00001 && Dir.X>0. && Depth<3.553,"turning dent");
        }
        const auto& Panel=Car.Body->pose;
        const auto Rotation=Panel.GetRotation().Inverse()*Hub.GetRotation();
        const auto Local=Panel.GetRotation().UnrotateVector(Hub.GetLocation()-Panel.GetLocation());
        std::cout<<Speed<<','<<Side<<','<<Wet<<','<<Tick<<','<<W.Pinch*100.<<','<<W.Roll<<','<<W.Force
            <<','<<Spin<<','<<T.Air[I]<<','<<Cord.Tear<<','<<Cord.Angle<<','<<PosadkaTyres::MaterialDrop(T,I)
            <<','<<T.Flange(I)<<','<<P.Location.Z<<','<<Up.X<<','<<Up.Y<<','<<Up.Z<<','<<Surface.CPD[4]
            <<','<<V[0]<<','<<V[1]<<','<<Depth<<','<<Local.X<<','<<Local.Y<<','<<Local.Z
            <<','<<Car.Toe[I]+Car.Ride.Angle(I)<<','<<P.Scale.Y<<','<<Surface.Rebound
            <<','<<Rotation.X<<','<<Rotation.Y<<','<<Rotation.Z<<','<<Rotation.W<<'\n';
    }
    Check(Tick==120 && Seen && (Speed==13. ? !D.Tyres.Mask :
        D.Tyres.Carcass[I].Cause==PosadkaTyres::Failure::Pinch && D.Tyres.Air[I]==0.),"rupture");
    Body.Repair();
    Car.Arches={};
    D.Tyres.Restore();
    Car.AlignMounts(false);
    Car.SetArchContact(I,0.,false);
    Check(Stock.Press==std::array<float,2>{} && Cut.Press==Stock.Press && !Car.bArchPressed[I],"stale pinch");
}

// Освобождение зазора, установка колеса и ремонт должны сбрасывать
// оба параметра. Контакт со сводом зависит от текущего хода подвески.
static void Changes()
{
    using BeadTest::Check;
    APosadkaCar Car;
    Setup(Car,PosadkaLineup::Torp,0);
    Car.Drive=BeadTest::Rig(PosadkaLineup::Torp,1,0,BeadTest::Impact::Stock).D;
    auto& Patch=Car.Arches.Wheel[1];
    USceneComponent Rubber;
    Car.Wheels[1]->Children[0]=&Rubber;
    const auto CheckAt=[&](double Stroke,double Spin,double X,double Z)
    {
        Car.Spin[1]=Spin;
        Car.SetArchContact(1,Stroke,false);
        const auto P=Rubber.Press;
        Check(std::abs(P[0]-X)<1.e-5 && std::abs(P[1]-Z)<1.e-5,"arch direction");
    };
    Patch.Gap.Top=6.;
    const double Press=3.552*std::tanh(2./3.552);
    CheckAt(4.,0.,0.,Press);
    CheckAt(4.,.5*std::numbers::pi,-Press,0.);
    CheckAt(-1.,0.,0.,0.);
    Patch.Gap.Tail=7.;
    CheckAt(0.,0.,-Press,0.);
    auto& T=Car.Drive.Tyres;
    T.Belt[1].Wear=1.;
    T.Belt[1].Damage.fill(1.f);
    Check(T.Bare(1),"bare");
    CheckAt(0.,0.,0.,0.);
    T.Restore();
    T.SetRim(0,2);
    Patch.Gap={};
    Rubber.Press={1.f,1.f};
    Car.SetArchContact(1,0.,true);
    Check(Rubber.Press==std::array<float,2>{},"refit");
}

int main(int Argc,char** Argv)
try
{
    if (Argc!=2) return 2;
    Changes();
    std::cout<<std::setprecision(16)<<"speed,side,wet,tick,pinch_cm,roll,force_n,spin,air,tear,phase,drop,flange,"
        "height,nx,ny,nz,weight,arch_x,arch_z,depth_cm,x,y,z,angle,width,rebound,qx,qy,qz,qw\n";
    for (double Speed:{13.,19.4,25.}) for (int Side:{-1,1}) for (int Wet:{0,1})
        for (int Hz:{120,60,30}) Post(Argv[1],Side,Speed,Wet,Hz);
    return std::cout.flush() ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
