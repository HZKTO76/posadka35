#include "PosadkaConvoyLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaConvoy::Dialogue
{
std::vector<int16_t> Play(Event When,int Driver,bool Known,bool& Used)
{
    return Render(When,Driver,Known,Used,[](auto& Track,const Line& L)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/47")/
            (FString(UTF8_TO_TCHAR(L.Key))+TEXT(".pcm"));
        const auto Bytes=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Take;
        return Bytes>=4800 && Bytes<=48*L.LimitMs && !(Bytes%2) &&
            FFileHelper::LoadFileToArray(Take,*Path) && Take.Num()==Bytes &&
            Overlay(Track,L,Take.GetData(),Take.Num());
    });
}
}
