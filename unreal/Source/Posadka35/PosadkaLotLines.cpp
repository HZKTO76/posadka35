#include "PosadkaLotLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaLot::Dialogue
{
static bool LoadTake(std::vector<int16_t>& Bed,const Line& L)
{
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/77")/
        (FString(UTF8_TO_TCHAR(L.Part.Id))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Data;
    return Bytes>=4800 && Bytes<=48*Limit && !(Bytes%2) &&
        FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
        Overlay(Bed,L,Data.GetData(),Data.Num());
}
std::vector<int16_t> Play(const Take& V){return Render(V,LoadTake);}
std::vector<int16_t> Compare(){return Compare(LoadTake);}
}
