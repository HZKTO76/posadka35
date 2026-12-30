// Царёв и Утюг в салоне и в пешем режиме. Отрисовка полностью в runtime-модуле.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PosadkaHero.generated.h"

class UProceduralMeshComponent;
struct FPosadkaHeroPose;
namespace PosadkaPassenger { struct Frame; }

UCLASS()
class POSADKA35_API UPosadkaHero : public USceneComponent
{
    GENERATED_BODY()

public:
    bool Ready() const;
    bool HasRole(bool bUtug) const;
    bool SetPartner(bool bEnabled);
    bool ChangeClothes(UPosadkaHero* Pilot,bool bSave);
    FString OutfitName() const;
    void LookAtPartner(float Seconds,float Yaw,float Pitch);
    void PerformMoment(int Beat,bool First,float Seconds);
    void Advance(float DeltaSeconds,float SpeedCm,float VerticalCm,bool bAirborne,const FVector& Focus=FVector::ZeroVector,
                 float FloorGapCm=0);
    void SeatPassenger(bool bUtug);
    bool Photograph(bool bUtug,const PosadkaPassenger::Frame& Grip,float Seconds);
    void Drive(float DeltaSeconds,float Steer);
    void ForRecording(bool bUtug,int32 Slot);
    bool ForEncore();
    void RecordTake(float Seconds,float Hold);

protected:
    virtual void BeginPlay() override;

private:
    bool RebuildAvatar(bool bRequested);
    void UpdatePose(float Vertical,float Steer,bool bCreate);
    UPROPERTY(Transient) UProceduralMeshComponent* Skin = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* Head = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* EncoreBand = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* EncoreCape = nullptr;
    bool bPartner=false,bPassenger=false;
    int32 TakeOutfit=INDEX_NONE;
    TSharedPtr<FPosadkaHeroPose> Pose;
};
