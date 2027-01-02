// bash Tests/RiverWorld.sh Saved/RiverWorld. Настоящие методы режима, позы и меши.
// Здесь заглушки жизненного цикла компонентов и трассировок. Геометрию покрытия
// и свободный проход к дверце на данных города отдельно проверяет RiverRoute.py.
#include "PosadkaRiver.h"
#include "PosadkaRiverProps.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaSmoke.h"
#include "PosadkaSmokeGate.h"
#include "PosadkaGurney.h"
#include "PosadkaWard.h"
#include <fstream>
#include "PosadkaStranded.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <limits>
#include <type_traits>

using PosadkaRiver::Site;
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator+(FVector V) const {return {X+V.X,Y+V.Y,Z+V.Z};}
    FVector operator-(FVector V) const {return {X-V.X,Y-V.Y,Z-V.Z};}
    double SizeSquared() const {return X*X+Y*Y+Z*Z;}
};
struct FRotator {double Pitch=0,Yaw=0,Roll=0;};
namespace FMath
{
double RadiansToDegrees(double V){return V*180./std::numbers::pi;}
double DegreesToRadians(double V){return V*std::numbers::pi/180.;}
}
static FVector Point(Site S,double Forward,double Z)
{
    return {(S.X+Forward*std::cos(S.Yaw))*100.,(S.Y+Forward*std::sin(S.Yaw))*100.,Z};
}
static bool Close(double A,double B){return std::abs(A-B)<1.e-7;}

enum class ECollisionEnabled { QueryOnly };
enum Channel { ECC_WorldStatic,ECR_Block };
struct AActor;
template<class T> bool IsValid(const T* P) {return P && P->Alive;}

class USceneComponent
{
public:
    bool Alive=true,Registered=false;
    AActor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    FVector At;
    FRotator Angle;
    AActor* GetOwner() const {return Owner;}
    void SetupAttachment(USceneComponent* P)
    {
        assert(!Registered && P->Registered && IsValid(P) && P->Owner==Owner);
        Parent=P;
    }
    void RegisterComponent(){assert(!Registered && IsValid(Owner)); Registered=true;}
    void SetWorldLocationAndRotation(FVector V,FRotator R){assert(!Parent); At=V; Angle=R;}
    void SetRelativeLocation(FVector V){assert(Parent && Alive); At=V;}
    void SetRelativeRotation(FRotator R){assert(Parent && Alive && Registered); Angle=R;}
};
class UProceduralMeshComponent : public USceneComponent
{
public:
    bool Visible=false;
    std::size_t Triangles=0;
    void SetVisibility(bool V){assert(Registered && Alive); Visible=V;}
};
class UBoxComponent : public USceneComponent
{
public:
    FVector Extent;
    bool NoOverlap=false,Query=false,Static=false,Blocks=false;
    void InitBoxExtent(FVector V){Extent=V;}
    void SetGenerateOverlapEvents(bool V){NoOverlap=!V;}
    void SetCollisionEnabled(ECollisionEnabled E){Query=E==ECollisionEnabled::QueryOnly;}
    void SetCollisionObjectType(Channel C){Static=C==ECC_WorldStatic;}
    void SetCollisionResponseToAllChannels(Channel C){Blocks=C==ECR_Block;}
};

class UPosadkaHero : public USceneComponent
{
public:
    bool Available=true,Recording=false,Visible=false;
    int Takes=0;
    PosadkaWard::Rescue Last;
    void ForRecording(bool Utyug,int Slot)
    {
        assert(!Registered && Alive && !Utyug && !Slot && Parent);
        Recording=true;
    }
    bool HasRole(bool Utyug) const
    {
        return Alive && Registered && Recording && Available && !Utyug;
    }
    void WardTake(const PosadkaWard::Rescue& V)
    {
        assert(HasRole(false));
        ++Takes;
        Last=V;
    }
    void SetVisibility(bool Show,bool Children)
    {
        assert(Children && Registered && Takes);
        Visible=Show;
    }
};

