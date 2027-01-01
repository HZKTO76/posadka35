#include "PosadkaSummitLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaSummit::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto& Bed,const Line& L,int At)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/93")/
            (FString(UTF8_TO_TCHAR(L.Key))+TEXT(".pcm"));
        const auto Size=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Bytes;
        return Size>=4800 && Size<=48*LimitMs && !(Size%2) &&
            FFileHelper::LoadFileToArray(Bytes,*Path) && Bytes.Num()==Size &&
            Overlay(Bed,Slot{L,At},Bytes.GetData(),Bytes.Num());
    });
}
}
