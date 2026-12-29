// Planar 2114 test. A 12 m/s transverse blow on a supported stationary wheel.
// Isolate tyre response. The chassis is not pushed sideways by the fixture.
static void Strike(const char* Filename,bool Finite)
{
    constexpr int Id=PosadkaLineup::Torp;
    APosadkaCar Car;
    Setup(Car,Id,0);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    BeadTest::Rig Stock(Id,-1,0,BeadTest::Impact::Stock);
    auto& D=Car.Drive;
    D=Stock.D;
    D.Vx=0.;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Arches=Stock.Arch;
    UProceduralMeshComponent Surface;
    Car.TornWheel[0]=&Surface;
    Car.TornState[0].bStamped=Car.TornState[0].bHeel=true;
    constexpr double Speed=12.,Half=.09;
    const auto W=.01*Car.Arches.Wheel[0].Width;
    const auto Centre=Stock.H[0]+PosadkaDamage::Point{0.,-W,D.Spec.WheelRadius+.02};
    for (int I=0;I<4;++I)
        PosadkaDamage::Wheelhouse::StrikeAt(D,I,Stock.H[I],Centre,{0.,1.,0.},
            .01*Car.Arches.Wheel[I].Width,Speed,.18,0.,0.,Finite ? Half : 0.);
    FVector Pos{};
    Poses.open(Filename);
    Poses<<std::setprecision(16)<<"tick,air,tear,site,drop,flange,shift,angle,arc,scale,width,ux,uy,uz,"
        "fx,fy,fz,height,c20,c21,c22,c23,weight,rebound\n";
    for (int Tick=1;Tick<=36;++Tick)
    {
        Car.Step(Pos,{});
        Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
        Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
        Car.Present(Pos);
        if (!Car.ContactPatch[0] || D.Tyres.Bare(0) || D.Tyres.Mask!=unsigned(Finite))
            throw std::runtime_error("unexpected tyre contact or failure");
        WheelPose(Car,Pos,Tick);
    }
    Poses.close();
}

int main(int Count,char** Args)
{
    if (Count!=3) return 2;
    Poses.exceptions(std::ios::badbit|std::ios::failbit);
    Strike(Args[1],false);
    Strike(Args[2],true);
}