struct AActor
{
    bool Alive=true;
    USceneComponent Base;
    USceneComponent* Root=nullptr;
    UBoxComponent Box;
    UPosadkaHero Patient;
    std::deque<UBoxComponent> Boxes;
    std::deque<UProceduralMeshComponent> Meshes;
    int *Attempts=nullptr, *FailMesh=nullptr;
    FVector Location,Front;
    FVector GetActorLocation() const {assert(Alive); return Root ? Root->At:Location;}
    FVector GetActorForwardVector() const {assert(Alive); return Front;}
    void SetRootComponent(USceneComponent* P){assert(P==&Base && P->Owner==this); Root=P;}
    USceneComponent* GetRootComponent(){assert(Alive && Root && Root->Registered); return Root;}
    void Destroy()
    {
        assert(Alive);
        Alive=Base.Alive=Box.Alive=Patient.Alive=false;
        for (auto& M:Meshes) M.Alive=false;
    }
};
template<class T> T* NewObject(AActor* A)
{
    assert(IsValid(A));
    T* P;
    if constexpr (std::is_same_v<T,UBoxComponent>) P=A->Box.Owner ? &A->Boxes.emplace_back():&A->Box;
    else if constexpr (std::is_same_v<T,UPosadkaHero>) P=&A->Patient;
    else P=&A->Base;
    assert(!P->Owner);
    P->Owner=A;
    return P;
}

UProceduralMeshComponent* PosadkaStory::MakeProp(USceneComponent* Root,const Handset::Mesh& Model,
                                                 const Handset::Mesh* Moving)
{
    assert(!Moving && !Model.Indices.empty() && Model.Indices.size()%3==0);
    auto* A=Root->GetOwner();
    if (++*A->Attempts==*A->FailMesh) return nullptr;
    auto& M=A->Meshes.emplace_back();
    M.Owner=A;
    M.Triangles=Model.Indices.size()/3;
    M.SetupAttachment(Root);
    M.RegisterComponent();
    return &M;
}

struct FHitResult
{
    bool bStartPenetrating=false;
    FVector ImpactNormal{0,0,1},ImpactPoint;
};
#define SCENE_QUERY_STAT(Query) #Query
struct FCollisionObjectQueryParams {Channel Type;};
struct FCollisionQueryParams {const char* Tag; bool Complex; AActor* Ignore;};
enum class Fault { None,Miss,Inside,Wall,NaN };
struct UWorld
{
    double Time=0.,Grade=2.,Crossfall=-1.5;
    std::deque<AActor> Actors;
    int Traces=0,Spawns=0,Meshes=0,FailRay=0,FailSpawn=0,FailMesh=0;
    Fault Error=Fault::None;
    double CartGrade=0.,CartCrossfall=0.;
    int FailPatient=0;
    double GetTimeSeconds() const {return Time;}
    bool LineTraceSingleByObjectType(FHitResult& H,FVector A,FVector B,FCollisionObjectQueryParams Mask,
                                     FCollisionQueryParams Params)
    {
        assert(Mask.Type==ECC_WorldStatic && Params.Complex && IsValid(Params.Ignore));
        assert(A.X==B.X && A.Y==B.Y && Close(A.Z-B.Z,200.));
        if (++Traces==FailRay)
        {
            if (Error==Fault::Miss) return false;
            if (Error==Fault::Inside) H.bStartPenetrating=true;
            if (Error==Fault::Wall) H.ImpactNormal.Z=.4;
        }
        // Синтетическая наклонная плоскость под колёсами. Проверяем знаки и масштаб.
        const auto& S=PosadkaRiver::Bus;
        double Z=(A.Z+B.Z)*.5;
        if (Z< -100.)
            Z+=Grade*S.Ahead(A.X*.01,A.Y*.01)+Crossfall*S.Right(A.X*.01,A.Y*.01);
        if (Close(Z,-21.5))
        {
            const auto& Bed=PosadkaBeat::Cot;
            Z+=CartGrade*Bed.Ahead(A.X*.01,A.Y*.01)+CartCrossfall*Bed.Right(A.X*.01,A.Y*.01);
        }
        if (Traces==FailRay && Error==Fault::NaN) Z=std::numeric_limits<double>::quiet_NaN();
        H.ImpactPoint={A.X,A.Y,Z};
        return true;
    }
    template<class T> T* SpawnActor()
    {
        if (++Spawns==FailSpawn) return nullptr;
        auto& A=Actors.emplace_back();
        A.Patient.Available=Spawns!=FailPatient;
        A.Attempts=&Meshes; A.FailMesh=&FailMesh;
        return &A;
    }
    int Live() const
    {
        int Count=0;
        for (const auto& A:Actors) Count+=A.Alive;
        return Count;
    }
};

