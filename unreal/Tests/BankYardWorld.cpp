// Код PosadkaBankYardWorld.cpp выполняется целиком, UE заменён стендом.
#include "PosadkaBankYard.h"
#include "PosadkaBankYardSet.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <limits>
#include <type_traits>

namespace R=PosadkaBankYard::Road;
namespace FMath
{
double RadiansToDegrees(double A){return A*180./std::numbers::pi;}
}
struct FVector
{
    double X,Y,Z;
    FVector operator+(FVector B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    FVector operator-(FVector B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    static double DistSquared2D(FVector A,FVector B)
    {
        const auto D=A-B;
        return D.X*D.X+D.Y*D.Y;
    }
};
struct FRotator {double Pitch,Yaw,Roll;};
struct Life {bool Live=true;};
bool IsValid(const Life* V){return V && V->Live;}
struct Vehicle:Life
{
    FVector At;
    FVector GetActorLocation() const {return At;}
};
struct FHitResult {bool bStartPenetrating=false; FVector ImpactNormal,ImpactPoint;};
enum Channel {ECC_WorldStatic,Other};
struct FCollisionObjectQueryParams {Channel Mask;};
struct FCollisionQueryParams {int Id; bool Precise; Vehicle* Ignore;};
#define SCENE_QUERY_STAT(X) 35
enum class Fault {None,NoHit,BadSlope,Overlap,NaN,Spawn,Mesh,Section};
class UProceduralMeshComponent:public Life
{
public:
    bool Visible=false,Section=false;
    bool GetProcMeshSection(int I) const {assert(!I);return Section;}
    void SetVisibility(bool V){assert(Section);Visible=V;}
};
class USceneComponent:public Life
{
public:
    bool Registered=false;
    FVector At{};
    FRotator Rot{};
    UProceduralMeshComponent Skin;
    void SetWorldLocationAndRotation(FVector P,FRotator A){At=P;Rot=A;}
    void RegisterComponent(){Registered=true;}
};
struct AActor:Life
{
    USceneComponent Holder;
    USceneComponent* Root=nullptr;
    void SetRootComponent(USceneComponent* Value){assert(Value==&Holder);Root=Value;}
    void Destroy()
    {
        assert(Live);
        Live=Holder.Live=Holder.Skin.Live=false;
    }
};
template<class T>T* NewObject(AActor* Actor)
{
    static_assert(std::is_same_v<T,USceneComponent>);
    assert(IsValid(Actor));
    return &Actor->Holder;
}
namespace PosadkaStory
{
static Fault Failure{};
UProceduralMeshComponent* MakeProp(USceneComponent* Root,const Handset::Mesh& M,const Handset::Mesh* Moving)
{
    assert(Root->Registered && !M.Indices.empty() && !Moving);
    assert(FVector::DistSquared2D(Root->At,{R::Repair.X*100.,R::Repair.Y*100.,0.})<.00001);
    assert(std::abs(Root->Rot.Yaw-90.)<.0001 && Root->At.Z==0.);
    if (Failure==Fault::Mesh) return nullptr;
    Root->Skin.Section=Failure!=Fault::Section;
    return &Root->Skin;
}
}
struct Scene
{
    std::deque<AActor> Sites;
    double Time=0.;
    int Rays=0;
    Vehicle Player;
    template<class T>T* SpawnActor()
    {
        static_assert(std::is_same_v<T,AActor>);
        if (PosadkaStory::Failure==Fault::Spawn) return nullptr;
        return &Sites.emplace_back();
    }
    double GetTimeSeconds() const {return Time;}
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector A,FVector B,
                                     FCollisionObjectQueryParams Objects,FCollisionQueryParams Params)
    {
        const auto Fail=PosadkaStory::Failure;
        assert(Params.Id==35 && Params.Precise && Params.Ignore==&Player && Objects.Mask==ECC_WorldStatic);
        const double X=A.Y-100.*R::Repair.Y,Y=100.*R::Repair.X-A.X;
        assert(A.X==B.X && A.Y==B.Y && A.Z==290. && B.Z== -90.);
        assert(X>=-661. && X<=421. && std::abs(Y)<=366.);
        ++Rays;
        Hit.bStartPenetrating=Fail==Fault::Overlap;
        Hit.ImpactNormal={0.,0.,Fail==Fault::BadSlope ? .1:1.};
        Hit.ImpactPoint={A.X,A.Y,Fail==Fault::NaN ? std::numeric_limits<double>::quiet_NaN():84.-.03*X-.02*Y};
        return Fail!=Fault::NoHit;
    }
};
struct APosadkaMode
{
    Scene Stage;
    Scene* GetWorld(){return &Stage;}
    Vehicle* Car=&Stage.Player;
    bool bChapters=true,Walker=false,bGarage=false,bMap=false;
    struct {struct {int Page=53;} Book;} Chapters;
    AActor* YardWorks=nullptr;
    double YardRetryAt=0.;
    void ClearBankYard();
    void UpdateBankYard();

