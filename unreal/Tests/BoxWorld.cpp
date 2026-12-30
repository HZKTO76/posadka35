// bash Tests/BoxWorld.sh DIR. Настоящий PosadkaBoxWorld.cpp и геометрия.
// Вместо UE проверяем вызовы создания, размещения и удаления компонентов.
#include "PosadkaBoxYard.h"
#include "PosadkaSpotterPose.h"
#include "PosadkaStory.h"
#include "PosadkaFirstCamera.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <limits>
#include <type_traits>

static bool Near(double A,double B){return std::abs(A-B)<1.e-7;}
namespace FMath
{
double DegreesToRadians(double D){return std::numbers::pi*D/180.;}
double RadiansToDegrees(double R){return 180.*R/std::numbers::pi;}
}
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    FVector operator+(FVector V) const {return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V) const {return {X-V.X,Y-V.Y,Z-V.Z};}
    double Size() const {return std::hypot(X,Y,Z);}
};
struct FRotator {double Pitch=0.,Yaw=180.,Roll=0.;};
struct CarMock
{
    FVector At,Speed;
    FRotator Aim;
    struct
    {
        struct {double Pitch() const {return .004;}} Applied;
        double Clearance() const {return 153.;}
    } Ride;
    FVector GetActorLocation() const {return At;}
    FRotator GetActorRotation() const {return Aim;}
    FVector GetVelocity() const {return Speed;}
    FVector GetActorForwardVector() const {return {0.,0.,.011};}
    FVector GetActorRightVector() const {return {0.,0.,-.006};}
};

enum class Fail { None,NoTrace,Penetration,Slope,NotFinite,StepS,StepB,Spawn,Floor,Cones,Section,Hero };
enum class ECollisionEnabled { NoCollision,QueryOnly };
enum Channel { ECC_WorldStatic,Other };
struct FCollisionQueryParams {int Name; bool Complex; CarMock* Ignored;};
struct FCollisionObjectQueryParams {Channel Object;};
struct FHitResult {bool bStartPenetrating=false; FVector ImpactNormal{0.,0.,1.},ImpactPoint;};
#define SCENE_QUERY_STAT(X) 19
struct Life {bool Alive=true;};
static bool IsValid(const Life* Value){return Value && Value->Alive;}