struct APosadkaWalker : AActor
{
    bool Hero=true,Grounded=true;
    FVector Velocity;
    bool HasHero() const {return Hero;}
    APosadkaWalker* GetCharacterMovement(){return this;}
    bool IsMovingOnGround() const {return Grounded;}
    FVector GetVelocity() const {return Velocity;}
};
struct APlayerController
{
    FRotator View;
    AActor* Pawn=nullptr;
    void GetPlayerViewPoint(FVector& Eye,FRotator& Look) const {Eye=Pawn->Location; Look=View;}
    AActor* GetPawn() const {return Pawn;}
};

struct APosadkaMode
{
    UWorld Scene;
    UWorld* GetWorld(){return &Scene;}
    AActor Auto;
    APosadkaWalker Player;
    APlayerController User;
    AActor* Car=&Auto;
    APosadkaWalker* Walker=nullptr;
    APlayerController* Driver=&User;
    bool bMap=false,bGarage=false;
    AActor *ClinicCart=nullptr;
    bool PartnerDriving=true;
    bool ChapterRole() const {return PartnerDriving;}
    PosadkaWard::Rescue WardRun;
    UProceduralMeshComponent* WardBase=nullptr;
    UPosadkaHero* WardPatient=nullptr;
    bool bWardAnimated=false;
    bool PlacePatient();
    void UpdateWardWorld();
    void PoseWard();
    AActor *StrandedBus=nullptr,*RiverStore=nullptr,*RiverPier=nullptr;
    UProceduralMeshComponent *RiverLamps=nullptr,*StoreDoor=nullptr,*StoreBag=nullptr,*RiverPlank=nullptr;
    struct {PosadkaChapters::Reading Book; bool Open=false;} Chapters;
    PosadkaRiver::Visit River;
    void UpdateRiverWorld();
    void PoseRiver();
    void StepRiverWorld(){UpdateRiverWorld();PoseRiver();PoseWard();}
    PosadkaSmoke::Yard AshYard;
    AActor* YardFence=nullptr;
    UProceduralMeshComponent *YardLeaf=nullptr,*YardGrip=nullptr;
    bool Lit=false,Audio=false;
    FVector Source;
    void SmokePlume(float,bool Enabled){Lit=Enabled;}
    void SmokeAmbience(bool Enabled,float X,float Y){Audio=Enabled;Source={X,Y,130.};}
    void UpdateSmokeWorld(float);
    void PoseSmokeGate();
    void ClearSmokeWorld();
    void ClearRiver();
    void Drive(int N,double Offset=0.)
    {
        using namespace PosadkaRiver;
        Chapters.Book.Page=N;
        Walker=nullptr;
        User.Pawn=Car;
        const Site S=N==15 ? Bus:Parking;
        Car->Front={std::cos(S.Yaw),std::sin(S.Yaw),0.};
        Car->Location=Point(S,Offset+(N==15 ? -11.5:0.),N==15 ? -252.:167.);
    }
    void Approach(int N,double Range=1.38)
    {
        using namespace PosadkaRiver;
        Chapters.Book.Page=N;
        User.Pawn=Walker=&Player;
        const Site S=N==16 ? Bank:Landing;
        Player.Location=Point(S,Range,243.);
        User.View.Yaw=FMath::RadiansToDegrees(S.Yaw+std::numbers::pi);
    }
};
#include "RiverWorld.inl"

using namespace PosadkaRiver;

