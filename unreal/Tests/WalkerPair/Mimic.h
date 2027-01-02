// Simulated UE services. Tests compile the original walker and boarding methods.
#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include "PosadkaProof.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaDoorway.h"
#include "PosadkaDoorSwing.h"
#include "PosadkaDitch.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaPanels.h"
#include "PosadkaFollow.h"
#include "PosadkaHaltRun.h"
#include "PosadkaRoofRun.h"
#define TEXT(s) s
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
using FKey=int;
namespace EKeys {enum Key {Tab=1,F6=2,PageDown=4,R=8,F=16,E=32,M=64,Q=128,
                           BackSpace=256,SpaceBar=512,V=1024,O=2048,
                           I=4096,G=8192,One=16384,Two=32768,Three=65536,
                           W=131072,A=262144,S=524288,D=1048576,Enter=2097152};}
#include "PosadkaLineup.h"

#define UCLASS(...)
#define UPROPERTY(...)
#define GENERATED_BODY() using Super=ACharacter;
#define POSADKA35_API
#define SCENE_QUERY_STAT(label) 0
namespace FMath
{
    using std::abs;
    float Min(float a,float b){return std::min(a,b);}
    float Exp(float x){return std::exp(x);}
    template<typename T> T Abs(T x){return abs(x);}
    template<typename T> T Max(T a,T b){return std::max(a,b);}
    template<typename T> T Square(T a){return a*a;}
}

struct FVector;
struct FRotator { double Pitch=0,Yaw=0,Roll=0; FVector Vector() const; FVector RotateVector(FVector v) const; FRotator Quaternion() const {return *this;} };
struct FVector
{
    static const FVector UpVector;
    double X=0,Y=0,Z=0;
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator*(double k) const {return {X*k,Y*k,Z*k};}
    double SizeSquared() const {return X*X+Y*Y+Z*Z;}
    double Size() const {return std::sqrt(SizeSquared());}
    static double DotProduct(FVector a,FVector b){return a.X*b.X+a.Y*b.Y+a.Z*b.Z;}
    FVector GetSafeNormal() const
    {
        const double n=Size();
        return n>0 ? FVector{X/n,Y/n,Z/n}:FVector{};
    }
    static double DistSquared(FVector a,FVector b){return (a-b).SizeSquared();}
};
inline const FVector FVector::UpVector={0,0,1};
inline FVector FRotator::RotateVector(FVector v) const
{
    assert(Pitch==0 && Roll==0);
    const auto U=Vector();
    return {v.X*U.X-v.Y*U.Y,v.X*U.Y+v.Y*U.X,v.Z};
}
struct FMinimalViewInfo {FVector Location; FRotator Rotation; float FOV=0;};
inline FVector FRotator::Vector() const
{
    constexpr double rad=3.141592653589793/180.;
    return {std::cos(Pitch*rad)*std::cos(Yaw*rad),std::cos(Pitch*rad)*std::sin(Yaw*rad),std::sin(Pitch*rad)};
}
struct FTransform
{
    FVector Origin;
    FRotator Turn{};
    FVector TransformVectorNoScale(FVector P) const {return Turn.RotateVector(P);}
    FVector InverseTransformVectorNoScale(FVector P) const {return P;}
    FRotator GetRotation() const {return Turn;}
    FVector TransformPosition(FVector v) const {return Origin+Turn.RotateVector(v);}
    FVector InverseTransformPosition(FVector v) const {return v-Origin;} // cars at yaw zero
};
struct FHitResult {bool bStartPenetrating=false; FVector ImpactNormal{0,0,1},ImpactPoint{}; float Time=1.f; FVector Location{};};
struct FQuat {static constexpr int Identity=0;};
enum ECollisionChannel {ECC_Pawn,ECC_Visibility,ECC_Camera};
struct FCollisionShape
{
    float Radius,Height;
    static FCollisionShape MakeCapsule(float R,float H){return {R,H};}
    static FVector MakeBox(FVector V){return V;}
    static float MakeSphere(float radius){return radius;}
};
struct Object {bool Alive=true;};
bool IsValid(const Object* o){return o && o->Alive;}
struct FCollisionQueryParams
{
    const Object* Self;
    const Object* Ignore=nullptr;
    FCollisionQueryParams(int,bool,const Object* self):Self(self){}
    void AddIgnoredActor(const Object* o){Ignore=o;}
};

