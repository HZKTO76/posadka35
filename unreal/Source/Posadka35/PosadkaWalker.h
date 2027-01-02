// Пеший режим с видом из глаз и свободной камерой от плеча между выходом и посадкой.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PosadkaFollow.h"
#include "PosadkaWalker.generated.h"
namespace PosadkaReunion { struct Moment; }

class APosadkaCar;
class APosadkaMode;
class APlayerController;
class UBoxComponent;
class UCameraComponent;
class UPosadkaHero;

UCLASS()
class POSADKA35_API APosadkaWalker : public ACharacter
{
    GENERATED_BODY()

public:
    APosadkaWalker();
    static APosadkaWalker* Leave(APosadkaCar* Car, APlayerController* PC, APosadkaWalker** Passenger=nullptr,bool bUtug=false);
    static bool PlanExit(APosadkaCar* Car,bool Passenger,FVector& Location,const FVector* Reserved);
    bool HoldsCar(const APosadkaCar* Car) const;
    bool CanHandOver(const APosadkaWalker* Other,const APlayerController* PC) const;
    bool HandOver(APosadkaWalker* Other,APlayerController* PC);
    bool CanReturn(const APosadkaCar* Car) const;
    bool ReadyToBoard(const APosadkaCar* Car) const;
    bool Return(APosadkaCar* Car, APlayerController* PC, bool bForce = false);
    bool ThirdPerson() const { return bThirdPerson; }
    bool HasHero() const;
    void CallPartner()
    {
        if (!bWaiting || GetController()) return;
        Route.Toggle();
        if (!Route.Following()) ConsumeMovementInputVector();
    }
    bool Follows() const { return bWaiting && Route.Following(); }
    bool PathBlocked() const { return bWaiting && Route.WaitingForPath(); }
    bool RestingOnGround() const {return bWaiting && Supported();}
    void LookAtPartner(const APosadkaWalker& Other,float Seconds);
    void PlayMoment(int Beat,bool First,float Seconds,APosadkaWalker* Other,float Entry=0.f,const PosadkaReunion::Moment* Shot=nullptr);
    bool ToggleView();
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    UPROPERTY(VisibleAnywhere) UCameraComponent* Eyes;
    UPROPERTY(VisibleAnywhere) UPosadkaHero* Hero;
    UPROPERTY(Transient) UBoxComponent* ParkedCollision = nullptr;
    int MomentBeat=-1;
    float MomentTime=0.f;
    bool bMomentVisible=false;
    bool bMomentMirrored=false;
    TWeakObjectPtr<APosadkaWalker> ReplyActor;
    bool bLatchBlocked=false;
    bool bRiverBlocked=false;
    bool bYardBlocked=false;
    bool bOnWest=false;
    bool ActWest(const APosadkaMode* Mode);
    bool WestCamera(struct FMinimalViewInfo& Out);
    bool bOnWard=false;
    bool bWardBlocked=false;
    bool ActWard(const APosadkaMode* Mode);
    bool WardCamera(struct FMinimalViewInfo& Out);
    bool YardCamera(struct FMinimalViewInfo& Out);
    bool RiverCamera(struct FMinimalViewInfo& Out);
    bool DitchCamera(struct FMinimalViewInfo& Out);
    bool MomentCamera(struct FMinimalViewInfo& Out);
    PosadkaFollow::Trail Route;
    void GuideCompanion(float Dt,APosadkaWalker* Leader);
    void Watch(APosadkaWalker* Target) { Partner=Target; Route.Reset(); }
    TWeakObjectPtr<APosadkaWalker> Partner;
    bool Supported() const;
    bool bFreshExit = true;
    bool bWaiting = false;
    bool bThirdPerson = false;
    float DoorDip = 0.f;
    FVector CabinEye{};
    FRotator CabinAngle{};
    float CabinFov = 0.f;
    float ZoomTarget = 0.f;
    float Zoom = 0.f;
    float ArmFraction = 1.f;
};