template<class T> using TArray=std::vector<T>;
struct AActor;
class USceneComponent:public Life
{
public:
    AActor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    AActor* GetOwner() const {return Owner;}
    USceneComponent* GetAttachParent() const {return Parent;}
    template<class T> bool IsA() const
    {
        static_assert(std::is_same_v<T,UProceduralMeshComponent>);
        return Mesh;
    }
    bool Mesh=false;
    void DestroyComponent(){assert(Alive);Alive=false;}
    FVector At;
    FRotator Aim;
    bool Registered=false;
    void SetWorldLocationAndRotation(FVector P,FRotator R){At=P; Aim=R;}
    void RegisterComponent(){assert(!Registered); Registered=true;}
};
struct FProcMeshSection { bool bEnableCollision=false; size_t Indices=0; };
class UProceduralMeshComponent:public USceneComponent
{
public:
    UProceduralMeshComponent(){Mesh=true;}
    bool bUseComplexAsSimpleCollision=false,Visible=false,Missing=false;
    ECollisionEnabled Mode=ECollisionEnabled::NoCollision;
    Channel Object=Other;
    FProcMeshSection Section;
    int Updates=0;
    FProcMeshSection* GetProcMeshSection(int I){assert(I==0);return Missing ? nullptr:&Section;}
    void SetCollisionObjectType(Channel C){Object=C;}
    void SetCollisionEnabled(ECollisionEnabled E){Mode=E;}
    void SetProcMeshSection(int I,FProcMeshSection Data)
    {
        assert(!I && Data.Indices==Section.Indices && Data.Indices>0);
        Section=Data;
        ++Updates;
    }
    void SetVisibility(bool Value){Visible=Value;}
};
struct UPosadkaHero:public USceneComponent
{
    bool Visible=false,Friend=false,Loaded=true;
    int Slot=-1,Frames=0;
    PosadkaSpotter::Cue Cue;
    UProceduralMeshComponent Skin,Head,Foreign;
    USceneComponent Label;
    TArray<USceneComponent*> Parts{&Skin,&Head,&Foreign,&Label};
    void GetChildrenComponents(bool Nested,TArray<USceneComponent*>& Out)
    {
        assert(!Nested);
        Out=Parts;
    }
    void SetupAttachment(USceneComponent* Node){assert(Node && Node->Registered);Parent=Node;}
    void ForRecording(bool U,int N){assert(Parent && !Registered);Friend=U;Slot=N;}
    void SetRelativeLocation(FVector P){At=P;}
    void SetRelativeRotation(FRotator R){Aim=R;}
    void RegisterComponent()
    {
        assert(!Registered && Slot>=0);
        Registered=true;
        Owner=Parent->Owner;
        for (auto* Child:Parts)
        {
            Child->Parent=this;
            Child->Owner=Child==&Foreign ? nullptr:Owner;
        }
    }
    void SetVisibility(bool Value,bool Children){assert(Registered && Children);Visible=Value;}
    bool HasRole(bool U) const {return Visible && Friend==U && Loaded;}
    void SpotterTake(const PosadkaSpotter::Cue& Shot)
    {
        assert(IsValid(this) && HasRole(Friend) && Shot.T>Cue.T);
        ++Frames;
        Cue=Shot;
    }
    void DestroyComponent()
    {
        // UE отсоединяет дочерние меши, не уничтожая их вместе с родителем.
        for (auto* Child:Parts) Child->Parent=nullptr;
        USceneComponent::DestroyComponent();
    }
};
struct AActor:Life
{
    Fail Fault=Fail::None;
    USceneComponent Base;
    std::deque<UPosadkaHero> People;
    UProceduralMeshComponent Surface,Markers;
    int Props=0;
    void SetRootComponent(USceneComponent* Node){assert(Node==&Base);Base.Owner=this;}
    USceneComponent* GetRootComponent(){return &Base;}
    void Destroy()
    {
        assert(Alive);
        Surface.Alive=Markers.Alive=Base.Alive=Alive=false;
        for (auto& H:People) H.Alive=false;
    }
};
template<class T> T* NewObject(AActor* A)
{
    assert(IsValid(A));
    if constexpr (std::is_same_v<T,USceneComponent>) return &A->Base;
    else
    {
        static_assert(std::is_same_v<T,UPosadkaHero>);
        auto& H=A->People.emplace_back();
        H.Loaded=A->Fault!=Fail::Hero;
        return &H;
    }
}
namespace PosadkaStory
{
UProceduralMeshComponent* MakeProp(USceneComponent* Parent,const Handset::Mesh& Model,
                                   const Handset::Mesh* Moving)
{
    assert(IsValid(Parent) && Parent->Registered && !Moving);
    auto& A=*Parent->Owner;
    const bool Road=!A.Props++;
    assert(A.Props<=2 && !Model.Vertices.empty() && !Model.Indices.empty());
    if (A.Fault==(Road ? Fail::Floor:Fail::Cones)) return nullptr;
    auto& Prop=Road ? A.Surface:A.Markers;
    Prop.Missing=Road && A.Fault==Fail::Section;
    Prop.Section.Indices=Model.Indices.size();
    return &Prop;
}
}
struct WorldMock
{
    Fail Fault=Fail::None;
    CarMock Vehicle;
    int Rays=0;
    double Time=1.;
    std::deque<AActor> Actors;
    double GetTimeSeconds() const {return Time;}
    static double Level(double S,double B){return 121.+1.02*S-.24*B;}
    bool LineTraceSingleByObjectType(FHitResult& Hit,FVector Start,FVector End,
                                     FCollisionObjectQueryParams Objects,FCollisionQueryParams Query)
    {
        assert(Query.Complex && Query.Ignored==&Vehicle && Objects.Object==ECC_WorldStatic);
        const double S=63.-.01*Start.X,B=-1467.5-.01*Start.Y;
        assert(Near(Start.X,End.X) && Near(Start.Y,End.Y) && Start.Z==290 && End.Z==-90);
        ++Rays;
        Hit.ImpactPoint={Start.X,Start.Y,Level(S,B)};
        if (Fault==Fail::NoTrace && Near(S,8.) && Near(B,1.)) return false;
        if (Fault==Fail::Penetration) Hit.bStartPenetrating=true;
        if (Fault==Fail::Slope) Hit.ImpactNormal.Z=.859;
        if (Fault==Fail::NotFinite) Hit.ImpactPoint.Z=std::numeric_limits<double>::quiet_NaN();
        if (Fault==Fail::StepS && S>=17.) Hit.ImpactPoint.Z+=12.;
        if (Fault==Fail::StepB && B>=.5) Hit.ImpactPoint.Z-=12.;
        return true;
    }
    template<class T> T* SpawnActor()
    {
        if (Fault==Fail::Spawn) return nullptr;
        auto& A=Actors.emplace_back();
        A.Fault=Fault;
        return &A;
    }
};
struct APosadkaMode
{
    WorldMock Park;
    CarMock* Car=&Park.Vehicle;
    WorldMock* GetWorld(){return &Park;}
    bool bGarage=false,bMap=false,Walker=false;
    struct {struct {int Page=10;} Book;} Chapters;
    PosadkaStory::Campaign Story;
    PosadkaBox::Run BoxRun;
    PosadkaSpotter::Cue BoxCue;
    double BoxFootZ=0.,BoxRetryAt=0.;
    AActor* BoxSite=nullptr;
    UPosadkaHero* BoxGuide=nullptr;
    PosadkaBox::Pose BoxPosition() const;
    void CloseSpotter();
    bool ShowSpotter(float Dt);
    void UpdateBoxSite();
    void At(double S=0.,double B=0.)
    {
        Car->At={(63.-S)*100.,(-1467.5-B)*100.,WorldMock::Level(S,B)};
        UpdateBoxSite();
    }
};