    void At(double Metres)
    {
        Car->At={R::Repair.X*100.+Metres*100.,R::Repair.Y*100.,180.};
        UpdateBankYard();
    }
};
#include "BankYardWorld.inl"

int main()
{
    for (const auto Fail:{Fault::NoHit,Fault::BadSlope,Fault::Overlap,Fault::NaN,Fault::Spawn,Fault::Mesh,Fault::Section})
    {
        APosadkaMode M;
        auto& S=M.Stage;
        PosadkaStory::Failure=Fail;
        M.At(35.);
        assert(!M.YardWorks && S.Rays && M.YardRetryAt==1.);
        for (const auto& Site:S.Sites) assert(!Site.Live && !Site.Holder.Skin.Live);
        const int Initial=S.Rays;
        PosadkaStory::Failure=Fault::None;
        S.Time=.99;M.At(35.);assert(!M.YardWorks && S.Rays==Initial);
        S.Time=1.;M.At(35.);assert(IsValid(M.YardWorks) && S.Rays==Initial+91);
        M.ClearBankYard();M.ClearBankYard();assert(!M.YardWorks && !M.YardRetryAt);
    }
    std::puts("hz,attempts,sites,rays,failures_checked");
    for (int Hz:{30,60,120})
    {
        APosadkaMode M;
        auto& S=M.Stage;
        M.At(110.1); M.At(7.);
        M.bMap=true;M.At(29.);M.bMap=false;
        M.bGarage=true;M.At(29.);M.bGarage=false;
        M.Walker=true;M.At(29.);M.Walker=false;
        M.Chapters.Book.Page=52;M.At(29.);M.Chapters.Book.Page=53;
        assert(!M.YardWorks && !S.Rays);
        M.At(110.);
        auto* First=M.YardWorks;
        assert(IsValid(First) && First->Holder.Skin.Visible && S.Rays==91);
        for (int I=1;I<=Hz*30;++I)
        {
            S.Time=double(I)/Hz;
            M.At(110.-8.*S.Time);
            assert(M.YardWorks==First && IsValid(First) && S.Rays==91);
        }
        M.At(145.1);assert(!M.YardWorks && !First->Live);
        M.At(100.);auto* Second=M.YardWorks;
        assert(IsValid(Second) && S.Rays==182);
        M.Chapters.Book.Page=54;M.At(42.);assert(M.YardWorks==Second);
        M.At(85.1);assert(!M.YardWorks && !Second->Live);
        M.Chapters.Book.Page=53;M.At(40.);
        assert(IsValid(M.YardWorks) && S.Rays==273);
        M.Car=nullptr;M.UpdateBankYard();
        for (const auto& A:S.Sites) assert(!A.Live);
        std::printf("%d,%d,%zu,%d,7\n",Hz,Hz*30,S.Sites.size(),S.Rays);
    }
}
