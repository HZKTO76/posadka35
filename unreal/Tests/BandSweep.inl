// python3 -B Tests/PillarSweep.py --tyres
// Задаём только первый контакт бокса. Лучи, поворот ступицы, давление
// и нагружение каркаса проверяются в извлечённых MoveSwept и Crash.
static void Replay(int Id,int I,int Tilt,int Slope,double Gap)
{
    auto Ptr=std::make_unique<APosadkaCar>();
    auto& Car=*Ptr;
    Setup(Car,Id,0);
    const int Index=PosadkaLineup::Cars[Id].Base;
    Car.VehicleIndex=Index;
    const int Side=I%2 ? 1 : -1;
    BeadTest::Rig Stock(Id,Side,false,BeadTest::Impact::Stock);
    auto& D=Car.Drive;
    D=Stock.D;
    Car.Arches=Stock.Arch;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    auto& Body=Car.Bodies;
    std::ifstream File(std::string("Content/PosadkaData/runtime/")+Body.File(Index)+".soft",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    if (!Body.Load(Index,Bytes) || !Body.Select(Index,Id)) throw std::runtime_error("shell");
    D.Yaw=.63;
    D.Pitch=.06*Tilt;
    D.Roll=.08*Tilt;
    Car.Spin[I]=2.97*Side;
    Car.Body->pose.rotation=FQuat(FVector::ForwardVector,.025*Tilt);
    const auto Basis=Car.RoadRotation().Quaternion()*Car.Body->pose.rotation;
    const auto LocalHub=Car.Body->pose.InverseTransformPosition(Car.WheelBase(I));
    const double Height=LocalHub.Z+100.*D.Spec.WheelRadius+Gap;
    auto& Map=Car.Map;
    Map.Low=Height-9.;
    Map.High=Height+9.;
    Map.Origin=Height-7.;
    Map.Up=Basis.GetUpVector();
    const double Lean=.19*Slope;
    Map.Face=Basis.RotateVector({0.,-Side*std::cos(Lean),std::sin(Lean)});
    const auto Normal=Map.Face.GetSafeNormal2D();
    FVector Position{-105100.,-39987.,88.};
    const double Lateral=Side*PosadkaLineup::Layout(Id).Extent.Y;
    Map.Point=Position+Basis.RotateVector({LocalHub.X,Lateral,Map.Origin});
    D.Vx=-12.*Normal.X;
    D.Vy=-12.*Normal.Y;
    D.YawRate=0.;
    Car.MoveSwept(Position,-Normal);
    if (std::abs(Car.Measured.Z*100.-Height)>.09 || std::abs(Car.Half-.09)>.0009 || Car.MeasuredWidth!=.18)
        throw std::runtime_error("incorrect band");
    if (Car.ImpactAudio.Hits!=1 || !Body.Shell().Active()) throw std::runtime_error("no body response");
    const auto& T=D.Tyres;
    const auto& Cut=T.Carcass[I];
    const bool Expected=Gap==2.;
    const double Angle=std::remainder(Cut.Angle-Car.Spin[I],2.*std::numbers::pi);
    std::cout<<Id<<','<<I<<','<<Tilt<<','<<Slope<<','<<Gap<<','<<100.*Car.Measured.Z<<','<<200.*Car.Half<<','
             <<Map.Rays<<','<<T.Mask<<','<<Cut.Tear<<','<<Angle<<'\n';
    if (T.Mask!=(Expected ? 1u<<I : 0u) || (Cut.Tear>0.)!=Expected ||
        (Expected && (Cut.Cause!=PosadkaTyres::Failure::Sidewall || std::abs(Angle-std::numbers::pi/2.)>.04)))
        throw std::runtime_error("wrong tyre or phase");
    for (int K=0;K<4;++K)
        if (T.Air[K]!=1. || ((K!=I || !Expected) && (T.Carcass[K].Fatigue>0. || T.Bead[K].FlexJ>0.)))
            throw std::runtime_error("unwanted damage");
}
int main()
{
    std::cout<<"id,wheel,tilt,slope,gap_cm,centre_cm,span_cm,rays,mask,tear,angle_rad\n";
    for (int Id:{3,17}) for (int I=0;I<4;++I)
        for (int Tilt:{-1,0,1}) for (int Slope:{-1,0,1})
            for (double Gap:{2.,12.}) Replay(Id,I,Tilt,Slope,Gap);
}
