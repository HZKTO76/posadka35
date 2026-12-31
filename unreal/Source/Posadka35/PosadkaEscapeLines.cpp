#include "PosadkaEscapeLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaEscape::Dialogue
{
std::vector<int16_t> Play(Event E,bool UtugDrives)
{
    return Render(E,UtugDrives,[](auto& Bed,const Slot& L)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/58")/
            (FString(UTF8_TO_TCHAR(L.Part.Key))+TEXT(".pcm"));
        const auto Bytes=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Data;
        return Bytes>=4800 && Bytes<=48*DurationMs && !(Bytes%2) &&
            FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
            Overlay(Bed,L,Data.GetData(),Data.Num());
    });
}
}
