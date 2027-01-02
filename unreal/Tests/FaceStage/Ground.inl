// Only the engine boundary is simulated. Test the actual component-to-world
// transform requests, query flags and returned floor conversion in Hero.inl.
#define SCENE_QUERY_STAT(Name) 1
constexpr int ECC_Pawn=3;
struct FTransform
{
    FVector Location{344,-209,82};
    double Yaw=90;
    const FTransform& Rotator()const{return *this;}
    FVector TransformPosition(FVector V)const
    {
        const double R=Yaw*.017453292519943295;
        return {Location.X+std::cos(R)*V.X-std::sin(R)*V.Y,
                Location.Y+std::sin(R)*V.X+std::cos(R)*V.Y,Location.Z+V.Z};
    }
    FVector InverseTransformPosition(FVector V)const {return InverseTransformVectorNoScale(V-Location);}
    FVector InverseTransformVectorNoScale(FVector V)const
    {
        const double R=Yaw*.017453292519943295;
        return {std::cos(R)*V.X+std::sin(R)*V.Y,-std::sin(R)*V.X+std::cos(R)*V.Y,V.Z};
    }
};
struct FCollisionQueryParams {int Stat;bool Complex;const void* Ignore;};
struct FHitResult {bool bStartPenetrating=false;FVector ImpactPoint{},ImpactNormal{};};
struct FloorProbe
{
    const APosadkaCar* Vehicle=nullptr;
    mutable int Calls=0;
    mutable FVector Last[2]{};
    bool Raised=false,Miss=false,Inside=false,Steep=false;
    bool LineTraceSingleByChannel(FHitResult& Hit,FVector A,FVector B,int Channel,
                                  const FCollisionQueryParams& Query)const
    {
        assert(Channel==ECC_Pawn && Query.Ignore==this && !Query.Complex);
        assert(A.X==B.X && A.Y==B.Y && A.Z==104 && B.Z==58);
        Last[Calls++%2]=A;
        if (Miss) return false;
        const bool High=Raised && A.X>344.;
        Hit.bStartPenetrating=Inside;
        Hit.ImpactPoint={A.X,A.Y,80.+(High ? 8.+.125*(A.X-354.):0.)};
        Hit.ImpactNormal=Steep ? FVector{.8,0,.6}:High ?
            FVector{-1./std::sqrt(65.),0,8./std::sqrt(65.)}:FVector{0,0,1};
        return true;
    }
};
