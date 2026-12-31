#include "PosadkaChapterSpeech.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaChapterSpeech
{
bool Read(Stereo& Bed,const Cue& L)
{
    if (!L.Key || L.Chapter<41 || L.Chapter>46 || L.LimitMs<100 || L.LimitMs>3500) return false;
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices")/
        FString::FromInt(L.Chapter)/(FString(UTF8_TO_TCHAR(L.Key))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Data;
    return Bytes>=4800 && Bytes<=48*L.LimitMs && !(Bytes%2) &&
        FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
        Overlay(Bed,L,Data.GetData(),Data.Num());
}
}
