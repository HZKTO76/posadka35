// bash Tests/WestWorld.sh Saved/WestWorld. Проверяем нативные вызовы режима
// на модели компонентов. Растеризация, физический контакт и свет требуют UE.
#include "PosadkaWestDrive.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaMedicLift.h"
#include "PosadkaRiverProps.h"
#include "PosadkaWestStage.h"
#include "PosadkaWestWorks.h"
#include <cassert>
#include <cstdio>
#include <deque>
#include <numbers>
#include <type_traits>

namespace FMath
{
double RadiansToDegrees(double V){return V*180./std::numbers::pi;}
double DegreesToRadians(double V){return V*std::numbers::pi/180.;}
}
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    FVector operator+(FVector A) const{return {X+A.X,Y+A.Y,Z+A.Z};}
    FVector operator-(FVector A) const{return {X-A.X,Y-A.Y,Z-A.Z};}
    FVector operator*(double K) const{return {X*K,Y*K,Z*K};}
    double SizeSquared() const{return X*X+Y*Y+Z*Z;}
    static double DistSquared2D(FVector A,FVector B)
    {
        const auto D=A-B;
        return D.X*D.X+D.Y*D.Y;
    }
};
struct Basis
{
    FVector X,Y,Z;
    FVector Rotate(FVector P) const{return X*P.X+Y*P.Y+Z*P.Z;}
};
struct FRotator
{
    double Pitch=0.,Yaw=0.,Roll=0.;
    Basis Quaternion() const
    {
        const double A=FMath::DegreesToRadians(Yaw),B=FMath::DegreesToRadians(Pitch),C=FMath::DegreesToRadians(Roll);
        const FVector F{std::cos(A)*std::cos(B),std::sin(A)*std::cos(B),std::sin(B)};
        const FVector Side{-std::sin(A),std::cos(A),0.};
        const FVector Up{-std::cos(A)*std::sin(B),-std::sin(A)*std::sin(B),std::cos(B)};
        return {F,Side*std::cos(C)-Up*std::sin(C),Up*std::cos(C)+Side*std::sin(C)};
    }
};
struct Transform
{
    FVector Origin;
    Basis Axes;
    FVector TransformPositionNoScale(FVector P) const{return Origin+Axes.Rotate(P);}
    Basis TransformRotation(Basis B) const{return {Axes.Rotate(B.X),Axes.Rotate(B.Y),Axes.Rotate(B.Z)};}
};
struct FLinearColor {float R,G,B;};
enum class EComponentMobility {Movable};
enum class ELightUnits {Lumens};
enum class ECollisionEnabled {QueryOnly};
enum Channel {ECR_Block};
struct AActor;
template<class T> bool IsValid(const T* P){return P && P->Alive;}
template<class T> struct TArray:std::vector<T>
{
    int Num() const{return int(this->size());}
    void Add(T P){this->push_back(P);}
    void Reset(){this->clear();}
    template<class Test> bool ContainsByPredicate(Test F) const{return std::any_of(this->begin(),this->end(),F);}
};
class USceneComponent
{
public:
    bool Alive=true,Registered=false,Movable=false,Visible=false,Absolute=false,Fixed=false;
    void SetAbsolute(bool P,bool R,bool S){Fixed=P && R && S;}
    AActor* Owner=nullptr;
    USceneComponent* Parent=nullptr;
    FVector At,Scale{1.,1.,1.};
    FRotator Angle;
    Basis Rotation;
    void SetupAttachment(USceneComponent* P)
    {
        assert(!Registered && IsValid(P) && P->Registered && P->Owner==Owner);
        Parent=P;
    }
    void SetMobility(EComponentMobility){Movable=true;}
    void RegisterComponent(){assert(!Registered && IsValid(Owner));Registered=true;}
    void SetRelativeLocation(FVector P){assert(Alive && Parent);At=P;Absolute=false;}
    void SetRelativeRotation(FRotator R){assert(Alive && Parent);Angle=R;}
    void SetRelativeLocationAndRotation(FVector P,FRotator R){SetRelativeLocation(P);SetRelativeRotation(R);}
    void SetRelativeScale3D(FVector S){assert(Alive && S.X>0. && S.Y>0. && S.Z>0.);Scale=S;}
    void SetWorldLocationAndRotation(FVector P,FRotator R){assert((!Parent || Fixed) && Alive);At=P;Angle=R;Absolute=true;}
    void SetWorldLocationAndRotation(FVector P,Basis R){assert(Registered && Alive);At=P;Rotation=R;Absolute=true;}
    void SetVisibility(bool V,bool=false){assert(Registered && Alive);Visible=V;}
    bool IsVisible() const{return Visible;}
};
#define TEXT(x) (x)
struct UMaterialInterface {};
static bool MissingGlass=false;
template<class T> T* LoadObject(void*,const char* Path)
{
    assert(std::string_view(Path)=="/Game/Posadka/Materials/MI_2.MI_2");
    static T Material;
    return MissingGlass ? nullptr:&Material;
}
class UProceduralMeshComponent : public USceneComponent
{
public:
    UMaterialInterface* Pane=nullptr;
    size_t Triangles=0;
    void SetMaterial(int Index,UMaterialInterface* M){assert(!Index && M);Pane=M;}
};
class UBoxComponent : public USceneComponent
{
public:
    bool Query=false,Blocks=false,Overlap=true;
    FVector Extent;
    void InitBoxExtent(FVector V){Extent=V;}
    void SetCollisionEnabled(ECollisionEnabled){Query=true;}
    void SetCollisionResponseToAllChannels(Channel){Blocks=true;}
    void SetGenerateOverlapEvents(bool V){Overlap=V;}
};
class UPointLightComponent : public USceneComponent
{
public:
    float Power=0,Radius=0;
    bool Shadows=true,Lumens=false;
    FLinearColor Color{};
    void SetSourceRadius(float R){assert(R>0.);}
    void SetIntensityUnits(ELightUnits){Lumens=true;}
    void SetAttenuationRadius(float R){Radius=R;}
    void SetLightColor(FLinearColor C){Color=C;}
    void SetCastShadows(bool V){Shadows=V;}
    void SetIntensity(float F){assert(Alive && F>=0.f);Power=F;}
};
class UPosadkaHero : public USceneComponent
{
public:
    bool Utyug=false,Available=true,InVan=false;
    int Drives=0,Lays=0,Returns=0;
    double Stamp=-1.;
    void ForMedicDriver(){assert(!Registered && Parent);Utyug=true;}
    bool HasRole(bool Role) const{return Available && Registered && Utyug==Role;}
    void Drive(float Dt,float Turn,const PosadkaFace::Cue* Cue)
    {
        assert(Alive && HasRole(true) && IsVisible() && Dt>0.f && std::abs(Turn)<=1.f && Cue);
        ++Drives;
    }
    void WestTake(const PosadkaWest::Escape& V)
    {
        assert(Alive && HasRole(false) && V.Active());
        InVan=true;Stamp=V.Time;++Lays;
    }
    void WardTake(const PosadkaWard::Rescue&){assert(Alive && !Utyug);InVan=false;++Returns;}
};
struct AActor
{
    bool Alive=true,Overturned=false;
    USceneComponent Home;
    UBoxComponent Shell;
    UPosadkaHero Hero;
    std::deque<UPointLightComponent> Lamps;
    std::deque<UProceduralMeshComponent> Meshes;
    int Fail=-1,Attempts=0;
    FVector Location,Front;
    const AActor& TyreState() const{return *this;}
    USceneComponent* GetRootComponent(){assert(Alive);return &Home;}
    void SetRootComponent(USceneComponent* P){assert(P==&Home);}
    void SetActorLocationAndRotation(FVector P,FRotator R){assert(Home.Registered);Home.SetWorldLocationAndRotation(P,R);}
    Transform GetActorTransform() const{return {Home.At,Home.Angle.Quaternion()};}
    FVector GetActorLocation() const{return Location;}
    FVector GetActorForwardVector() const{return Front;}
    void Destroy()
    {
        assert(Alive);
        Alive=Home.Alive=Shell.Alive=Hero.Alive=false;
        for (auto& L:Lamps) L.Alive=false;
        for (auto& M:Meshes) M.Alive=false;
    }
};
template<class T> T* NewObject(AActor* A)
{
    assert(IsValid(A));
    T* P;
    if constexpr(std::is_same_v<T,USceneComponent>) P=&A->Home;
    else if constexpr(std::is_same_v<T,UBoxComponent>) P=&A->Shell;
    else if constexpr(std::is_same_v<T,UPosadkaHero>) P=&A->Hero;
    else P=&A->Lamps.emplace_back();
    assert(!P->Owner);
    P->Owner=A;
    return P;
}
UProceduralMeshComponent* PosadkaStory::MakeProp(USceneComponent* Root,const Handset::Mesh& Model,
                                                 const Handset::Mesh* Moving)
{
    assert(!Moving && !Model.Indices.empty() && Model.Indices.size()%3==0);
    auto* A=Root->Owner;
    if (++A->Attempts==A->Fail) return nullptr;
    auto& M=A->Meshes.emplace_back();
    M.Owner=A;
    M.Triangles=Model.Indices.size()/3;
    M.SetupAttachment(Root);M.RegisterComponent();
    return &M;
}
struct UWorld
{
    bool FailSpawn=false,FailPilot=false;
    int FailMesh=-1;
    std::deque<AActor> Actors;
    template<class T> T* SpawnActor()
    {
        if (FailSpawn) return nullptr;
        auto& A=Actors.emplace_back();
        A.Hero.Available=!FailPilot;
        A.Fail=FailMesh;
        return &A;
    }
    int Live() const
    {
        return int(std::count_if(Actors.begin(),Actors.end(),[](const auto& A){return A.Alive;}));
    }
};
enum class EKeys {None,E,H,W,S,A,D,F,F6,PageDown,G,M,I,R,One,Two,Three,BackSpace,Tab,Enter};
using FKey=EKeys;
struct APosadkaWalker : AActor
{
    bool Ground=true,Outfit=true;
    FVector Velocity;
    FVector GetVelocity() const{return Velocity;}
    bool HasHero() const{return Outfit;}
    APosadkaWalker* GetCharacterMovement(){return this;}
    bool IsMovingOnGround() const{return Ground;}
};
struct APlayerController
{
    AActor* Pawn=nullptr;
    double Yaw=0.;
    FKey Key=FKey::None;
    AActor* GetPawn() const{return Pawn;}
    void GetPlayerViewPoint(FVector& Eye,FRotator& R) const{Eye={};R.Yaw=Yaw;}
    bool WasInputKeyJustPressed(FKey K) const{return Key==K;}
    bool IsInputKeyDown(FKey K) const{return Key==K;}
};
namespace PosadkaLineup {constexpr int Torp=3;}
struct APosadkaMode
{
    UWorld Scene;
    AActor Auto,Home;
    APosadkaWalker Foot;
    APlayerController User;
    AActor *Car=&Auto,*ClinicCart=&Home,*WestVan=nullptr;
    APlayerController* Driver=&User;
    APosadkaWalker* Walker=&Foot;
    UProceduralMeshComponent Stretcher;
    UProceduralMeshComponent* WardBase=&Stretcher;
    UPosadkaHero *WardPatient=&Home.Hero,*WestPilot=nullptr;
    TArray<UProceduralMeshComponent*> WestParts;
    TArray<UPointLightComponent*> WestLights;
    PosadkaWest::Escape WestRun;
    PosadkaWest::Memory WestNote;
    PosadkaWard::Rescue WardRun;
    struct {PosadkaChapters::Reading Book;} Chapters;
    struct {int Stars=0;} Pursuit;
    bool Role=true,bWestStream=false,FailRoad=false;
    int Variant=PosadkaLineup::Torp;
    UWorld* GetWorld(){return &Scene;}
    bool ChapterRole() const{return Role;}
    // Саму загрузку и проверку опоры вызывает отдельный WestStream.cpp.
    void WestStream(bool Set){bWestStream=Set && !FailRoad;}
    TArray<UProceduralMeshComponent*> WestMarkers;
    UPointLightComponent* WestLamp=nullptr;
    void UpdateWestSignals();
    void ClearWestSignals();
    void WestReturn();
    void StopWestSound(){}
    void LoadWestSound(){}
    void WestMotor(double,bool){}
    void WestAnswer(int){}
    void SaveChapters(){}
    bool TickWest(float);
    void ClearWest();
    void UpdateWestWorld(float);
    APosadkaMode()
    {
        const auto& Cot=PosadkaBeat::Cot;
        const auto& Spot=PosadkaWard::PullOver;
        auto& B=Chapters.Book;
        while (B.Page<22) assert(B.Record(B.Page==18 ? 2:1,true));
        Home.Location={100.*Cot.X,100.*Cot.Y,-21.5};
        Home.Home.Owner=&Home;Home.Home.RegisterComponent();
        Stretcher.Owner=&Home;Stretcher.SetupAttachment(&Home.Home);Stretcher.RegisterComponent();
        Stretcher.SetRelativeLocation({0.,225.,0.});Stretcher.SetVisibility(true);
        WardPatient->Owner=&Home;WardPatient->SetupAttachment(&Stretcher);WardPatient->RegisterComponent();
        WardPatient->SetVisibility(true,true);
        WardRun.Ready=true;
        Car->Location={100.*Spot.X,100.*Spot.Y,-25.3};
        Car->Front={std::cos(Spot.Yaw),std::sin(Spot.Yaw),0.};
        Foot.Location={100.*Cot.X-60.*std::sin(Cot.Yaw),100.*Cot.Y+60.*std::cos(Cot.Yaw),66.};
        User.Pawn=Walker;User.Yaw=FMath::RadiansToDegrees(Spot.Yaw);
    }
    bool Frame(EKeys Key,int Hz=60)
    {
        User.Key=Key;
        const bool Used=TickWest(1.f/Hz);
        UpdateWestWorld(1.f/Hz);
        User.Key=EKeys::None;
        return Used;
    }
};
#include "WestWorld.inl"

