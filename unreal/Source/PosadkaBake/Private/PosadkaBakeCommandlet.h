// UnrealEditor-Cmd Posadka35.uproject -run=PosadkaBake
#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "PosadkaBakeCommandlet.generated.h"

UCLASS()
class UPosadkaBakeCommandlet final : public UCommandlet
{
    GENERATED_BODY()

public:
    UPosadkaBakeCommandlet(const FObjectInitializer& ObjectInitializer);
    virtual int32 Main(const FString& Params) override;
};