struct UWorld
{
    bool Floor=true,Wall=false,ExitSearch=false;
    double LeftWall=1000.,RightWall=1000.;
    int Volumes=0;
    bool SweepSingleByChannel(FHitResult& Hit,FVector From,FVector To,int,ECollisionChannel C,
                              FCollisionShape Shape,const FCollisionQueryParams& Params) const
    {
        assert(C==ECC_Pawn && Shape.Radius==33.f && Shape.Height==89.f && Params.Self && !Params.Ignore);
        Hit.Location={From.X,From.Y,Shape.Height};
        return Floor && From.Z>=Shape.Height && To.Z<=Shape.Height;
    }
    bool OverlapBlockingTestByChannel(FVector P,int,ECollisionChannel C,FCollisionShape Shape,
                                      const FCollisionQueryParams& Params) const
    {
        assert(C==ECC_Pawn && Params.Self && !Params.Ignore);
        return P.Y-Shape.Radius<=-LeftWall || P.Y+Shape.Radius>=RightWall;
    }
    bool OverlapBlockingTestByChannel(FVector P,FRotator R,ECollisionChannel C,FVector H,
                                      const FCollisionQueryParams& Params)
    {
        ++Volumes;
        assert(C==ECC_Pawn && Params.Self && Params.Self!=Params.Ignore && R.Yaw==0.);
        assert(H.X>0. && H.Y>0. && H.Z>0.);
        return P.Y-H.Y<=-LeftWall || P.Y+H.Y>=RightWall;
    }
    FHitResult Probe;
    int Photos=0,BlockPhoto=-1;
    FVector Eye{},Plate{};
    bool LineTraceTestByChannel(FVector start,FVector end,ECollisionChannel channel,const FCollisionQueryParams& query)
    {
        assert(channel==ECC_Visibility && query.Self && query.Ignore && query.Self!=query.Ignore);
        Eye=start;
        Plate=end;
        ++Photos;
        return Wall || Photos==BlockPhoto;
    }
    bool LineTraceSingleByChannel(FHitResult& hit,FVector start,FVector end,ECollisionChannel,
                                  const FCollisionQueryParams& query) const
    {
        assert(query.Self && start.Z>end.Z && end.Z<=0.);
        hit=Probe;
        return Floor;
    }
    float CameraLimit=1.f;
    bool SweepSingleByChannel(FHitResult& Hit,FVector,FVector,int,ECollisionChannel Channel,float Radius,
                              const FCollisionQueryParams& Query)const
    {
        assert(Channel==ECC_Camera && Radius==17.f && Query.Self);
        Hit.Time=CameraLimit;
        return CameraLimit<1.f;
    }
    bool SweepTestByChannel(FVector,FVector,int,ECollisionChannel channel,float radius,
                            const FCollisionQueryParams& query) const
    {
        assert(channel==ECC_Pawn && query.Self && (ExitSearch ? !query.Ignore : bool(query.Ignore)) && radius==33.f);
        return Wall;
    }
};
class APlayerController;
template<class Actor> using TWeakObjectPtr=Actor*;
struct APawn : Object
{
    APlayerController* Controller=nullptr;
    FVector Position,Velocity;
    FRotator Rotation;
    FVector GetActorLocation() const {return Position;}
    FRotator GetActorRotation() const {return Rotation;}
    APlayerController* GetController() const {return Controller;}
    FVector GetVelocity() const {return Velocity;}
};
class APlayerController : public Object
{
public:
    APawn *Pawn=nullptr,*Target=nullptr,*Reject=nullptr;
    FRotator View;
    bool Authority=true;
    int Keys=EKeys::Tab;
    bool IsInputKeyDown(int k) const {return (Keys&k)!=0;}
    bool WasInputKeyJustPressed(int k) const {return (Keys&k)!=0;}
    bool HasAuthority() const {return Authority;}
    APawn* GetPawn() const {return Pawn;}
    APawn* GetViewTarget() const {return Target;}
    FRotator GetControlRotation() const {return View;}
    void SetControlRotation(FRotator view){View=view;}
    void SetViewTarget(APawn* pawn){Target=pawn;}
    void Possess(APawn* pawn)
    {
        // Strong failure model: unpossess old, lose camera, reject new.
        if (Pawn) Pawn->Controller=nullptr;
        View={};
        Target=Pawn=nullptr;
        if (pawn==Reject) return;
        Pawn=pawn;
        pawn->Controller=this;
        View=pawn->Rotation;
    }
};
class UPosadkaHero;
struct PanelComponent : Object
{
    FTransform Pose{};
    int Changes=0;
    void SetRelativeLocationAndRotation(FVector P,FRotator Q)
    {
        Pose={P,Q};
        ++Changes;
    }
    const FTransform& GetComponentTransform() const {return Pose;}
};
struct WeakPanel
{
    PanelComponent* Part=nullptr;
    PanelComponent* Get() const {return IsValid(Part) ? Part:nullptr;}
    void operator=(PanelComponent* Value){Part=Value;}
};
class APosadkaCar : public APawn
{
public:
    bool Parked=true,bGrounded=true;
    PanelComponent* Skin[13]{};
    bool Damaged=false;
    bool IsDamaged() const {return Damaged;}
    mutable UWorld Outside;
    UWorld* GetWorld() const {Outside.ExitSearch=true;return &Outside;}
    int Exits=0;
    bool Refuse=false;
    struct Leaves
    {
        int Bits[13]{},Mode[13]{};
        int Grid=0;
        PosadkaDamage::Point Offset{};
        PosadkaDamage::Point Live(int,int,PosadkaDamage::Point)const{return Offset;}
        PosadkaPanels::Pose Get(int I,const PosadkaPanels::Frame&)const
        {
            PosadkaPanels::Pose P;
            P.Mode=Mode[I];return P;
        }
        int Broken(int I) const {return Bits[I];}
        Leaves& Panels(){return *this;}
    } Bodies;
    UPosadkaHero* Pilot=nullptr;
    struct {double YawRate=0;} Drive{};
    struct Tyres {bool Overturned=false;} Tyre{};
    Tyres TyreState() const {return Tyre;}
    FVector Up{0,0,1};
    FVector GetActorUpVector() const {return Up;}
    APosadkaCar* Body=this;
    FTransform GetComponentTransform() const {return GetActorTransform();}
    int Model=PosadkaLineup::Torp;
    bool IsParked() const {return Parked;}
    void SetParked(bool value,bool=false){Parked=value;}
    int VersionIndex() const {return Model;}
    FTransform GetActorTransform() const {return {Position};}
};
class UBoxComponent : public PanelComponent
{
public:
    APosadkaCar* Owner=nullptr;
    APosadkaCar* GetOwner() const {return Owner;}
    void DestroyComponent(){assert(Alive); Alive=false;}
};
class UPosadkaHero : public Object
{
public:
    bool Loaded=true,Visible=false,Utug=false,Missing=false;
    bool HasRole(bool utug) const {return Loaded && Utug==utug;}
    bool Begun=true;
    bool HasBegunPlay() const {return Begun;}
    bool SetPartner(bool utug){if (Missing) return false; Utug=utug; return true;}
    bool Ready() const {return Loaded;}
    int Refreshes=0;
    bool IsVisible() const {return Visible;}
    void SetVisibility(bool show,bool){Visible=show;}
    void ShowForShot()
    {
        if (Visible || !Ready()) return;
        ++Refreshes;
        Visible=true;
    }
};
struct Movement
{
    bool Grounded=true,Stopped=false,bRunPhysicsWithNoController=false;
    bool Falling=false;
    bool IsFalling() const {return Falling;}
    bool IsMovingOnGround() const {return Grounded;}
    void StopMovementImmediately(){Stopped=true;}
};
namespace EEndPlayReason {enum Type {Destroyed};}
struct ACharacter : APawn
{
    bool bUseControllerRotationYaw=true,Jumping=false,Input=false;
    virtual void CalcCamera(float,FMinimalViewInfo&){}
    FVector GetActorForwardVector() const {return Rotation.Vector();}
    FVector GetPawnViewLocation() const {return Position+FVector{0,0,76};}
    FRotator GetControlRotation() const {assert(Controller);return Controller->GetControlRotation();}
    mutable Movement Move;
    mutable UWorld World;
    Movement* GetCharacterMovement() const {return &Move;}
    UWorld* GetWorld() const {return &World;}
    void StopJumping(){Jumping=false;}
    void ConsumeMovementInputVector(){Input=false;}
    virtual void EndPlay(EEndPlayReason::Type){}
    void Destroy(){assert(Alive); Alive=false; EndPlay(EEndPlayReason::Destroyed);}
};
class APosadkaWalker;
class APosadkaMode
{
public:
    APosadkaWalker *Walker,*Companion;
    APosadkaCar* Car;
    APlayerController* Driver;
    PosadkaStory::Campaign Story{};
    PosadkaChapters::Rehearsal Chapters{};
    PosadkaHalt::Order HaltOrder{};
    PosadkaRoof::Order RoofOrder{};
    int ChapterSaves=0;
    void SaveChapters(){++ChapterSaves;}
    struct {int Stars=0;} Pursuit{};
    bool bChapters=false,bStory=false,bFreeDuo=true,bMap=false,bGarage=false,bStoryRehearsal=false;
    PosadkaStory::Proof Trial{};
    Object* Kros=nullptr;
    int Variant=PosadkaLineup::Torp;
    mutable UWorld World{};
    UWorld* GetWorld() const {return &World;}
    double PaintMetres=20.;
    double StoryDistance(PosadkaStory::Stop where) const
    {
        assert(where==PosadkaStory::Stop::Paint);
        return PaintMetres;
    }
    void TickProof(float Dt);
    PosadkaDitch::Search Ditch{};
    int AudioStarts=0,AudioStops=0;
    void BeginPull(){++AudioStarts;}
    void StopPull(){++AudioStops;}
    bool ChapterRole() const {return true;}
    bool TickDitch(float Dt);
    int Saves=0;
    std::string StoryWarning{};
    bool SaveStory(){++Saves;return true;}
    bool ReadStory(){return true;}
    bool CanPassKey() const;
    bool AtRestForKey() const;
    bool SwapStoppedDriver();
    bool PassKey();
    bool bLeadPending=false;
    void RestoreLead();
    void RecordLead();
    bool TickDuo();
    void TickBoarding(float DeltaSeconds,PosadkaDoorway::Action Previous,bool Pressed);
    PosadkaDoorway::Action Boarding{};
    struct {bool IsEmpty() const {return true;}} Error{};
    WeakPanel DoorOwner[4]{};
    double DoorTravel[4]{};
    bool DoorWide[4]{};
    bool SillClear(unsigned Mask) const;
    void UpdateDoorPanels(float,bool=false);
    void ResetDoorPanels();
    FVector DoorHandle(const PosadkaDoorway::Mark& Mark,FVector& Inward) const;
    void TickDoorExit(float,PosadkaDoorway::Action,bool,bool);
    unsigned DoorTargets(bool FromSeat,bool Both) const;
    bool FixedDoor(const PosadkaDoorway::Mark& Mark) const;
    bool CanBoard() const;
    bool TryReturn(bool bForce);
};
