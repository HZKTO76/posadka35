#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaKasper.generated.h"

class UProceduralMeshComponent;
struct FPosadkaKasperPose;
namespace PosadkaWarm { struct Take; }

// Portrait review and the non-player actor at the station counter in chapter 3.
UCLASS()
class POSADKA35_API APosadkaKasper : public AActor
{
    GENERATED_BODY()

public:
    APosadkaKasper();
    virtual void Tick(float DeltaSeconds) override;
    // Chapter 37 drives this instance explicitly, including replay and pause.
    bool WarmTake(const PosadkaWarm::Take& V);

    // Set before Play. The standing Ramen portrait takes priority over Melange and Seated.
    UPROPERTY(EditAnywhere, Category="Portrait")
    bool bRamen = false;

    // Requires the additional KasperBake.py --melange files.
    UPROPERTY(EditAnywhere, Category="Portrait", meta=(EditCondition="!bRamen"))
    bool bMelange = false;

    // Choose before Play. This portrait pose keeps the head aligned to the standing camera.
    UPROPERTY(EditAnywhere, Category="Portrait", meta=(EditCondition="bMelange && !bRamen"))
    bool bSeated = false;

    UPROPERTY(EditAnywhere, Category="Portrait")
    bool bGlasses = false;

    // Optional portrait fixation point, in local Unreal centimetres.
    // Defaults to the lens position of the aligned red-shirt comparison.
    UPROPERTY(EditAnywhere, Category="Portrait")
    bool bUseGazeTarget = false;

    UPROPERTY(EditAnywhere, Category="Portrait", meta=(EditCondition="bUseGazeTarget", MakeEditWidget="true"))
    FVector LocalGazeTarget = FVector(105.0,4.02,170.8);

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY(VisibleAnywhere, Category="Portrait")
    TObjectPtr<UProceduralMeshComponent> Portrait;

    TSharedPtr<FPosadkaKasperPose> Pose;
};
