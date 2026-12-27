// Ливень и шлейфы шин. Снимаем позу камеры после движения машины и пружины.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaShower.generated.h"

class APosadkaMode;
class UProceduralMeshComponent;
class UAudioComponent;
class USoundWaveProcedural;
struct FPosadkaDrops;

UCLASS()
class POSADKA35_API APosadkaShower : public AActor
{
    GENERATED_BODY()
public:
    APosadkaShower();
    bool Start(APosadkaMode* InGame);
    void HideWeather();
    void UpdateRain(float Dt,bool Test=false);
    bool HasRain() const;
    virtual void Tick(float Dt) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UPROPERTY() APosadkaMode* Game=nullptr;
    UPROPERTY() UProceduralMeshComponent* Sheet=nullptr;
    UPROPERTY() UAudioComponent* Bed=nullptr;
    UPROPERTY(Transient) USoundWaveProcedural* Wave=nullptr;
    TSharedPtr<FPosadkaDrops> Drops;
    void UpdateBed(double Amount);
};
