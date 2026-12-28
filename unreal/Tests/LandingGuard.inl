// Негативные пробы на реальных позах двух соседних шагов шасси.
// На каждый случай заново устанавливаем ранее видимый след в CPD24.
#include <cstring>
#include <tuple>
template<class T> static auto Bytes(const T& X)
{
    std::array<unsigned char,sizeof(T)> Data{};
    std::memcpy(Data.data(),&X,sizeof(T));
    return Data;
}

static void Probe(const APosadkaCar& Sample,const UProceduralMeshComponent& Surface,
                  int I,int Tick,int Wet,double Slope,double Bank)
{
    const bool Loaded=Sample.ContactPatch[I];
    const auto Roads=World::All;
    const auto& P=Surface.Pose.Location;
    const auto Ground=Sample.Map.Probe(P).ImpactPoint;
    const auto At=[&](double X,double Y,double Offset=0.)
    {
        Plane(X,Y,Ground.Z-Ground.X*X-Ground.Y*Y+Offset);
    };
    const auto Reject=[&](const char* Label,auto Change)
    {
        APosadkaCar Car=Sample;
        auto Part=Surface;
        Car.TornWheel[I]=&Part;
        Part.CPD[4]=.975f;
        Car.TornState[I].bProjected=true;
        Part.Writes=0;
        bool OnRoad=true;
        Change(Car,Part,OnRoad);
        const auto Before=[&](){
            return std::tuple{Bytes(Car.Drive),Bytes(Car.Arches),Bytes(Car.Travel),
                Bytes(Car.ContactPatch),Bytes(Car.SupportDrop),Bytes(Car.Spin),Bytes(Car.RimFloor)};
        };
        const auto State=Before();
        World::Calls=0;
        for (int K=0;K<2;++K)
        {
            Car.SetTornContact(I,OnRoad);
            Require(!Car.TornState[I].bProjected && Part.CPD[4]==0.f,Label);
            Require(Part.Writes==1 && Part.LastIndex==24,"redundant clear");
            Require(State==Before(),"presentation modified simulation");
        }
        std::cout<<Sample.Variant<<','<<I<<','<<Wet<<','<<Slope<<','<<Bank<<','<<Tick<<','
                 <<Loaded<<','<<Label<<','<<World::Calls<<','<<Part.Writes<<','<<Part.CPD[4]<<'\n';
        World::All=Roads;
        World::Penetrating=false;
    };
    Reject("missing",[](auto&,auto&,bool&){World::All.clear();});
    Reject("inside",[](auto&,auto&,bool&){World::Penetrating=true;});
    Reject("stale_floor",[&](auto& C,auto&,bool&){C.RimFloor[I].Z=0.;});
    Reject("steep",[&](auto&,auto&,bool&){At(1.5,0.);});
    Reject("edge",[&](auto&,auto&,bool&){At(Slope+.14,Bank);});
    Reject("up",[&](auto&,auto&,bool&){At(Slope,Bank,.31);});
    Reject("down",[&](auto&,auto&,bool&){At(Slope,Bank,-.31);});
    Reject("overturned",[](auto& C,auto&,bool&){C.Drive.Tyres.Overturned=true;});
    Reject("rolling",[](auto& C,auto&,bool&){C.Drive.Tyres.Angle=-.15;});
    Reject("garage",[](auto& C,auto&,bool&){C.bParked=true;});
    Reject("refit",[](auto&,auto&,bool& Active){Active=false;});
    Reject("init",[](auto& C,auto&,bool&){C.bInitialized=false;});
    Reject("repair",[](auto& C,auto&,bool&){C.Drive.Tyres.Restore();});
    Reject("puncture",[&](auto& C,auto&,bool&){C.Drive.Tyres.Restore();Require(C.Drive.Tyres.Pierce(I),"spike");});
    Reject("stripped",[&](auto& C,auto&,bool&){C.Drive.Tyres.Belt[I].Wear=1.;});
    Reject("unmarked",[&](auto& C,auto&,bool&){C.TornState[I].bStamped=false;});
    if (!Loaded)
        Reject("clear_air",[](auto&,auto& A,bool&){A.Pose.Location.Z+=10.;});
    // Чистое повторное измерение той же позы должно вернуть исходный вес.
    APosadkaCar Good=Sample;
    auto Part=Surface;
    Good.TornWheel[I]=&Part;
    Good.SetTornContact(I,false);
    Good.SetTornContact(I,true);
    Require(Part.CPD==Surface.CPD && (!Loaded || Part.CPD[4]>.9f),"contact recovery");
}

static void Run(int Id,int Side,int Wet,double grade,double cross)
{
    APosadkaCar Car;
    Setup(Car,Id,0);
    Car.VehicleIndex=PosadkaLineup::Cars[Id].Base;
    Car.bRackFitted=Id==PosadkaNiva::Model;
    Plane(grade,cross);
    BeadTest::Rig Hit(Id,Side,Wet,BeadTest::Impact::Sidewall,9.);
    auto& D=Car.Drive;
    const int I=Hit.I;
    D=Hit.D;
    D.Tyres.RimScale=PosadkaLineup::WheelScale(Id);
    D.Vx=10.;
    Car.Arches=Hit.Arch;
    UProceduralMeshComponent Surface;
    Car.TornWheel[I]=&Surface;
    Car.TornState[I].bStamped=Car.TornState[I].bHeel=true;
    const int Site=0;
    // GROUND
    auto Prior=Car;
    auto Last=Surface;
    for (int Step=1;Step<=56;++Step)
    {
        if (Step==9){Pos.Z+=26.;D.Vz=0.;}
        Car.Step(Pos,{});
        Car.Ride.Left=D.WheelAngle(.01*Car.WheelBase(0).Y);
        Car.Ride.Right=D.WheelAngle(.01*Car.WheelBase(1).Y);
        Car.Present(Pos);
        auto& P=Surface.Pose;
        const auto Body=Car.RoadRotation().Quaternion();
        const auto& Hub=Car.wheel[I].pose;
        P.Rotation=Body*Hub.GetRotation();
        P.Location=Pos+Body.RotateVector(Hub.GetLocation());
        P.Scale={D.Tyres.RimScale,PosadkaLineup::WheelWidthScale(Id),D.Tyres.RimScale};
        Car.SetTornContact(I,true);
        if (Step>9 && Car.ContactPatch[I] && !Prior.ContactPatch[I])
        {
            Probe(Prior,Last,I,Step-1,Wet,grade,cross);
            Probe(Car,Surface,I,Step,Wet,grade,cross);
            return;
        }
        Prior=Car;
        Last=Surface;
    }
    throw std::runtime_error("no landing");
}

int main()
{
    std::cout<<"id,corner,wet,grade,bank,tick,loaded,case,rays_two_calls,writes,weight\n";
    for (int Id:{3,17}) for(int Side:{-1,1}) for(int Wet:{0,1})
    {
        Run(Id,Side,Wet,0.,0.);
        Run(Id,Side,Wet,.03,-.02);
        Run(Id,Side,Wet,-.027,.031);
    }
}
