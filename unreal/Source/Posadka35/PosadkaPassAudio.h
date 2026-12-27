// Стереошина для машин потока. Панораму уже рассчитывает PosadkaPassBy.
#pragma once
#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "PosadkaPassBy.h"
#include "PosadkaPassAudio.generated.h"

class APlayerController;
class USoundWaveProcedural;

UCLASS()
class POSADKA35_API UPosadkaPassAudio : public UAudioComponent
{
    GENERATED_BODY()

public:
    explicit UPosadkaPassAudio(const FObjectInitializer& ObjectInitializer);
    void Update(const PosadkaTraffic::Flow& Traffic,const PosadkaTraffic::Occupant& Listener,
                APlayerController* Driver,float Wetness,bool Restart=false);
    void Silence();

private:
    bool LoadLoops();
    UPROPERTY(Transient)
    USoundWaveProcedural* PassWave=nullptr;
    PosadkaPassBy::Mixer TrafficMixer;
    bool bLoadFailed=false;
};