static void CheckActor(const AActor* A,Site S,FVector Extent,int Parts)
{
    assert(IsValid(A) && A->Root && A->Root->Registered && A->Root->Owner==A);
    const auto P=A->GetActorLocation();
    assert(S.Range(P.X*.01,P.Y*.01)<1.e-7 && Close(A->Root->Angle.Yaw,FMath::RadiansToDegrees(S.Yaw)));
    const auto& B=A->Box;
    assert(B.Registered && B.Parent==A->Root && B.NoOverlap && B.Query && B.Static && B.Blocks);
    assert((B.Extent-Extent).SizeSquared()==0. && int(A->Meshes.size())==Parts && A->Meshes[0].Visible);
}
static void Clear(APosadkaMode& S)
{
    S.ClearRiver();
    S.ClearRiver();
    assert(!S.River.Open() && !S.River.Ready && !S.StrandedBus && !S.RiverLamps);
    assert(!S.RiverStore && !S.RiverPier && !S.StoreBag && !S.StoreDoor && !S.RiverPlank && !S.Scene.Live());
}
static void Cycle(int Hz,int Pick,bool Saved)
{
    APosadkaMode S;
    auto& W=S.Scene;
    auto& V=S.River;
    auto& Book=S.Chapters.Book;
    S.Drive(15,-135.);
    S.StepRiverWorld();
    assert(!S.StrandedBus && !W.Traces);
    S.Drive(15,-132.);
    S.StepRiverWorld();
    auto* BusActor=S.StrandedBus;
    CheckActor(BusActor,Bus,{408,124,131},2);
    assert(W.Traces==4 && !V.Stopped && S.RiverLamps->Visible);
    assert(Close(BusActor->Base.Angle.Pitch,FMath::RadiansToDegrees(std::atan(.02))));
    assert(Close(BusActor->Base.Angle.Roll,FMath::RadiansToDegrees(std::atan(.015))));
    assert(Close(BusActor->GetActorLocation().Z,-234.));
    S.Drive(15);
    int Changes=0;
    for (int I=0;I<2*Hz;++I)
    {
        W.Time=double(I)/Hz;
        bool Old=S.RiverLamps->Visible;
        S.StepRiverWorld();
        Changes+=Old!=S.RiverLamps->Visible;
        assert(V.Stopped && V.Ready && W.Traces==4);
    }
    assert(Changes==4);
    S.Car->Location.Z+=210.;
    S.StepRiverWorld();
    assert(!V.Ready);
    W.Time=0.;
    S.Drive(16);
    Book.Choice[15]=static_cast<unsigned char>(Pick);
    S.Car->Location=Point(Bus,-165.,-234.);
    S.StepRiverWorld();
    assert(S.StrandedBus==BusActor && S.RiverLamps->Visible==(Pick!=1));
    S.Car->Location=Point(Bus,-176.,-234.);
    S.StepRiverWorld();
    assert(!S.StrandedBus && !S.RiverLamps);
    S.Drive(16,-101.);
    S.StepRiverWorld();
    assert(!S.RiverStore && !S.RiverPier);
    S.Drive(16,-99.);
    S.StepRiverWorld();
    CheckActor(S.RiverStore,Bank,{32,117,87},3);
    CheckActor(S.RiverPier,Landing,{105,70,55},2);
    assert(S.StoreDoor->Visible && S.StoreBag->Visible && S.RiverPlank->Visible);
    assert(Close(S.StoreDoor->At.X,Props::HingeX) && Close(S.StoreDoor->At.Y,Props::HingeY));
    assert(Close(S.RiverPlank->At.Z,Props::Axle));
    S.Drive(16);
    S.Approach(16);
    V.Start(Beat::Locker);
    double Prev=0.;
    for (int I=0;I<=5*Hz;++I)
    {
        V.T=double(I)/Hz;
        S.StepRiverWorld();
        assert(V.Ready && V.NearDoor && Close(V.FootM,1.38));
        assert(S.StoreDoor->Angle.Yaw<=Prev && S.StoreDoor->Angle.Yaw>=-98.);
        Prev=S.StoreDoor->Angle.Yaw;
        assert(S.StoreBag->Visible==(I*10<43*Hz));
    }
    assert(Close(Prev,-98.));
    V.Start(Beat::Street); // Отмена до подтверждения, сумка снова на месте.
    S.StepRiverWorld();
    assert(S.StoreBag->Visible && Close(S.StoreDoor->Angle.Yaw,0.));
    V.Finish(1);
    S.StepRiverWorld();
    assert(!S.StoreBag->Visible && Close(S.StoreDoor->Angle.Yaw,-98.));
    S.Approach(17);
    V.Start(Beat::Ramp);
    double Highest=0.;
    for (int I=0;I<=4*Hz;++I)
    {
        V.T=double(I)/Hz;
        if (Saved && I==Hz+Hz/2) {V.Moving=true; V.FirstTap=V.T;}
        S.StepRiverWorld();
        assert(V.AtRamp && V.Ready && !S.StoreBag->Visible && Close(S.StoreDoor->Angle.Yaw,-98.));
        Highest=std::max(Highest,S.RiverPlank->Angle.Pitch);
    }
    assert(Highest>0. && (Saved ? Highest<10.:Close(Highest,22.)));
    V.Start(Beat::Street);
    Book.Page=18;
    Book.Choice[17]=Saved ? 1:2;
    S.StepRiverWorld();
    assert(Close(S.RiverPlank->Angle.Pitch,Saved ? 0.:22.) && !V.Ready && !S.StoreBag->Visible);
    assert(W.Traces==12 && W.Spawns==3 && W.Meshes==7);
    S.Car->Location=Point(Parking,-145.,167.);
    S.StepRiverWorld();
    assert(W.Live()==2); // Пешеход остаётся у трапа.
    S.Drive(18,-138.);
    S.StepRiverWorld();
    assert(W.Live()==2);
    S.Drive(18,-141.);
    S.StepRiverWorld();
    assert(!W.Live() && !S.StoreDoor && !S.StoreBag && !S.RiverPlank);
    Clear(S);
    std::printf("%d,%d,%d,%d,%.4f,%d,%d,%d\n",Hz,Pick,Saved,Changes,Highest,W.Traces,W.Spawns,W.Meshes);
}

