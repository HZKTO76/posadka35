// Called only by the packaged Win64 story smoke test.
#pragma once
#include "CoreMinimal.h"

class UWorld;

namespace PosadkaMountedStory
{
bool Check(UWorld* World,FString& Error);
}
