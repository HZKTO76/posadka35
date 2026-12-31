#include "PosadkaConvoyLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaConvoy::Dialogue
{
std::vector<int16_t> Play(Event When)
{
    auto Track=PosadkaSoundcheck::Foley::Sound(When);
    const auto* L=Find(When);
    if (!L) return Track;
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/47")/
        (FString(UTF8_TO_TCHAR(L->Key))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Take;
    if (Bytes>=4800 && Bytes<=48*L->LimitMs && !(Bytes%2) &&
        FFileHelper::LoadFileToArray(Take,*Path) && Take.Num()==Bytes)
        Mix(Track,*L,Take.GetData(),Take.Num());
    return Track;
}
}
