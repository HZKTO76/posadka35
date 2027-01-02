#include "PosadkaMountedStory.h"
#include "PosadkaKros.h"
#include "PosadkaMountedVoices.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

bool PosadkaMountedStory::Check(UWorld* World,FString& Error)
{
    // Use the same virtual file system as the live dialogue, including with
    // -nosound. Check size before allocation. Keep only one take in memory.
    const FString Root=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices");
    TArray<uint8> Data;
    const auto* Failed=PosadkaMountedVoices::FirstFailure([&](const PosadkaMountedVoices::Take& Clip)
    {
        const FString Path=Root/UTF8_TO_TCHAR(Clip.Path);
        return IFileManager::Get().FileSize(*Path)==Clip.Bytes &&
            FFileHelper::LoadFileToArray(Data,*Path) && Clip.Matches(Data.GetData(),Data.Num());
    });
    if (Failed)
    {
        Error=FString::Printf(TEXT("Не читается или изменена запись PosadkaStory/Voices/%s"),
                              UTF8_TO_TCHAR(Failed->Path));
        return false;
    }
    UE_LOG(LogTemp,Display,TEXT("POSADKA_STORY_VOICES_OK takes=%d"),PosadkaMountedVoices::Count);

    auto* Probe=World ? World->SpawnActor<APosadkaKros>() : nullptr;
    const bool bReady=Probe && Probe->CheckPackagedCast();
    if (Probe) Probe->Destroy();
    if (!bReady)
    {
        Error=TEXT("Не удалось загрузить Утюга и Каспера в позе переноса");
        return false;
    }
    UE_LOG(LogTemp,Display,TEXT("POSADKA_STORY_CARRY_OK"));
    return true;
}
