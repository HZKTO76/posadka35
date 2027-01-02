// Воспоминание о свадьбе. Парная сцена управляет только камерой и позами.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaKros.generated.h"

class AHUD;
class APlayerController;
class APosadkaCar;
class UCameraComponent;
class UProceduralMeshComponent;
struct FPosadkaKrosCast;

UCLASS(NotPlaceable, Transient)
class POSADKA35_API APosadkaKros : public AActor
{
    GENERATED_BODY()

public:
    APosadkaKros();
    bool CheckPackagedCast();
    bool Start(APosadkaCar* Car,APlayerController* Driver);
    bool Advance(float Time,float CameraTime);
    void Stop();
    bool MissingCast() const { return bMissingCast; }
    virtual void EndViewTarget(APlayerController* PC) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    bool PrepareCast(FPosadkaKrosCast& Pair);
    bool FindStage(const APosadkaCar& Car);
    void Release();
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Utug;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Kasper;
    UPROPERTY(Transient) TObjectPtr<UCameraComponent> Lens;
    TSharedPtr<FPosadkaKrosCast> CastData;
    TWeakObjectPtr<APlayerController> Player;
    TWeakObjectPtr<APosadkaCar> Vehicle;
    TWeakObjectPtr<AHUD> PreviouslyHidden;
    bool bRestoreTick=false,bMissingCast=false;
};
