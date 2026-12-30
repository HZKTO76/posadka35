// Кадры в UFS загружаются перед показом. HUD только читает готовые текстуры.
#include "PosadkaMode.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace PosadkaFilm
{
struct Sheet
{
    const TCHAR* Folder;
    int32 Count,Width,Height;
    int32 First=0;
};

// У кадров ProjectorFilm.py трёхкомпонентный JPEG. Проверяем размер до
// распаковки, пропуская сегменты метаданных по их длине, а не поиском FF C0.
static bool Header(const uint8* Data,int32 Size,const Sheet& Spec)
{
    if (Size<12 || Data[0]!=0xff || Data[1]!=0xd8 || Data[Size-2]!=0xff || Data[Size-1]!=0xd9)
        return false;
    const auto Word=[Data](int32 I){ return 256*Data[I]+Data[I+1]; };
    for (int32 I=2;I+4<=Size-2;)
    {
        if (Data[I++]!=0xff) return false;
        while (I<Size-2 && Data[I]==0xff) ++I;
        if (I+3>Size-2) return false;
        const uint8 Marker=Data[I++];
        const int32 Length=Word(I);
        if (Length<2 || Length>Size-2-I || Marker==0xda) return false;
        if (Marker==0xc0 || Marker==0xc2)
            return Length==17 && Data[I+2]==8 && Word(I+3)==Spec.Height && Word(I+5)==Spec.Width && Data[I+7]==3;
        I+=Length;
    }
    return false;
}

static bool Valid(const UTexture2D* Frame,const Sheet& Spec)
{
    return IsValid(Frame) && Frame->GetSizeX()==Spec.Width && Frame->GetSizeY()==Spec.Height;
}

static bool Load(TArray<TObjectPtr<UTexture2D>>& Frames,const Sheet& Spec)
{
    check(IsInGameThread());
    if (Frames.Num()==Spec.Count &&
        !Frames.ContainsByPredicate([&](const TObjectPtr<UTexture2D>& Frame)
        {
            return !Valid(Frame.Get(),Spec);
        })) return true;

    Frames.Reset();
    TArray<uint8> Bytes;
    for (int32 I=0;I<Spec.Count;++I)
    {
        const FString Path=FPaths::ProjectContentDir()/FString::Printf(TEXT("PosadkaStory/%s/frame%d.jpg"),Spec.Folder,Spec.First+I);
        const int64 Size=IFileManager::Get().FileSize(*Path);
        if (Size<=0 || Size>2*1024*1024 || !FFileHelper::LoadFileToArray(Bytes,*Path) ||
            Bytes.Num()!=Size || !Header(Bytes.GetData(),Bytes.Num(),Spec))
        {
            UE_LOG(LogTemp,Warning,TEXT("Posadka story: missing or invalid JPEG %s"),*Path);
            Frames.Reset();
            return false;
        }
        UTexture2D* Frame=FImageUtils::ImportBufferAsTexture2D(TArrayView64<const uint8>(Bytes.GetData(),Bytes.Num()));
        if (!Valid(Frame,Spec))
        {
            UE_LOG(LogTemp,Warning,TEXT("Posadka story: cannot decode JPEG %s"),*Path);
            Frames.Reset();
            return false;
        }
        Frames.Add(Frame);
    }
    return true;
}
}

void APosadkaMode::ReleaseProjector()
{
    check(IsInGameThread());
    ProjectorFrames.Reset();
}

bool APosadkaMode::LoadProjector()
{
    if (!PosadkaFilm::Load(ProjectorFrames,{TEXT("Projector"),8,960,540})) return false;
    UE_LOG(LogTemp,Display,TEXT("POSADKA_PROJECTOR_OK frames=%d"),ProjectorFrames.Num());
    return true;
}

void APosadkaMode::ReleaseWaybills()
{
    check(IsInGameThread());
    WaybillFrames.Reset();
}

bool APosadkaMode::LoadWaybills()
{
    if (!PosadkaFilm::Load(WaybillFrames,{TEXT("Kopirka"),7,1560,876})) return false;
    UE_LOG(LogTemp,Display,TEXT("POSADKA_WAYBILL_OK frames=%d"),WaybillFrames.Num());
    return true;
}

// Для сверки из тетради нужны только два проявленных ракурса оборота.
// Число кадров отличает эту пару от полного набора из семи листов.
bool APosadkaMode::LoadReceipt()
{
    if (!PosadkaFilm::Load(WaybillFrames,{TEXT("Kopirka"),2,1560,876,5})) return false;
    UE_LOG(LogTemp,Display,TEXT("POSADKA_RECEIPT_OK frames=%d"),WaybillFrames.Num());
    return true;
}

void APosadkaMode::LoadBulletinFrames()
{
    // При отсутствии снимков остаются эфир с фамилиями, метки и все решения.
    PosadkaFilm::Load(BulletinFrames,{TEXT("Bulletin"),2,512,512});
}
