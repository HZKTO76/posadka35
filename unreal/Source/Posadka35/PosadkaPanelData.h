// Выборка из финального LOD0 конкретного варианта. Оси Three, миллиметры.
// Попадает в cooked mesh, чтение буферов вершин на CPU не требуется.
#pragma once
#include "CoreMinimal.h"
#include "Engine/AssetUserData.h"
#include "PosadkaPanelData.generated.h"

UCLASS()
class POSADKA35_API UPosadkaPanelData : public UAssetUserData
{
    GENERATED_BODY()
public:
    UPROPERTY()
    TArray<FIntVector> Samples;
};