static void FootChecks()
{
    APosadkaMode S;
    S.Drive(16);
    S.bMap=true;
    S.StepRiverWorld();
    S.bMap=false;
    S.bGarage=true;
    S.StepRiverWorld();
    assert(!S.Scene.Traces);
    S.bGarage=false;
    S.StepRiverWorld();
    for (int N:{16,17})
    {
        S.Approach(N);
        S.StepRiverWorld();
        assert(S.River.Ready && (N==16 ? S.River.NearDoor:S.River.AtRamp));
        const auto Inactive=[&]()
        {
            S.StepRiverWorld();
            assert(S.River.Ready && !S.River.OnFoot && !S.River.NearDoor && !S.River.AtRamp);
        };
        S.Player.Velocity.X=10.; Inactive(); S.Player.Velocity.X=0.;
        S.User.Pawn=S.Car; Inactive(); S.User.Pawn=S.Walker;
        S.Player.Hero=false; Inactive(); S.Player.Hero=true;
        S.Player.Grounded=false; Inactive(); S.Player.Grounded=true;
        S.User.View.Yaw+=180.; Inactive(); S.User.View.Yaw-=180.;
        S.Player.Location.Z+=200.; Inactive();
    }
    Clear(S);
}

static void Recovery()
{
    // Потеря опоры на любом из четырёх лучей, в том числе в последней точке.
    int Failed=0;
    for (int N:{15,16,17})
    {
        const auto Retry=[&](APosadkaMode& S)
        {
            S.Drive(N);
            auto& W=S.Scene;
            S.StepRiverWorld();
            assert(!S.River.Ready && W.Live()==(N==15 ? 0:1));
            S.StepRiverWorld();
            assert(S.River.Ready && W.Live()==(N==15 ? 1:2));
            Clear(S);
            ++Failed;
        };
        for (int I=1;I<=4;++I) for (auto E:{Fault::Miss,Fault::Inside,Fault::Wall,Fault::NaN})
        {
            APosadkaMode S;
            S.Scene.Error=E;
            S.Scene.FailRay=I+(N==17 ? 4:0);
            Retry(S);
        }
        APosadkaMode Missing;
        Missing.Scene.FailSpawn=N==17 ? 2:1;
        Retry(Missing);
        for (int I=1;I<=(N==16 ? 3:2);++I)
        {
            APosadkaMode S;
            S.Scene.FailMesh=I+(N==17 ? 3:0);
            Retry(S);
        }
        APosadkaMode A;
        A.Drive(N);
        const auto Goal=[&](){return N==15 ? A.StrandedBus:N==16 ? A.RiverStore:A.RiverPier;};
        for (int I=0;I<=(N==16 ? 2:1);++I)
        {
            A.StepRiverWorld();
            auto* Old=Goal();
            if (!I) Old->Destroy();
            else (N==15 ? A.RiverLamps:N==17 ? A.RiverPlank:I==1 ? A.StoreBag:A.StoreDoor)->Alive=false;
            A.StepRiverWorld();
            assert(!IsValid(Old) && IsValid(Goal()) && A.River.Ready);
        }
        Clear(A);
        // Нельзя включать коллизию на занятом месте. Повтор возможен после ухода.
        APosadkaMode B;
        B.Drive(N);
        const auto Here=N==15 ? Bus:N==16 ? Bank:Landing;
        B.Car->Location=Point(Here,0.,150.);
        B.StepRiverWorld();
        assert(!B.River.Ready);
        B.Drive(N);
        B.Walker=&B.Player;
        B.Player.Location=Point(Here,0.,150.);
        B.StepRiverWorld();
        assert(!B.River.Ready);
        B.Drive(N);
        B.StepRiverWorld();
        assert(B.River.Ready);
        Clear(B);
    }
    // Пропавшая секция рядом с пешеходом не должна восстанавливаться у него под ногами.
    // После отхода место снова доступно, журнал по-прежнему на текущей странице.
    for (int N:{16,17})
    {
        APosadkaMode S;
        S.Drive(N);
        S.StepRiverWorld();
        S.Approach(N);
        S.StepRiverWorld();
        assert(S.River.Ready);
        auto* Part=N==16 ? S.StoreDoor:S.RiverPlank;
        Part->Alive=false;
        S.StepRiverWorld();
        assert(!S.River.Ready && !S.River.NearDoor && !S.River.AtRamp);
        S.Approach(N,3.2);
        S.StepRiverWorld();
        assert(S.River.Ready && !(S.River.NearDoor || S.River.AtRamp));
        S.Approach(N);
        S.StepRiverWorld();
        assert(S.River.Ready && (N==16 ? S.River.NearDoor:S.River.AtRamp));
        S.River.Start(N==16 ? Beat::Locker:Beat::Ramp);
        Clear(S);
        assert(S.Chapters.Book.Page==N);
    }
    assert(Failed==58);
    for (double Sign:{-1.,1.}) for (bool Lateral:{false,true})
    {
        APosadkaMode S;
        S.Drive(15);
        auto& Rise=Lateral ? S.Scene.Crossfall:S.Scene.Grade;
        Rise=Sign*16.;
        S.StepRiverWorld();
        assert(!S.StrandedBus && !S.River.Ready);
        Rise=Sign*14.;
        S.StepRiverWorld();
        assert(S.StrandedBus && S.River.Ready);
        Clear(S);
    }
    std::fprintf(stderr,"RiverWorld: %d placement failures, 4 slope rejections, 9 losses, 6 occupied sites, 12 invalid poses\n",Failed);
}

