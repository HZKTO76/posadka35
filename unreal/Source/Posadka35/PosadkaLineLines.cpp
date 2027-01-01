#include "PosadkaLineLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaLine::Dialogue
{
static bool LoadTake(std::vector<int16_t>& Bed,const Line& L)
{
    const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/81")/
        (FString(UTF8_TO_TCHAR(L.Part.Id))+TEXT(".pcm"));
    const auto Bytes=IFileManager::Get().FileSize(*Path);
    TArray<uint8> Data;
    return Bytes>=4800 && Bytes<=48*Limit && !(Bytes%2) &&
        FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
        Overlay(Bed,L,Data.GetData(),Data.Num());
}
std::vector<int16_t> Play(Beat Part,const PosadkaChapters::Reading& B,int Pick){return Render(Part,B,Pick,LoadTake);}
}
