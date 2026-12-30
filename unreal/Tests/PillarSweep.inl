// Synthetic first box hit. All subsequent traces intersect an actual finite
// plane. The scripted box query does not test Chaos or the city collider.
#include "PosadkaImpactContacts.h"
#include "PosadkaImpactHeight.h"
constexpr int ECC_WorldDynamic=1,ECC_Pawn=2;
struct FCollisionObjectQueryParams
{
    explicit FCollisionObjectQueryParams(int=0){}
    void AddObjectTypesToQuery(int){}
};
struct FCollisionQueryParams
{
    bool bReturnFaceIndex=false;
    FCollisionQueryParams(int,bool,const void*){}
};
struct FCollisionShape
{
    FVector Extent;
    static FCollisionShape MakeBox(FVector V){return {V};}
};
struct APosadkaCivilCar:USceneComponent { FVector VelocityAt(FVector)const{return {};} };
struct APosadkaMode
{
    PosadkaTraffic::Pose* TrafficCar(APosadkaCivilCar*)const{return nullptr;}
    int PatrolVersion(APosadkaCivilCar*)const{return 0;}
};
struct FPrimitive
{
    unsigned Number=123;
    unsigned GetUniqueID()const{return Number;}
    FMaterial* GetMaterialFromCollisionFaceIndex(int,int&){return nullptr;}
};
struct FHitResult
{
    int FaceIndex=0;
    FVector ImpactPoint{},ImpactNormal{};
    double Time=.5,PenetrationDepth=0.;
    bool bStartPenetrating=false;
    FPrimitive* Component=nullptr;
    FPrimitive* GetComponent()const{return Component;}
    USceneComponent* GetActor()const{return nullptr;}
};
struct World
{
    mutable FPrimitive Surface,Nearby{124};
    mutable int Rays=0,Boxes=0,SpanBoxes=0;
    FVector Point,Face,Up;
    double Low=0.,High=0.,Origin=0.;
    bool Wall=false,Rack=false,Absent=false;
    double HalfSpan=18.,Post=0.,PostHalf=7.,PostTop=152.,Recess=0.;
    bool Separate=false,Local=false;
    template<class T> T* GetAuthGameMode()const{return nullptr;}
    bool SweepSingleByObjectType(FHitResult& Hit,FVector A,FVector B,FQuat Facing,const FCollisionObjectQueryParams&,
                                 FCollisionShape Shape,const FCollisionQueryParams&)const
    {
        if (Shape.Extent.Y==.5 && Shape.Extent.Z==.5)
        {
            if (++SpanBoxes>1) throw std::runtime_error("more than one hood strip");
            if (!Local || Absent || !Post) return false;
            const auto Along=FVector::CrossProduct(Up,Face);
            const auto X=Facing.RotateVector(FVector::ForwardVector);
            const auto D=B-A;
            if (std::abs(std::abs(FVector::DotProduct(X,Along))-1.)>1.e-6 ||
                (D+Face*20.).SizeSquared()>1.e-8 || !(Shape.Extent.X>1.9))
                throw std::runtime_error("misaligned hood strip");
            const auto Centre=(A+B)*.5;
            const double Z=Origin+FVector::DotProduct(Centre-Point,Up);
            const double Offset=FVector::DotProduct(Centre-Point,Along);
            const double L=std::max(Offset-Shape.Extent.X,Post-PostHalf);
            const double R=std::min(Offset+Shape.Extent.X,Post+PostHalf);
            if (L>R || Z>PostTop+.5 || Z<High-.5 || std::abs(Recess)>9.5) return false;
            Hit.ImpactPoint=Point+Up*(Z-Origin)+Along*((L+R)*.5)-Face*Recess;
            Hit.ImpactNormal=Face;
            Hit.Component=Separate ? &Nearby:&Surface;
            return true;
        }
        if (++Boxes!=(Rack ? 2:1)) return false;
        Hit.ImpactPoint=Point;
        Hit.ImpactNormal=Face;
        Hit.Component=&Surface;
        return true;
    }
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
        const FCollisionObjectQueryParams&,const FCollisionQueryParams&)const
    {
        ++Rays;
        const auto D=B-A;
        const double Den=FVector::DotProduct(D,Face);
        if (Absent || std::abs(Den)<1.e-8) return false;
        const double U=FVector::DotProduct(Point-A,Face)/Den;
        if (U<0. || U>1.) return false;
        const auto P=A+D*U;
        const auto Side=Local ? FVector::CrossProduct(Up,Face) : FVector::CrossProduct(FVector::UpVector,Face.GetSafeNormal2D());
        const double Across=FVector::DotProduct(P-Point,Side);
        if (std::abs(Across)>HalfSpan) return false;
        const double Z=Origin+FVector::DotProduct(P-Point,Up);
        Hit.ImpactNormal=Face;
        Hit.ImpactPoint=P;
        // Coplanar, unrelated collider outside this band.
        const bool Raised=Post && std::abs(Across-Post)<=PostHalf && !Separate;
        if (Raised && Z>High) Hit.ImpactPoint=P-Face*Recess;
        Hit.Component=Wall || (Z>=Low && Z<=(Raised ? PostTop:High)) ? &Surface : &Nearby;
        return true;
    }
};
// RUN
static void Replay(int Side,double Height,int Tilt,std::string_view Case)
{
    constexpr int Id=17;
    auto Ptr=std::make_unique<APosadkaCar>();
    auto& Car=*Ptr;
    Setup(Car,Id,0);
    Car.VehicleIndex=1;
    BeadTest::Rig Stock(Id,Side,false,BeadTest::Impact::Stock);
    Car.Drive=Stock.D;
    Car.Arches=Stock.Arch;
    auto& Body=Car.Bodies;
    std::ifstream File("Content/PosadkaData/runtime/klassik.soft",std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(File),{});
    if (!Body.Load(1,Bytes) || !Body.Select(1,Id)) throw std::runtime_error("21214");
    auto& Map=Car.Map;
    Map.Wall=Case=="wall";
    Map.Rack=Car.bRackFitted=Case=="rack";
    Map.Absent=Case=="miss";
    Map.Low=Height-9.;
    Map.High=Height+9.;
    Map.Origin=Height-7.;
    Car.Drive.Yaw=.63;
    Car.Drive.Pitch=.06*Tilt;
    Car.Drive.Roll=.08*Tilt;
    Car.Body->pose.rotation=FQuat(FVector::ForwardVector,.025*Tilt);
    const auto Basis=Car.RoadRotation().Quaternion()*Car.Body->pose.rotation;
    Map.Up=Basis.GetUpVector();
    Map.Face=Basis.RotateVector({0.,-double(Side),0.});
    const auto Normal=Map.Face.GetSafeNormal2D();
    FVector Position{-105100.,-39987.,88.};
    Map.Point=Position+Basis.RotateVector({-42.,82.*Side,Map.Origin});
    Car.Drive.Vx=-7.*Normal.X;
    Car.Drive.Vy=-7.*Normal.Y;
    Car.Drive.YawRate=0.;
    Car.MoveSwept(Position,-Normal);
    if (Case=="band")
    {
        if (std::abs(Car.Measured.Z*100.-Height)>.09 || std::abs(Car.Half-.09)>.0009 || Car.MeasuredWidth!=.18)
            throw std::runtime_error("missed rail");
    }
    else if (Car.Half!=0.) throw std::runtime_error("legacy face");
    if (Car.ImpactAudio.Hits!=1 || !Body.Shell().Active()) throw std::runtime_error("no impact");
    double Peak=0.,PeakZ=0.;
    for (int Step=0;Step<36;++Step)
    {
        auto& B=Body.Shell();
        if (B.Active()) B.Step(PosadkaDrive::StepTime);
        auto& Parts=Body.Panels();
        if (Parts.Active() || Parts.HasDebris()) Parts.Step(PosadkaDrive::StepTime,B,{});
        if (!Step) for (std::size_t I=0;I<B.Rest().size();++I)
        {
            const double Delta=Side*(B.Positions()[I]-B.Rest()[I]).X;
            if (Delta>Peak) {Peak=Delta;PeakZ=B.Rest()[I].Y;}
        }
    }
    if (Case=="band" && std::abs(PeakZ*100.-Height)>23.) throw std::runtime_error("incorrect load");
    std::cout<<Case<<','<<Side<<','<<Tilt<<','<<Height<<','<<100.*Car.Measured.Z<<','<<200.*Car.Half<<','
             <<Map.Rays<<','<<100.*PeakZ<<','<<Body.Shell().BrokenBeams()<<','<<Body.Panels().Broken(Side>0 ? 9:8)<<'\n';
}
int main()
{
    std::cout<<"case,side,tilt,hit_cm,centre_cm,span_cm,rays,first_peak_z_cm,broken,mask\n";
    for (int S:{-1,1}) for (double Height:{35.,76.,146.625})
    {
        for (int T:{-1,0,1}) Replay(S,Height,T,"band");
        for (auto C:{"wall","miss","rack"}) Replay(S,Height,0,C);
    }
}
