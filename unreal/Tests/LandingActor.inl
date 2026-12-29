// Сначала свободное движение над плоскостью с зазором 27 см. Дальше
// только Step, в том числе определение контакта, утечка, наклон и ход стоек.
#include <fstream>

static std::ofstream Poses;
static void WheelPose(APosadkaCar& Car,FVector Pos,int Tick)
{
    const auto& T=Car.Drive.Tyres;
    const auto& B=T.Bead[0];
    const auto& C=T.Carcass[0];
    const auto Body=Car.RoadRotation().Quaternion();
    const auto& Hub=Car.Wheels[0]->pose;
    // LandingWheelView and TreadSeat zero CPD 8..19 and 28..31.
    // Fail if this landing starts to dent the rim or pinch the casing.
    for (float Value:T.RimProfile(0))
        if (Value!=0.f) throw std::runtime_error("wheel export needs a rim profile");
    if (C.SecondTear!=0. || Car.bArchPressed[0])
        throw std::runtime_error("wheel export needs another tear or arch pressure");
    auto& Surface=*Car.TornWheel[0];
    auto& P=Surface.Pose;
    P.Rotation=Body*Hub.GetRotation();
    P.Location=Pos+Body.RotateVector(Hub.GetLocation());
    P.Scale={T.RimScale,PosadkaLineup::WheelWidthScale(Car.Variant),T.RimScale};
    const auto Up=P.Rotation.UnrotateVector(FVector::UpVector);
    const auto Forward=P.Rotation.UnrotateVector(FVector::ForwardVector);
    if (C.Tear>0.) Car.SetTornContact(0,true);
    const double Distance=(P.Location.Z-P.Location.X*Car.Map.Slope)/std::hypot(1.,Car.Map.Slope);
    Poses<<Tick<<','<<T.Air[0]<<','<<C.Tear<<','<<C.Angle<<','<<PosadkaTyres::MaterialDrop(T,0)<<','
         <<T.Flange(0)<<','<<B.Shift<<','<<B.Angle<<','<<B.Arc<<','<<P.Scale.X<<','<<P.Scale.Y<<','
         <<Up.X<<','<<Up.Y<<','<<Up.Z<<','<<Forward.X<<','<<Forward.Y<<','<<Forward.Z<<','<<Distance;
    for (const auto Value:Surface.CPD) Poses<<','<<Value;
    Poses<<','<<Surface.Rebound<<'\n';
}

