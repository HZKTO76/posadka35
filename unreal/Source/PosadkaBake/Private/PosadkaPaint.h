// В Python API UE 5.6 у MaterialProperty нет входов MP_CustomData0 и MP_CustomData1.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PosadkaPaint.generated.h"

class UMaterialExpression;

UCLASS()
class UPosadkaPaint final : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Posadka|Materials")
    static bool ConnectCoat(UMaterialExpression* Weight, UMaterialExpression* Roughness);
};
