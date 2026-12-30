// Axis-aligned scene in centimetres. Probes see floor heights and a vertical wall.
// Floor queries and swept capsule blocking are independently configurable.
#pragma once
using int32=int32_t;
namespace FMath {int32 CeilToInt(double x){return int32(std::ceil(x));}}
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    double SizeSquared() const {return X*X+Y*Y+Z*Z;}
    static double DistSquared(FVector a,FVector b){return (a-b).SizeSquared();}
    static double DistSquared2D(FVector a,FVector b){a.Z=b.Z;return DistSquared(a,b);}
    static double Dist2D(FVector a,FVector b){return std::sqrt(DistSquared2D(a,b));}
};
struct FTransform
{
    FVector Origin;
    FVector TransformPosition(FVector p) const {return p+Origin;}
    FVector InverseTransformPosition(FVector p) const {return p-Origin;}
};
struct Object {bool Alive=true;};
bool IsValid(const Object* o){return o && o->Alive;}
template<class T> T* Cast(T* value){return value;}
struct FHitResult
{
    bool bStartPenetrating=false;
    FVector ImpactNormal{0,0,1},ImpactPoint;
    const Object* Actor=nullptr;
    const Object* GetActor() const {return Actor;}
};
struct FQuat {static constexpr int Identity=0;};
enum ECollisionChannel {ECC_Pawn};
struct FCollisionShape
{
    float Radius,Half;
    static FCollisionShape MakeSphere(float r){return {r,r};}
    static FCollisionShape MakeCapsule(float r,float half){return {r,half};}
};
struct FCollisionQueryParams
{
    const Object* Self;
    const Object* Ignore=nullptr;
    FCollisionQueryParams(int,bool,const Object* self):Self(self){}
    void AddIgnoredActor(const Object* actor){Ignore=actor;}
};
struct UWorld
{
    const Object *Self=nullptr,*Leader=nullptr,*Surface=nullptr;
    int Traces=0,Sweeps=0;
    double Height=0.,Normal=1.;
    bool Hole=false,NoBase=false,Wall=false,Overlap=false;

    bool LineTraceSingleByChannel(FHitResult& hit,FVector a,FVector b,ECollisionChannel,
                                  const FCollisionQueryParams& query)
    {
        ++Traces;
        assert(query.Self==Self && a.X==b.X && a.Y==b.Y && a.Z>b.Z);
        if (NoBase && a.X<1.) return false;
        if (Hole && a.X>=90. && a.X<=150.) return false;
        const double z=a.X>=90. ? Height : 0.;
        if (z>a.Z || z<b.Z) return false;
        hit.ImpactPoint={a.X,a.Y,z};
        hit.ImpactNormal.Z=Normal;
        hit.bStartPenetrating=Overlap;
        hit.Actor=Surface;
        return true;
    }
    bool SweepTestByChannel(FVector a,FVector b,int,ECollisionChannel,FCollisionShape body,
                            const FCollisionQueryParams& query)
    {
        assert(query.Self==Self && body.Radius==33.f);
        if (body.Half>body.Radius)
        {
            assert(body.Half==77.f && query.Ignore==Leader);
            ++Sweeps;
        }
        return Wall && std::min(a.X,b.X)-body.Radius<=140. && std::max(a.X,b.X)+body.Radius>=140.;
    }
};
