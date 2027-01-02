#include "PosadkaWarmLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaWarm::Dialogue
{
static bool LoadTake(Stereo& Bed,const Line& L)
{
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/37")/
        (FString(UTF8_TO_TCHAR(L.Key))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Data;
    return Bytes>=4800 && Bytes<=48*L.LimitMs && !(Bytes%2) &&
        FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
        Overlay(Bed,L,Data.GetData(),Data.Num());
}

Stereo Play(const Take& V,Event Cue,const PosadkaSound::Master* Song)
{
    return Render(V,Cue,Song,LoadTake);
}
}
