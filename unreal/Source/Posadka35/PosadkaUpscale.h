// Переключение временной реконструкции после загрузки необязательных плагинов UE.
#pragma once

#include "CoreMinimal.h"

class FPosadkaUpscale
{
public:
    void Init();
    void Cycle();
    FString Status() const;

private:
    float OriginalPercentage = 100.0f;
    int32 Cursor = 0;
    bool bInitialized = false;
    FString Message;
};
