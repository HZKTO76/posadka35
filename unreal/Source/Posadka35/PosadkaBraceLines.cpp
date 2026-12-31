#include "PosadkaBraceLines.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaBrace::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    auto Track=Render(V,[](auto& Bed,const Line& L)
    {
        const FString Path=FPaths::ProjectContentDir()/TEXT("PosadkaStory/Voices/56")/
            (FString(UTF8_TO_TCHAR(L.Part.Id))+TEXT(".pcm"));
        const auto Bytes=IFileManager::Get().FileSize(*Path);
        TArray<uint8> Data;
        return Bytes>=4800 && Bytes<=48*Limit && !(Bytes%2) &&
            FFileHelper::LoadFileToArray(Data,*Path) && Data.Num()==Bytes &&
            Overlay(Bed,L,Data.GetData(),Data.Num());
    });
    // Кнопка меняет исход во время падения. Очередь получает только
    // остаток, иначе второй раз звучат срыв и шаг Утюга.
    if (V.Now==Phase::Fall && V.T>0.)
    {
        if (V.T>=V.DurationMs()*.001) return {};
        const auto Offset=2*std::llround(48000.*V.T);
        Track.erase(Track.begin(),Track.begin()+Offset);
        for (int I=0;I<96 && 2*I+1<int(Track.size());++I)
            for (int C:{0,1}) Track[2*I+C]=int16_t(Track[2*I+C]*I/96);
    }
    return Track;
}
}
