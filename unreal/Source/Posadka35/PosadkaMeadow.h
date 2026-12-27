// Наземный покров. Один экземпляр актора на мир, без тиков на отдельных растениях.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaGroundStream.h"
#include "PosadkaMeadow.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;
class FJsonObject;

UCLASS()
class POSADKA35_API APosadkaMeadow : public AActor
{
    GENERATED_BODY()
public:
    APosadkaMeadow();
    bool Load(const TSharedPtr<FJsonObject>& WorldData);
    void Follow(const FVector& Location,bool Force);
    int32 Population() const { return Instances; }
private:
    UPROPERTY() TArray<UStaticMesh*> Models;
    UPROPERTY() TArray<UInstancedStaticMeshComponent*> Batches;
    PosadkaFlora::Field Lawn;
    PosadkaFlora::Stream Window;
    FVector LastLocation=FVector::ZeroVector;
    int32 Instances=0;
    void Install(int32 Slot,int32 Kind,const std::vector<PosadkaFlora::Plant>& Plants);
};
