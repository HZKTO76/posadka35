// Тестовый компонент хранит реальные float32 CPD и считает обращения.
#include <stdexcept>
#include <array>
FVector operator*(FVector A,FVector B) { return {A.X*B.X,A.Y*B.Y,A.Z*B.Z}; }
struct FTransform
{
    FQuat Rotation{};
    FVector Location{},Scale{1.,1.,1.};
    FVector TransformPosition(FVector V)const{return Location+Rotation.RotateVector(V*Scale);}
    FQuat GetRotation()const{return Rotation;}
    FVector GetLocation()const{return Location;}
    FVector GetScale3D()const{return Scale;}
};
struct UProceduralMeshComponent
{
    FTransform Pose{};
    float Rebound=0.f;
    int ReboundWrites=0;
    std::array<float,5> CPD{};
    int Writes=0,LastIndex=INDEX_NONE;
    const FTransform& GetComponentTransform()const{return Pose;}
    void SetCustomPrimitiveDataFloat(int Index,float Value)
    {
        if (Index==27) { Rebound=Value; ++ReboundWrites; return; }
        CPD.at(Index-20)=Value;
        LastIndex=Index;
        ++Writes;
    }
};
struct World
{
    FVector Point{},Normal=FVector::UpVector;
    mutable int Rays=0;
    bool Missing=false,Inside=false;
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams&)const
    {
        ++Rays;
        if (Missing) return false;
        const FVector V=B-A;
        const double Dot=FVector::DotProduct(V,Normal);
        if (std::abs(Dot)<1.e-10) return false;
        const double T=FVector::DotProduct(Point-A,Normal)/Dot;
        if (T<0. || T>1.) return false;
        Hit.ImpactPoint=A+V*T;
        Hit.ImpactNormal=Normal;
        Hit.bStartPenetrating=Inside;
        return true;
    }
};
struct APosadkaCar
{
    PosadkaDrive::State Drive;
    World Map;
    const World* GetWorld()const{return &Map;}
    bool ContactPatch[4]{},bInitialized=true,bParked=false;
    FPlane RimFloor[4]{};
    double SupportDrop[4]{},FreeTime[4]{};
    bool MissedFloor[4]{};
    struct FTornState { bool bBare=false,bStamped=false,bHeel=false,bProjected=false; };
    FTornState TornState[4]{};
    UProceduralMeshComponent* TornWheel[4]{};
    int32 Variant=3;
    bool bRackFitted=false;
    // DECLARATION
};

// METHOD

struct Trial
{
    APosadkaCar Car;
    UProceduralMeshComponent Surface;
    int I;
    explicit Trial(int Corner) : I(Corner)
    {
        Car.TornWheel[I]=&Surface;
        Car.TornState[I].bStamped=true;
        Car.ContactPatch[I]=true;
        Car.SupportDrop[I]=8.63;
        auto& T=Car.Drive.Tyres;
        T.StockFlange[I/2]=19.1;
        T.Pierce(I);
        T.Air[I]=0.;
        T.Carcass[I].Tear=1.;
        T.Bead[I].Shift=I%2 ? 1. : -1.;
        T.Bead[I].Arc=std::numbers::pi;
        T.Belt[I].Wear=.75;
        Surface.Pose.Location={147321.875+I*104.,-182035.75+I*80.,22.5};
        Car.Map.Point=Surface.Pose.Location-FVector{0.,0.,19.45};
        Confirm();
    }
    void Confirm()
    {
        Car.RimFloor[I]=FPlane(Car.Map.Point,Car.Map.Normal);
    }
    void Frame(const char* Test,int Rays,double Weight,bool OnRoad=true)
    {
        const auto& Pose=Surface.Pose;
        const auto& Map=Car.Map;
        const int Before=Map.Rays,Writes=Surface.Writes;
        const bool Applied=Car.TornState[I].bProjected;
        Car.SetTornContact(I,OnRoad);
        const int Count=Map.Rays-Before,Uploads=Surface.Writes-Writes;
        const auto& D=Surface.CPD;
        const bool Active=Weight>0.;
        double Worst=0.;
        if (Active)
        {
            // Независимая проверка знака и масштаба. Сравниваем
            // с расстоянием от преобразованных точек до дороги в мире.
            for (double R:{19.1,24.,28.48})
            for (double Y:{-8.925,0.,8.925})
            for (int K=0;K<12;++K)
            {
                const double A=K*std::numbers::pi/6.;
                const FVector P{R*std::cos(A),Y,R*std::sin(A)};
                const double Actual=P.X*D[0]+P.Y*D[1]+P.Z*D[2]+D[3];
                const double WorldCM=FVector::DotProduct(Pose.TransformPosition(P)-Map.Point,Map.Normal);
                if (!std::isfinite(Actual)) throw std::runtime_error("non-finite CPD");
                Worst=std::max(Worst,std::abs(WorldCM-Actual));
            }
        }
        std::cout<<Test<<','<<I<<','<<Active<<','<<Count<<','<<Uploads<<','<<D[4]<<','<<Worst*10000.<<'\n';
        if (Rays!=Count || Car.TornState[I].bProjected!=Active ||
            std::abs(D[4]-Weight)>1.e-6 || !std::isfinite(D[4]) || Worst>5.e-6 ||
            Uploads!=(Active ? 5 : Applied ? 1 : 0) ||
            (!Active && Applied && Surface.LastIndex!=24)) throw std::runtime_error(Test);
    }
};