static void TestWard()
{
    const auto& Spot=PosadkaBeat::Cot;
    for (int Bad=0;Bad<7;++Bad)
    {
        APosadkaMode M;
        M.Drive(18);
        M.Car->Location=Point(Spot,31.,-28.);
        if (Bad==1) M.Scene.FailSpawn=1;
        if (Bad==2) M.Scene.FailMesh=1;
        if (Bad>=3) {M.Scene.FailRay=Bad-2;M.Scene.Error=Fault::Miss;}
        M.StepRiverWorld();
        if (Bad)
        {
            assert(!M.ClinicCart && !M.Scene.Live());
            M.StepRiverWorld();
        }
        CheckActor(M.ClinicCart,Spot,{47,112,53},1);
        M.Chapters.Book.Page=19;
        M.Car->Location=Point(Spot,2.8,-28.);
        M.StepRiverWorld();
        assert(M.ClinicCart && M.Scene.Live()==1);
        M.Car->Location=Point(Spot,111.,-28.);
        M.StepRiverWorld();
        assert(!M.ClinicCart && !M.Scene.Live());
        M.Chapters.Book.Page=18;
        M.Car->Location=Point(Spot,0.,-28.);
        M.StepRiverWorld();
        assert(!M.ClinicCart);
        M.Car->Location=Point(Spot,4.,-28.);
        M.StepRiverWorld();
        assert(M.ClinicCart);
        Clear(M);
    }
    std::fprintf(stderr,"Clinic: 7 arrivals with retry, occupied site, linger and cleanup OK\n");
}

#include "SmokeWorld.inl"
#include "WardWorld.inl"
int main(int argc,char** argv)
{
    CheckWardWorld(argc==2 ? argv[1]:nullptr);
    CheckYard();
    TestWard();
    Recovery();
    FootChecks();
    std::puts("hz,bus_pick,rescue,flashes,max_angle_deg,probes,spawns,meshes");
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3}) for (bool Saved:{false,true}) Cycle(Hz,Pick,Saved);
}
