// Simulated UE services. Tests compile the original walker and boarding methods.
#pragma once
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <string>
#include "PosadkaStory.h"
#include "PosadkaFollow.h"
#define TEXT(s) s
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
namespace EKeys {enum Key {Tab=1,F6=2,PageDown=4,R=8,F=16};}
#include "PosadkaLineup.h"

#define UCLASS(...)
#define UPROPERTY(...)
#define GENERATED_BODY() using Super=ACharacter;
#define POSADKA35_API
#define SCENE_QUERY_STAT(label) 0
namespace FMath
{
    using std::abs;
    template<typename T> T Abs(T x){return abs(x);}
    template<typename T> T Max(T a,T b){return std::max(a,b);}
    template<typename T> T Square(T a){return a*a;}
}

struct FRotator { double Pitch=0,Yaw=0,Roll=0; };
struct FVector
{
    double X=0,Y=0,Z=0;
    FVector operator-(FVector v) const {return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator+(FVector v) const {return {X+v.X,Y+v.Y,Z+v.Z};}
    double SizeSquared() const {return X*X+Y*Y+Z*Z;}
    double Size() const {return std::sqrt(SizeSquared());}
    static double DistSquared(FVector a,FVector b){return (a-b).SizeSquared();}
};
struct FTransform
{
    FVector Origin;
    FVector InverseTransformPosition(FVector v) const {return v-Origin;} // cars at yaw zero
};
struct FHitResult {bool bStartPenetrating=false; FVector ImpactNormal{0,0,1},ImpactPoint{};};
struct FQuat {static constexpr int Identity=0;};
enum ECollisionChannel {ECC_Pawn};
struct FCollisionShape {static float MakeSphere(float radius){return radius;}};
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
    bool Floor=true,Wall=false;
    FHitResult Probe;
    bool LineTraceSingleByChannel(FHitResult& hit,FVector start,FVector end,ECollisionChannel,
                                  const FCollisionQueryParams& query) const
    {
        assert(query.Self && start.Z>end.Z && end.Z<=0.);
        hit=Probe;
        return Floor;
    }
    bool SweepTestByChannel(FVector,FVector,int,ECollisionChannel,float radius,
                            const FCollisionQueryParams& query) const
    {
        assert(query.Self && query.Ignore && radius==33.f);
        return Wall;
    }
};
struct APlayerController;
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
struct APlayerController : Object
{
    APawn *Pawn=nullptr,*Target=nullptr,*Reject=nullptr;
    FRotator View;
    bool Authority=true;
    int Keys=EKeys::Tab;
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
class APosadkaCar : public APawn
{
public:
    bool Parked=true,bGrounded=true;
    UPosadkaHero* Pilot=nullptr;
    struct {double YawRate=0;} Drive{};
    struct Tyres {bool Overturned=false;} Tyre{};
    Tyres TyreState() const {return Tyre;}
    FVector Up{0,0,1};
    FVector GetActorUpVector() const {return Up;}
    int Model=PosadkaLineup::Torp;
    bool IsParked() const {return Parked;}
    void SetParked(bool value){Parked=value;}
    int VersionIndex() const {return Model;}
    FTransform GetActorTransform() const {return {Position};}
};
class UBoxComponent : public Object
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
    void SetVisibility(bool show,bool){Visible=show;}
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
struct APosadkaMode
{
    APosadkaWalker *Walker,*Companion;
    APosadkaCar* Car;
    APlayerController* Driver;
    PosadkaStory::Campaign Story{};
    struct {int Stars=0;} Pursuit{};
    bool bStory=false,bFreeDuo=true,bMap=false,bGarage=false,bStoryRehearsal=false;
    int Saves=0;
    std::string StoryWarning{};
    bool SaveStory(){++Saves;return true;}
    bool ReadStory(){return true;}
    bool CanPassKey() const;
    bool PassKey();
    bool bLeadPending=false;
    void RestoreLead();
    void RecordLead();
    bool TickDuo();
    bool CanBoard() const;
    bool TryReturn(bool bForce);
};