template<class F> void Reject(int I,const char* Name,int Rays,F Change)
{
    Trial T(I);
    T.Frame("before",1,1.);
    Change(T);
    T.Frame(Name,Rays,0.);
    // Подтверждённое отключение не должно повторно загружать данные примитива.
    T.Frame("disabled",Rays,0.);
}

int main()
try
{
    std::cout<<std::setprecision(12)<<"case,corner,active,rays,writes,weight,error_um\n";
    for (int I=0;I<4;++I)
    {
        const double Side=I%2 ? 1. : -1.;
        Trial T(I);
        auto& P=T.Surface.Pose;
        for (const auto Scale:{FVector{1.,1.,1.},FVector{.91,1.18,.91},FVector{1.08,.83,1.08}})
        for (double Slope:{-.16,0.,.13})
        for (double Spin:{0.,.8,-1.6,std::numbers::pi,5.2})
        {
            P.Scale=Scale;
            P.Rotation=FRotator(3.,I<2 ? 76. : -21.,Side*6.).Quaternion()*FQuat(FVector::RightVector,Spin);
            auto& M=T.Car.Map;
            M.Normal=FRotator(Slope*31.,8.,Slope*55.*Side).Quaternion().GetUpVector();
            const FVector Prior=P.Location-FVector{0.,0.,20.};
            M.Point=Prior;
            T.Confirm();
            // После MoveSwept центр уже над другой точкой той же плоскости.
            P.Location=P.Location+FVector{12.,-7.,.65};
            T.Frame("roll",1,1.);
        }
        T.Car.Drive.Tyres.Bead[I].Shift=.99*Side;
        T.Car.Drive.Tyres.Belt[I].Wear=.03;
        T.Frame("partial",1,.25);
        T.Car.Map.Missing=true;
        T.Frame("lost",1,0.);
        T.Car.Map.Missing=false;
        T.Frame("found",1,.25);
        T.Frame("refit",0,0.,false);
        T.Frame("refit_again",0,0.,false);
        T.Frame("refitted",1,.25);
        T.Car.bParked=true;
        T.Frame("park",0,0.);
        T.Car.bParked=false;
        T.Frame("drive",1,.25);
        T.Car.Drive.Tyres.Restore();
        T.Frame("repair",0,0.);
        T.Car.TornWheel[I]=nullptr;
        T.Frame("missing_part",0,0.);
        Reject(I,"uninitialized",0,[](Trial& X){X.Car.bInitialized=false;});
        Reject(I,"ordinary",0,[](Trial& X){X.Car.TornState[X.I].bStamped=false;});
        Reject(I,"hidden",0,[](Trial& X){X.Car.TornState[X.I].bBare=true;});
        Reject(I,"no_touch",0,[](Trial& X){X.Car.ContactPatch[X.I]=false;});
        Reject(I,"no_floor",0,[](Trial& X){X.Car.RimFloor[X.I].Z=0.;});
        Reject(I,"no_support",0,[](Trial& X){X.Car.SupportDrop[X.I]=-1.;});
        Reject(I,"overturned",0,[](Trial& X){X.Car.Drive.Tyres.Overturned=true;});
        Reject(I,"tipping",0,[](Trial& X){X.Car.Drive.Tyres.Angle=.05;});
        Reject(I,"bare",0,[](Trial& X){X.Car.Drive.Tyres.Belt[X.I].Wear=1.;});
        Reject(I,"no_wear",0,[](Trial& X){X.Car.Drive.Tyres.Belt[X.I].Wear=0.;});
        Reject(I,"on_seat",0,[](Trial& X){X.Car.Drive.Tyres.Bead[X.I].Shift=.82;});
        Trial Early(I);
        auto& Tyres=Early.Car.Drive.Tyres;
        Tyres.Bead[I]={};
        Tyres.Belt[I]={};
        Early.Frame("original_heel",0,0.);
        Early.Car.TornState[I].bHeel=true;
        Tyres.Air[I]=1.;
        Early.Frame("full_pressure",0,0.);
        Tyres.Air[I]=.5;
        Early.Frame("deflating",1,.975*.875);
        Tyres.Air[I]=0.;
        Early.Frame("collapsed",1,.975);
        Early.Car.ContactPatch[I]=false;
        Early.Frame("lifted",0,0.);
        Early.Car.ContactPatch[I]=true;
        Tyres.Rims[I].Depth=.006;
        Tyres.Rims[I].FlangeCM=Tyres.Flange(I);
        Early.Frame("dented_heel",1,.975);
        Tyres.Rims[I]={};
        Tyres.Carcass[I]={};
        Early.Frame("spike_only",0,0.);
        Trial Trail(I);
        Trail.Car.Variant=PosadkaNiva::Model;
        Trail.Car.bRackFitted=true;
        const double Scale=PosadkaLineup::WheelScale(Trail.Car.Variant);
        Trail.Surface.Pose.Scale={Scale,1.,Scale};
        Trail.Frame("expedition",1,1.);
        Trail.Car.TornState[I].bStamped=false;
        Trail.Frame("expedition_modular",0,0.);
        Trail.Frame("expedition_modular_again",0,0.);
        Trail.Car.TornState[I].bStamped=true;
        Trail.Frame("expedition_stock",1,1.);
        Trail.Car.Drive.Tyres.Restore();
        Trail.Frame("expedition_repair",0,0.);
        Reject(I,"penetrating",1,[](Trial& X){X.Car.Map.Inside=true;});
        Reject(I,"steep",1,[](Trial& X){X.Car.Map.Normal={.8,0.,.6};});
        Reject(I,"new_normal",1,[](Trial& X){X.Car.Map.Normal=FQuat(FVector::ForwardVector,.11).GetUpVector();});
        for (double H:{-.31,.31,9.})
            Reject(I,"step",1,[=](Trial& X){X.Car.Map.Point.Z+=H;});
        Reject(I,"past_limit",1,[](Trial& X){X.Surface.Pose.Location.Z+=22.;});
        Reject(I,"too_close",1,[](Trial& X){X.Surface.Pose.Location.Z-=10.;});
        Reject(I,"on_side",1,[](Trial& X){X.Surface.Pose.Rotation=FQuat(FVector::ForwardVector,UE_DOUBLE_PI/2.);});
        Trial Near(I);
        Near.Car.Map.Point.Z+=.29;
        Near.Frame("continuous",1,1.);
    }
    return std::cout ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<"failed: "<<Error.what()<<'\n';
    return 1;
}
