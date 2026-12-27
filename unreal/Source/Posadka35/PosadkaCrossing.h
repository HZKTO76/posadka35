#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaCrossing.generated.h"

class UMaterialInstanceDynamic;

UCLASS()
class POSADKA35_API APosadkaCrossing : public AActor
{
    GENERATED_BODY()

public:
    APosadkaCrossing();
    bool Ready() const { return Lenses.Num() == 6; }
    void Update(double Seconds);

protected:
    virtual void PostInitializeComponents() override;

private:
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> Lenses;
    int32 Previous = -1;
};
