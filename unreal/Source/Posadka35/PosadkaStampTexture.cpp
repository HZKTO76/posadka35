// Одна текстура на автомобиль. После первой загрузки меняются только
// прямоугольники, которые редактор перерисовал на каждом из пяти уровней.
#include "PosadkaMode.h"

#include "Engine/Texture.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHITypes.h"
#include "TextureResource.h"

namespace PosadkaStamps
{
constexpr int32 Side = 2048;
constexpr int32 BytesPerPixel = 4;
constexpr int32 MaskBytes = 512 * 512;

UTexture2D* CreateAtlas(const PosadkaInk::Surface& Ink)
{
    UTexture2D* Texture = UTexture2D::CreateTransient(Side, Side, PF_B8G8R8A8);
    if (!Texture) return nullptr;
    FTexturePlatformData* Platform = Texture->GetPlatformData();
    if (!Platform || Platform->Mips.Num() != 1) return nullptr;
    Texture->SRGB = false;
    Texture->NeverStream = true;
    Texture->AddressX = TA_Clamp;
    Texture->AddressY = TA_Clamp;
    Texture->Filter = TF_Trilinear;
    for (int32 Level = 0; Level < int32(Ink.Pixels.size()); ++Level)
    {
        const int32 N = Side >> Level;
        const auto& Pixels = Ink.Pixels[Level];
        if (Pixels.size() != std::size_t(N*N*BytesPerPixel)) return nullptr;
        // CreateTransient уже создал нулевой уровень.
        if (Level) Platform->Mips.Add(new FTexture2DMipMap(N, N, 1));
        auto& Data = Platform->Mips[Level].BulkData;
        Data.Lock(LOCK_READ_WRITE);
        void* Target = Data.Realloc(N*N*BytesPerPixel);
        if (!Target)
        {
            Data.Unlock();
            return nullptr;
        }
        FMemory::Memcpy(Target, Pixels.data(), Pixels.size());
        Data.Unlock();
    }
    Texture->UpdateResource();
    return Texture;
}

// У команды рендера своя копия пикселей. Её нельзя привязывать к времени
// жизни APosadkaMode или Ink, которые могут измениться уже на следующем кадре.
struct FStampPatch
{
    FUpdateTextureRegion2D Region;
    TArray<uint8> Bytes;
};

void UploadChanges(UTexture2D* Texture, const PosadkaInk::Surface& Ink)
{
    for (int32 Level = 0; Level < int32(Ink.Pixels.size()); ++Level)
    {
        // Surface выравнивает границы по 16, включая старый след при переносе.
        const int32 X = Ink.X >> Level, Y = Ink.Y >> Level;
        const int32 W = Ink.Width >> Level, H = Ink.Height >> Level;
        const int32 Pitch = W*BytesPerPixel, Stride = (Side >> Level)*BytesPerPixel;
        const auto* Source = Ink.Pixels[Level].data() + Y*Stride + X*BytesPerPixel;
        auto Patch = MakeShared<FStampPatch, ESPMode::ThreadSafe>();
        Patch->Region = FUpdateTextureRegion2D(X, Y, 0, 0, W, H);
        Patch->Bytes.SetNumUninitialized(Pitch*H);
        for (int32 Row = 0; Row < H; ++Row)
            FMemory::Memcpy(Patch->Bytes.GetData() + Row*Pitch, Source + Row*Stride, Pitch);
        // Захват удерживает и Region, и буфер до освобождения команды,
        // в том числе если RHI не принял обновление.
        Texture->UpdateTextureRegions(Level, 1, &Patch->Region, Pitch, BytesPerPixel,
            Patch->Bytes.GetData(), [Patch](uint8*, const FUpdateTextureRegion2D*) { (void)Patch; });
    }
}
}

void APosadkaMode::UpdateStickers(bool Sync)
{
    const auto& Layers = Films.Visible(Stickers);
    const bool HasStickers = !Layers.empty();
    if (HasStickers)
    {
        if (Stickers.Stamps.empty() || Stickers.Stamps.size() > std::size_t(MAX_int32 / PosadkaStamps::MaskBytes))
        {
            Error = TEXT("Некорректное количество наклеек в каталоге");
            return;
        }
        const int32 Count = int32(Stickers.Stamps.size());
        const int32 Expected = Count * PosadkaStamps::MaskBytes;
        if (StampMasks.IsEmpty())
        {
            const FString Path = FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime/stamps.bin");
            if (IFileManager::Get().FileSize(*Path) != Expected ||
                !FFileHelper::LoadFileToArray(StampMasks, *Path))
            {
                Error = TEXT("Не удалось прочитать маски наклеек из stamps.bin");
                return;
            }
        }
        // Буфер не изменяется до конца сеанса. Surface хранит адрес первой маски.
        if (StampMasks.Num() != Expected)
        {
            Error = TEXT("Размер stamps.bin не соответствует каталогу");
            return;
        }
        const bool Changed = Ink.Draw(Layers, StampMasks.GetData(), Count);
        if (!StickerTexture)
        {
            StickerTexture = PosadkaStamps::CreateAtlas(Ink);
            if (!StickerTexture)
            {
                Error = TEXT("Не удалось создать текстуру наклеек");
                return;
            }
        }
        else if (Changed) PosadkaStamps::UploadChanges(StickerTexture, Ink);
    }

    // При сравнении с чистой эмалью скрываем плёнку без уничтожения атласа.
    if (Sync && bAppliedStickers != HasStickers) SyncStyle();
}
