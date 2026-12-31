#include "PosadkaLeftLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaLeft::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Source)
{
    return Render(V,Source,[](auto& Bed,const Line& L)
    {
        const FString Path=FPaths::ProjectContentDir()/
            (Relay(L.Part) ? TEXT("PosadkaStory/Voices/67"):TEXT("PosadkaStory/Voices/68"))/
            (FString(UTF8_TO_TCHAR(L.Part.Id))+TEXT(".pcm"));
        const auto Bytes=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Data;
        return Bytes>=4800 && Bytes<=48*Limit && !(Bytes%2) &&
            FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
            Overlay(Bed,L,Data.GetData(),Data.Num());
    });
}
}