static void Landing(int Id,int Wet,int Hz,double Slope,double Vz,const char* Name)
{
    APosadkaCar Car;
    Setup(Car,Id,0);
    BeadTest::Rig Stock(Id,-1,Wet,BeadTest::Impact::Stock);
    auto& D=Car.Drive;
    D=Stock.D;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Vx=40.;
    D.Vz=Vz;
    D.Pitch=std::atan(Slope);
    Car.Map.Slope=Slope;
    const bool Capture=Poses.is_open() && Id==PosadkaLineup::Torp && !Wet && Hz==120 && Slope==.18;
    UProceduralMeshComponent Wheel;
    if (Capture)
    {
        Car.TornWheel[0]=&Wheel;
        Car.TornState[0].bStamped=Car.TornState[0].bHeel=true;
    }
    Car.Arches=Stock.Arch;
    FVector Pos{0.,0.,27.};
    double Time=0.;
    int Tick=0,First=0;
    unsigned Expected=0;
    for (int Frame=0;Frame<32*Hz/120;++Frame)
    {
        Time+=float(1./Hz);
        while (Time>=PosadkaDrive::StepTime)
        {
            Time-=PosadkaDrive::StepTime;
            ++Tick;
            const double Vertical=D.Vz,Speed=D.Vx;
            const double Normal=(Slope*Speed-Vertical)/std::hypot(1.,Slope);
            Car.Step(Pos,{});
            unsigned Touch=0;
            for (int I=0;I<4;++I) if (Car.ContactPatch[I]) Touch|=1u<<I;
            if (Touch && !First)
            {
                if (Tick<2 || Touch!=15u) throw std::runtime_error("invalid initial contact");
                First=Tick;
                // Независимая проекция на нормаль плоскости. Одинаковый
                // первый удар для всех осей с учётом разных масс и профиля.
                auto Ref=Stock.D.Tyres;
                for (int I=0;I<4;++I)
                    Ref.Strike(I,PosadkaTyres::Failure::BottomOut,Normal,Car.Arches.MassAt(D,I),
                               Car.Arches.Section(D,I),0.);
                Expected=Ref.Mask;
            }
            if (!std::isfinite(Pos.Z+Normal+Speed+D.Tyres.Air[0])) throw std::runtime_error("invalid motion");
            std::cout<<Id<<','<<Wet<<','<<Hz<<','<<Name<<','<<Tick<<','<<Slope<<','<<Speed<<','
                     <<Vertical<<','<<Normal<<','<<Touch<<','<<First<<','<<Expected<<','<<D.Tyres.Mask
                     <<','<<D.Tyres.Air[0]<<','<<D.Tyres.Air[2]<<','<<Pos.X<<','<<Pos.Z<<'\n';
            if (Time<PosadkaDrive::StepTime)
            {
                Car.Present(Pos);
                if (Capture) WheelPose(Car,Pos,Tick);
            }
        }
    }
    if (!First || Tick!=32) throw std::runtime_error("missed landing");
}

// Короткие проверки Step идут отдельно от CSV. Уклон при 40 м/с
// достаточен для пробоя обеих осей, пока машина движется горизонтально.
static bool ContactCheck(int Wet,unsigned Axle,bool AirStart,int Gaps=1)
{
    constexpr int Id=PosadkaLineup::Torp;
    APosadkaCar Car;
    Setup(Car,Id,0);
    BeadTest::Rig Stock(Id,-1,Wet,BeadTest::Impact::Stock);
    Car.Drive=Stock.D;
    Car.Arches=Stock.Arch;
    // Стенд BeadRig по умолчанию начинает с отметки ровного пола.
    for (auto& Wheel:Car.Arches.Wheel) Wheel.WasDown=false;
    Car.Drive.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    Car.Map.Slope=.25;
    Car.Drive.Vx=40.;
    Car.Drive.Pitch=std::atan(Car.Map.Slope)+(Axle==3 ? -.055 : Axle==12 ? .055 : 0.);
    FVector Pos{0.,0.,Axle ? 27. : AirStart ? 20. : 11.};
    const char* Name=Axle==3 ? "front" : Axle==12 ? "rear" : AirStart ? "air-inside" : "held-inside";
    bool Ok=true;
    const int Confirm=2+Gaps;
    for (int Tick=1;Tick<=Confirm+2;++Tick)
    {
        // При старте луча внутри поверхности точка и нормаль выглядят
        // правдоподобно, но не подтверждают ни отрыв, ни новый удар.
        Car.Map.Inside=!Axle && Tick>=2 && Tick<Confirm;
        Car.Step(Pos,{});
        unsigned Touch=0;
        for (int I=0;I<4;++I) if (Car.ContactPatch[I]) Touch|=1u<<I;
        if (Axle && !Touch) continue;
        if (Axle && (Tick==1 || Touch!=Axle)) throw std::runtime_error("missed single axle");
        if (!Axle && !Car.Map.Inside && Touch!=(Tick==1 && AirStart ? 0u : 15u))
            throw std::runtime_error("invalid contact history");
        if (Car.Map.Inside && Touch) Ok=false;
        const unsigned Expected=Axle ? Axle : AirStart && Tick==Confirm ? 15u : 0u;
        const unsigned Mask=Car.Drive.Tyres.Mask;
        Ok=Ok && Mask==Expected;
        if (Axle || Tick==Confirm || Mask!=Expected)
            std::cerr<<Name<<" wet="<<Wet<<" step="<<Tick<<" touch="<<Touch
                     <<" expected="<<Expected<<" mask="<<Mask<<'\n';
        if (Axle || Tick==Confirm) return Ok;
    }
    throw std::runtime_error("no single axle contact");
}