namespace
{
using K=EKeys;
using Stage=PosadkaWest::Stage;
static bool Same(FVector A,FVector B){return (A-B).SizeSquared()<1.e-8;}

void Empty(const APosadkaMode& M)
{
    assert(!M.WestLamp && !M.WestMarkers.Num());
    assert(!M.WestVan && !M.WestPilot && M.WestParts.empty() && M.WestLights.empty());
    assert(!M.bWestStream && !M.WestRun.Active() && !M.WestRun.Ready && !M.Scene.Live());
}

void Valid(const APosadkaMode& M)
{
    const auto* Van=M.WestVan;
    auto& V=M.WestRun;
    assert(IsValid(Van) && M.Scene.Live()==1 && V.Ready);
    assert(Van->Home.Movable && Van->Home.Registered && Van->Shell.Registered);
    assert(Van->Shell.Parent==&Van->Home && Van->Shell.Query && !Van->Shell.Overlap && Van->Shell.Blocks);
    assert(Same(Van->Shell.Extent,{215.,97.,104.}) && Same(Van->Shell.At,{0.,0.,109.}));
    assert(M.WestParts.Num()==PieceCount && M.WestLights.Num()==4);
    for (auto* P:M.WestParts) assert(IsValid(P) && P->Triangles && P->Registered && P->Parent==&Van->Home);
    for (auto* L:M.WestLights)
        assert(IsValid(L) && L->Movable && L->Registered && !L->Shadows && L->Lumens && L->Radius>0.f);
    assert(M.WestParts[Glass]->Pane && M.WestParts[Glass]->Visible && M.WestParts[Hull]->Visible);
    assert(M.WestPilot->HasRole(true) && M.WardPatient->HasRole(false) && M.WardPatient->Parent==M.WardBase);
    assert(Same(M.WestPilot->At,{112.,-49.,86.}) && M.WestPilot->Parent==&Van->Home);
}

void FailureCases()
{
    for (int I=0;I<PieceCount+3;++I)
    {
        APosadkaMode M;
        M.Scene.FailSpawn=!I;
        M.Scene.FailMesh=I;
        M.Scene.FailPilot=I==PieceCount+1;
        MissingGlass=I==PieceCount+2;
        M.UpdateWestWorld(.016f);
        Empty(M);
        M.Scene.FailSpawn=M.Scene.FailPilot=MissingGlass=false;
        M.Scene.FailMesh=-1;
        M.UpdateWestWorld(.016f);
        Valid(M);
        M.ClearWest();Empty(M);
    }
    APosadkaMode M;
    auto& V=M.WestRun;
    const auto Frame=[&](){M.UpdateWestWorld(.016f);};
    const auto Foot=M.Foot.Location,Auto=M.Auto.Location;
    const auto P=PosadkaWest::Road[0];
    const FVector Stop{P.X*100.,P.Y*100.,P.Z*100.};
    M.Foot.Location=Stop;Frame();Empty(M);
    M.Foot.Location=Foot;M.Auto.Location=Stop;Frame();Empty(M);
    M.Auto.Location=Auto;M.Role=false;Frame();Empty(M);
    M.Role=true;M.WardPatient->Utyug=true;Frame();Empty(M);
    M.WardPatient->Utyug=false;Frame();Valid(M);
    const auto Blocked=[&](){Frame();assert(!V.InPlace && !M.Frame(K::E) && !V.Active());};
    M.User.Pawn=M.Car;Blocked();M.User.Pawn=M.Walker;
    M.User.Yaw+=180.;Blocked();M.User.Yaw-=180.;
    M.Foot.Ground=false;Blocked();M.Foot.Ground=true;
    M.Foot.Outfit=false;Blocked();M.Foot.Outfit=true;
    M.Foot.Location.Z+=200.;Blocked();M.Foot.Location=Foot;
    M.Foot.Location.X+=37.;Blocked();M.Foot.Location=Foot;
    M.Foot.Velocity.Y=10.;Blocked();M.Foot.Velocity={};
    M.Auto.Location.X+=120.;Blocked();M.Auto.Location=Auto;
    M.Walker=nullptr;Blocked();M.Walker=&M.Foot;
    Frame();assert(V.InPlace && V.Handle<1.e-5);
    for (int I=0;I<5;++I)
    {
        auto* Lost=M.WestVan;
        assert(M.Frame(K::E));
        assert(M.bWestStream && M.WardPatient->InVan);
        if (I==0) M.WestLights[1]->Alive=false;
        if (I==1) M.WestParts[Table]->Alive=false;
        if (I==2) M.WestPilot->Available=false;
        if (I==3) M.Role=false;
        if (I==4) M.WestVan->Destroy();
        Frame();Empty(M);
        assert(!IsValid(Lost) && !M.WardPatient->InVan && !M.WardBase->Absolute);
        M.Role=true;Frame();Valid(M);
    }
    M.ClearWest();M.ClearWest();Empty(M);
    std::fprintf(stderr,"WestWorld: %d spawn failures, 5 interrupted actors, 2 occupied sites and 9 invalid grips OK\n",
        PieceCount+3);
}

void CheckSignals(const APosadkaMode& M)
{
    namespace W=PosadkaWest;
    const auto& V=M.WestRun;
    if (!M.WestMarkers.Num()) {assert(!V.Running());return;}
    assert(M.WestMarkers.Num()==int(std::size(W::Bays)) && M.WestLamp);
    assert(M.WestVan->Meshes.size()==PieceCount+std::size(W::Bays));
    static const auto JointCount=W::Works::Joint(-1).Indices.size()/3;
    static const auto LampCount=W::Works::Signal().Indices.size()/3;
    for (int I=0;I<M.WestMarkers.Num();++I)
    {
        W::Escape Stop;
        Stop.At=W::Course::Crossing(I);
        const auto Fixed=W::Path().Place(Stop);
        const auto* Part=M.WestMarkers[I];
        const double D=Stop.At-V.At;
        const bool Show=V.Running() && D<275. && D> -50.;
        assert(IsValid(Part) && Part->Fixed && Part->Registered && Part->IsVisible()==Show);
        assert(Same(Part->At,{100.*Fixed.X,100.*Fixed.Y,100.*Fixed.Z}));
        assert(Part->Angle.Yaw==FMath::RadiansToDegrees(Fixed.Yaw));
        const int Direction=W::Course::Direction(I);
        assert(Part->Triangles==(Direction ? JointCount:LampCount));
        if (Direction) continue;
        const auto* Lamp=M.WestLamp;
        assert(IsValid(Lamp) && Lamp->Parent==Part && Lamp->IsVisible()==Show);
        if (Show)
        {
            const bool Green=V.Speed<=7. || V.Siren;
            assert(Lamp->Power==105.f && !Lamp->Shadows && Lamp->Lumens);
            assert((Lamp->Color.G>Lamp->Color.R)==Green);
            assert(Same(Lamp->At,{-18.,188.,Green ? 173.:201.}));
        }
    }
}
void SignalEdges()
{
    namespace W=PosadkaWest;
    APosadkaMode M;
    M.UpdateWestWorld(.016f);
    auto& V=M.WestRun;
    V.Begin(false,true,W::Path().Length());
    V.Now=Stage::Roadway;
    for (int I=0;I<int(std::size(W::Bays));++I)
    for (double D:{275.,274.99,0.,-49.99,-50.})
    for (double Speed:{7.,7.001}) for (bool Horn:{false,true})
    {
        V.At=W::Course::Crossing(I)-D;
        V.Speed=Speed;
        V.Siren=Horn;
        M.UpdateWestWorld(.016f);
        CheckSignals(M);
    }
    M.ClearWest();Empty(M);
    std::fprintf(stderr,"WestWorld: 60 work-zone boundaries and red/green combinations OK\n");
}

void SignalFailures()
{
    namespace W=PosadkaWest;
    constexpr int N=int(std::size(W::Bays));
    for (int I=0;I<=2*N;++I)
    {
        APosadkaMode M;
        M.UpdateWestWorld(.016f);
        auto Start=[&]()
        {
            M.WestRun.Begin(false,true,W::Path().Length());
            M.WestRun.Now=Stage::Roadway;
            M.UpdateWestWorld(.016f);
        };
        auto* Van=M.WestVan;
        if (I<N) Van->Fail=PieceCount+1+I;
        Start();
        if (I>=N)
        {
            CheckSignals(M);
            if (I==2*N) M.WestLamp->Alive=false;
            else M.WestMarkers[I-N]->Alive=false;
            M.UpdateWestWorld(.016f);
        }
        Empty(M);
        assert(!IsValid(Van) && !M.WardPatient->InVan && !M.WardBase->Absolute);
        M.UpdateWestWorld(.016f);
        Valid(M);
        Start();CheckSignals(M);
        M.ClearWest();Empty(M);
    }
    std::fprintf(stderr,"WestWorld: %d missing markers and lamp failures recovered\n",2*N+1);
}

void StreamFailure()
{
    APosadkaMode M;
    M.UpdateWestWorld(.016f);
    assert(M.Frame(K::E));
    auto& V=M.WestRun;
    V.Now=Stage::Roadway;
    V.At=350.;
    M.UpdateWestWorld(.016f);
    auto* Lost=M.WestVan;
    assert(M.bWestStream && M.WestMarkers.Num() && M.WardPatient->InVan);
    const int Poses=M.WardPatient->Lays;
    M.WestNote.Pick=1;
    M.FailRoad=true;
    assert(M.Frame(K::W));
    Empty(M);
    assert(!IsValid(Lost) && M.Chapters.Book.Page==22 && M.WestNote.Pick==1);
    assert(M.WardPatient->Returns==1 && !M.WardPatient->InVan && M.WardPatient->Lays==Poses);
    assert(!M.WardBase->Absolute && Same(M.WardBase->At,{0.,225.,0.}));
    M.FailRoad=false;
    assert(!M.Frame(K::None));
    Valid(M);
    assert(M.WestVan!=Lost && M.Frame(K::E) && V.Now==Stage::Reply && V.Pick==1);
    assert(M.bWestStream && V.At==V.Stop && M.WardPatient->InVan);
    M.ClearWest();
    Empty(M);
    std::fprintf(stderr,"WestWorld: failed stream, gurney returned, scene reset, checkpoint resumed OK\n");
}

void Trip(int Hz,bool Belt)
{
    APosadkaMode M;
    auto& V=M.WestRun;
    const auto Step=[&](K Key){return M.Frame(Key,Hz);};
    Step(K::None);Valid(M);
    assert(!M.WestPilot->IsVisible() && V.InPlace && V.Near);
    assert(Step(K::E) && V.Now==Stage::Loading);
    const auto& Parts=M.WestParts;
    assert(Parts[Table]->Visible && !Parts[Supports]->Visible);
    const auto TestPose=[&]()
    {
        CheckSignals(M);
        assert(M.bWestStream && M.WardPatient->InVan && M.WardBase->Absolute && M.WardPatient->Stamp==V.Time);
        const auto Pose=PosadkaWest::Path().Place(V);
        const auto Bed=PosadkaWest::Cot(V);
        const auto Home=M.WestVan->GetActorTransform();
        assert(Same(Home.Origin,{Pose.X*100.,Pose.Y*100.,Pose.Z*100.}));
        assert(Same(M.WardBase->At,Home.TransformPositionNoScale({Bed.X,Bed.Y,Bed.Z})));
        assert(Same(M.WardBase->Rotation.Y,Home.Axes.X));
        assert(M.WestPilot->IsVisible()==(V.LoadTime()>=5.5));
        assert(M.WestLights[0]->Power==1720.*V.LeftLight() && M.WestLights[1]->Power==1720.*V.RightLight());
        assert(Parts[Port]->Angle.Yaw==V.Door() && Parts[Starboard]->Angle.Yaw==-V.Door());
        assert(Parts[Table]->Visible==(PosadkaWest::Pack(V)<1.));
        assert(Parts[Supports]->Visible==(V.Hoist()>.001 && V.LoadTime()<3.91));
        assert(Parts[Bag]->Visible==(V.LoadTime()>=3.52));
        assert(Parts[Strap]->Visible==(Parts[Bag]->Visible && V.Strapped));
    };
    TestPose();
    for (int I=0;I<7*Hz;++I)
    {
        assert(Step(Belt && I==2*Hz ? K::E:K::None));
        TestPose();
        if (Parts[Table]->Visible)
        {
            assert(Parts[Table]->At.Z==PosadkaWest::Lower(V));
            assert(Parts[Table]->Scale.X==PosadkaWest::Fold(V));
        }
    }
    assert(V.Running() && V.Strapped==Belt && M.WestPilot->Drives>0);
    auto* Van=M.WestVan;
    assert(Step(K::H) && V.Siren);
    for (int I=0;I<3*Hz;++I) {assert(Step(K::W));TestPose();}
    assert(V.At>2. && Parts[Wheels]->Angle.Pitch<0.);
    assert(Step(K::BackSpace) && !V.Active() && !M.bWestStream);
    CheckSignals(M);
    assert(!M.WardPatient->InVan && M.WardPatient->Returns==1 && !M.WestPilot->IsVisible());
    assert(!M.WardBase->Absolute && Same(M.WardBase->At,{0.,225.,0.}));
    assert(!Parts[Table]->Visible && !Parts[Bag]->Visible && !Parts[Strap]->Visible);
    assert(!M.WestLights[0]->Power && !M.WestLights[1]->Power);
    assert(!Step(K::None) && M.WardPatient->Returns==1 && M.WestVan==Van);
    assert(Step(K::E) && V.Now==Stage::Loading);
    int Frames=0;
    while (V.Now!=Stage::Finish && Frames<600*Hz)
    {
        const auto Key=V.NeedHelp() ? K::Three:V.Running() ? K::W:Belt && V.CanSecure() ? K::E:K::None;
        assert(Step(Key));
        TestPose();
        ++Frames;
    }
    assert(V.Now==Stage::Finish && V.Pick==3 && V.Strapped==Belt && V.At==V.End);
    assert(M.WestVan==Van && M.Scene.Actors.size()==1);
    assert(Step(K::E) && M.Chapters.Book.Page==23);
    Empty(M);
    assert(!IsValid(Van) && !M.WardPatient->InVan && M.WardPatient->Returns==2);
    assert(!M.WardBase->Absolute && Same(M.WardBase->At,{0.,225.,0.}));
    std::printf("%d,%d,%d,%d,%d,%d,%d\n",Hz,Belt,Frames,M.WardPatient->Lays,Van->Hero.Drives,
       M.WardPatient->Returns,M.Scene.Live());
}
}
int main()
{
    FailureCases();
    SignalEdges();
    SignalFailures();
    StreamFailure();
    std::puts("hz,secured,trip_frames,patient_poses,pilot_poses,returns,remaining_vans");
    for (int Hz:{30,60,120}) for (bool Belt:{false,true}) Trip(Hz,Belt);
}