#include "BoxWorld.inl"

static void Axes()
{
    APosadkaMode M;
    M.Car->At={5123.,-146694.,125.};
    M.Car->Speed={300.,400.,0.};
    M.Car->Aim.Yaw=-150.;
    const auto P=M.BoxPosition();
    assert(P.Valid() && Near(P.S,11.77) && Near(P.B,-.56));
    assert(Near(P.Ahead,std::sqrt(.75)) && Near(P.Side,.5));
    assert(Near(P.Kmh,18.) && Near(P.Under,1403.) && Near(P.Pitch,15.) && Near(P.Roll,-6.));
    M.Car->Aim.Yaw=180.;
    M.Car->Speed={};
    M.At(8.);
    M.At(17.);
    M.At(86.);
    M.Walker=true; M.At(); M.Walker=false;
    M.bGarage=true; M.At(); M.bGarage=false;
    M.bMap=true; M.At(); M.bMap=false;
    M.Chapters.Book.Page=9; M.At(); M.Chapters.Book.Page=10;
    M.At(NAN);
    assert(!M.BoxRun.Ready && !M.BoxSite && !M.Park.Rays && M.Park.Actors.empty());
    assert(!M.ShowSpotter(.1f));
    M.At(85.);
    assert(M.BoxSite && M.BoxRun.Ready && !M.BoxGuide);
}

static void CheckSite(const APosadkaMode& M)
{
    assert(M.BoxRun.Ready && IsValid(M.BoxSite));
    const auto& A=*M.BoxSite;
    const auto& R=A.Base;
    assert(R.Registered && Near(R.At.X,6300.) && Near(R.At.Y,-146750.) && R.At.Z==0.);
    assert(Near(R.Aim.Yaw,180.) && !R.Aim.Pitch && !R.Aim.Roll);
    assert(A.Props==2 && A.Surface.Visible && A.Markers.Visible);
    assert(A.Surface.Mode==ECollisionEnabled::QueryOnly && A.Surface.Object==ECC_WorldStatic);
    assert(A.Surface.Updates==1 && A.Surface.Section.bEnableCollision && A.Surface.bUseComplexAsSimpleCollision);
    assert(A.Surface.Section.Indices==2*66*114*6);
    assert(A.Markers.Mode==ECollisionEnabled::NoCollision && !A.Markers.Section.bEnableCollision);
    assert(!A.Markers.Updates && Near(M.BoxFootZ,WorldMock::Level(21.8,3.2)));
    for (int I=0;I<2;++I)
        for (int J=0;J<=8;++J)
            for (int K=0;K<=12;++K)
                assert(Near(M.BoxRun.Land.Z[I][J][K],WorldMock::Level(8.+9.*I+.5*J-2.,.5*K-3.)));
}

static void Recovery()
{
    for (auto F:{Fail::NoTrace,Fail::Penetration,Fail::Slope,Fail::NotFinite,Fail::StepS,Fail::StepB,
                 Fail::Spawn,Fail::Floor,Fail::Cones,Fail::Section})
    {
        APosadkaMode M;
        M.Park.Fault=F;
        M.At();
        const int Before=M.Park.Rays;
        assert(Before>0 && !M.BoxRun.Ready && !M.BoxSite && !M.ShowSpotter(.01f));
        for (const auto& Old:M.Park.Actors) assert(!Old.Alive);
        M.Park.Fault=Fail::None;
        M.Park.Time+=.99;
        M.At();
        assert(M.Park.Rays==Before && !M.BoxSite);
        M.Park.Time=2.;
        M.At();
        CheckSite(M);
        assert(M.Park.Rays==Before+237);
    }
    APosadkaMode Missing;
    Missing.Park.Fault=Fail::Hero;
    Missing.At();
    CheckSite(Missing);
    assert(!Missing.ShowSpotter(.01f));
    const auto* Prior=Missing.BoxGuide;
    Missing.CloseSpotter();
    assert(!Missing.BoxGuide && !Prior->Skin.Alive && !Prior->Head.Alive);
    Missing.BoxSite->Fault=Fail::None;
    assert(Missing.ShowSpotter(.01f));
    Missing.CloseSpotter();
}