// Расстояние до той же опоры после горизонтального движения за шаг.
// Проверяем плавное включение контрольного луча в обоих направлениях
// и отсутствие притягивания неподдерживаемого колеса к спуску.
static bool StrokeSweep(bool Loaded)
{
    APosadkaCar Car;
    Setup(Car,PosadkaLineup::Torp,0);
    BeadTest::Rig Stock(PosadkaLineup::Torp,-1,0,BeadTest::Impact::Stock);
    Car.Drive=Stock.D;
    Car.Map.Slope=.18;
    Car.Drive.Pitch=std::atan(Car.Map.Slope);
    const double Nz=1./std::hypot(1.,Car.Map.Slope);
    Car.RimFloor[0]=FPlane({0.,0.,0.},{-Car.Map.Slope*Nz,0.,Nz});
    Car.ContactPatch[0]=Loaded;
    double Last=0.,Jump=0.,Error=0.;
    for (int Step=-300;Step<=300;++Step)
    {
        const double Delta=.005*Step;
        const FVector Pos{Delta/(Car.Map.Slope*Nz),0.,0.};
        const double Got=Car.DrawRimStroke(0,Pos,Car.WheelBase(0),Car.HubAngle(0));
        if (!std::isfinite(Got)) return false;
        if (Step>-300) Jump=std::max(Jump,std::abs(Got-Last));
        if (std::abs(Delta)>=1. || std::abs(Delta)<=.5 || (!Loaded && Delta<0.))
        {
            const double Expected=std::abs(Delta)<=.5 || (!Loaded && Delta<0.) ? 0. : Delta;
            Error=std::max(Error,std::abs(Got-Expected));
        }
        Last=Got;
    }
    std::cerr<<"supported="<<Loaded<<" max_step_mm="<<10.*Jump<<" error_mm="<<10.*Error<<'\n';
    return Jump<.02 && Error<1.e-6;
}

int main(int Argc,char** Argv)
{
    if (Argc==2)
    {
        Poses.exceptions(std::ios::badbit|std::ios::failbit);
        Poses.open(Argv[1]);
        Poses<<std::setprecision(16)<<"tick,air,tear,site,drop,flange,shift,angle,arc,scale,width,ux,uy,uz,"
            "fx,fy,fz,height,c20,c21,c22,c23,weight,rebound\n";
    }
    std::cout<<std::setprecision(14)<<"id,wet,hz,trial,tick,slope,vx,vz,normal,touch,first,expected,mask,front_air,rear_air,x_cm,z_cm\n";
    for (int Id=0;Id<PosadkaLineup::Count;++Id)
        for (int Wet:{0,1}) for (int Hz:{120,60,30})
        {
            Landing(Id,Wet,Hz,.18,0.,"rise");
            Landing(Id,Wet,Hz,.25,1.,"ascending");
            Landing(Id,Wet,Hz,.12,.2,"soft");
            Landing(Id,Wet,Hz,-.10,-13.,"descent");
            Landing(Id,Wet,Hz,0.,-9.,"flat");
            Landing(Id,Wet,Hz,.35,6.,"oblique");
        }
    bool Ok=true;
    for (int Wet:{0,1})
    {
        for (unsigned Axle:{3u,12u}) Ok=ContactCheck(Wet,Axle,true) && Ok;
        for (int Gaps:{1,2,3,5})
            for (bool Air:{false,true}) Ok=ContactCheck(Wet,0,Air,Gaps) && Ok;
    }
    for (bool Loaded:{false,true}) Ok=StrokeSweep(Loaded) && Ok;
    return Ok ? 0 : 5;
}
