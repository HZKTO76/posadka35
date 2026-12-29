// Царёв и Утюг в салоне и в пешем режиме. Отрисовка полностью в runtime-модуле.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PosadkaHero.generated.h"

class UProceduralMeshComponent;
struct FPosadkaHeroPose;

UCLASS()
class POSADKA35_API UPosadkaHero : public USceneComponent
{
    GENERATED_BODY()

public:
    bool Ready() const;
    bool HasRole(bool bUtug) const;
    void SetPartner(bool bEnabled);
    void Advance(float DeltaSeconds,float SpeedCm,float VerticalCm,bool bAirborne);
    void Drive(float DeltaSeconds,float Steer);

protected:
    virtual void BeginPlay() override;

private:
    void RebuildAvatar();
    void UpdatePose(float Vertical,float Steer,bool bCreate);
    UPROPERTY(Transient) UProceduralMeshComponent* Skin = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* Head = nullptr;
    bool bPartner=false;
    TSharedPtr<FPosadkaHeroPose> Pose;
};