static void Lifecycle(int Hz,bool Utug)
{
    using enum PosadkaStory::Hero;
    using PosadkaSpotter::Sign;
    using PosadkaBox::Phase;
    APosadkaMode M;
    M.Story.Lead=Utug ? Tsarev:Utyug;
    M.At();
    CheckSite(M);
    M.At();
    assert(M.Park.Actors.size()==1 && M.Park.Rays==237);
    auto& Run=M.BoxRun;
    auto& P=Run.Here;
    Run.Start();
    const float Dt=1.f/Hz;
    P=M.BoxPosition();
    assert(P.Aligned());
    const auto Show=[&](Sign S)
    {
        assert(M.ShowSpotter(Dt));
        const auto& H=*M.BoxGuide;
        assert(H.Parent==&M.BoxSite->Base && H.HasRole(Utug) && H.Slot==(Utug ? 1:2));
        assert(Near(H.At.X,2180.) && Near(H.At.Y,320.) && Near(H.At.Z,M.BoxFootZ));
        assert(H.Cue.Signal==S && Near(H.Cue.T,H.Frames*double(Dt)));
        const double A=FMath::DegreesToRadians(H.Aim.Yaw);
        const double D=std::hypot(P.S-21.8,P.B-3.2);
        assert(Near(D*std::cos(A),P.S-21.8) && Near(D*std::sin(A),P.B-3.2));
    };
    Show(Sign::Left);
    auto* First=M.BoxGuide;
    P.B=-.68;
    for (int I=0;I<Hz;++I) Show(Sign::Easy);
    P.S=10.; Show(Sign::Right);
    P.Kmh=9.; Show(Sign::Brake);
    P.Kmh=0.; Run.Now=Phase::Scrape; Show(Sign::Stuck);
    P.S=26.; P.B=0.; Run.Now=Phase::Finish; Show(Sign::Clear);
    assert(First==M.BoxGuide && M.BoxSite->People.size()==1);
    P.S=21.8; P.B=3.2;
    assert(!M.ShowSpotter(Dt));
    P.S=-12.; assert(!M.ShowSpotter(Dt));
    assert(First->Skin.Alive && First->Head.Alive);
    // К гиду мог прикрепиться чужой актёр или нетекстурный компонент.
    AActor OtherSite;
    First->Foreign.Owner=&OtherSite;
    M.CloseSpotter(); M.CloseSpotter();
    assert(!First->Skin.Alive && !First->Head.Alive);
    assert(First->Foreign.Alive && First->Label.Alive && OtherSite.Alive);
    assert(M.BoxSite->Surface.Alive && M.BoxSite->Markers.Alive);
    CheckSite(M);
    assert(!IsValid(First) && !M.BoxGuide && M.BoxCue.T==0. && M.BoxCue.Signal==Sign::Easy);
    Run.Start();
    P=M.BoxPosition(); Show(Sign::Left);
    auto* Last=M.BoxGuide;
    auto* Site=M.BoxSite;
    M.At(110.);
    assert(M.BoxSite==Site && IsValid(Last));
    M.At(110.01);
    assert(!M.BoxSite && !IsValid(Site) && !M.BoxGuide && !IsValid(Last));
    assert(!Last->Skin.Alive && !Last->Head.Alive && !Site->Surface.Alive);
    assert(!Run.Running() && !Run.Ready && !M.ShowSpotter(Dt));
    M.Park.Time+=2.;
    M.At();
    CheckSite(M);
    assert(M.Park.Actors.size()==2 && M.Park.Rays==474);
    std::printf("%d,%s,%d,%d,%zu\n",Hz,Utug ? "U":"T",First->Frames,M.Park.Rays,
                M.BoxSite->Surface.Section.Indices/3);
}

int main()
{
    Axes();
    Recovery();
    std::puts("hz,guide,frames,rays,two_patch_triangles");
    for (int Hz:{30,60,120}) for (bool Utug:{true,false}) Lifecycle(Hz,Utug);
}
