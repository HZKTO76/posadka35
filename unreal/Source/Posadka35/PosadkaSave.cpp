// Сборка «Сарая», отдельные профили мастерской, эмаль, колёса и посадка других машин.
// При примерке и в режиме -PosadkaSmoke сохранение не трогаем.
#include "PosadkaMode.h"

#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PosadkaGarageSave.h"

namespace
{
FString BuildPath(int Budget)
{
    if (Budget) return FPaths::ProjectSavedDir() / FString::Printf(TEXT("SaveGames/Workshop_%d.p35save"),Budget);
    return FPaths::ProjectSavedDir() / TEXT("SaveGames/Saray.p35save");
}

FString FleetPaintPath(int32 Variant)
{
    if (Variant>=PosadkaLineup::Original)
        return FPaths::ProjectSavedDir() / FString::Printf(TEXT("SaveGames/FleetPaint_%s.p35save"),
            UTF8_TO_TCHAR(PosadkaLineup::Cars[Variant].Spec.Type));
    return FPaths::ProjectSavedDir() / TEXT("SaveGames/FleetPaint.p35save");
}

FString FleetWheelsPath(int32 Variant)
{
    if (Variant>=PosadkaLineup::Original)
        return FPaths::ProjectSavedDir() / FString::Printf(TEXT("SaveGames/FleetWheels_%s.p35save"),
            UTF8_TO_TCHAR(PosadkaLineup::Cars[Variant].Spec.Type));
    return FPaths::ProjectSavedDir() / TEXT("SaveGames/FleetWheels.p35save");
}

FString FleetRidePath()
{
    return FPaths::ProjectSavedDir() / TEXT("SaveGames/FleetRide.p35save");
}

bool WriteProfile(const FString& Path,const std::string& Value,std::size_t Limit,bool& Valid)
{
    const FString Temp=Path+TEXT(".tmp"), Backup=Path+TEXT(".bak");
    auto& Files=IFileManager::Get();
    if (Value.empty() || Value.size()>Limit || !Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(Value.data()),int32(Value.size()));
    if (!FFileHelper::SaveArrayToFile(Bytes,*Temp)) return false;
    // Повреждённый основной файл не должен вытеснять исправную резервную копию.
    if (Valid && Files.Copy(*Backup,*Path,true)!=COPY_OK) return false;
    if (!Files.Move(*Path,*Temp,true)) return false;
    Valid=true;
    return true;
}
}

void APosadkaMode::DemoNotice(float Seconds)
{
    SaveStatus=bKharovsk ? TEXT("«Харовск»    •    Без автосохранения") :
                           TEXT("«Север 35»    •    Без автосохранения");
    SaveTimer=Seconds;
}

void APosadkaMode::LoadBuild()
{
    auto& Files=IFileManager::Get();
    if (bBenchEnabled || bKharovsk)
    {
        const FString Demo=FPaths::ProjectContentDir() / (bKharovsk ? TEXT("PosadkaExamples/Kharovsk.p35save") :
                                                                    TEXT("PosadkaExamples/Sever35.p35save"));
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*Demo) || Bytes.IsEmpty() ||
            !PosadkaGarageSave::Restore(std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num()),Style,Stickers))
            Error=bKharovsk ? TEXT("Не удалось загрузить демонстрационную сборку «Харовск»") :
                              TEXT("Не удалось загрузить демонстрационную сборку «Север 35»");
        return;
    }
    if (!Shop.Budget)
    {
        LoadFleetPaint();
        LoadFleetWheels();
    }
    const FString Path=BuildPath(Shop.Budget);
    const auto Limit=Shop.Budget ? PosadkaShop::MaxBytes : PosadkaGarageSave::MaxBytes;
    bool Found=false;
    for (bool Backup : {false,true})
    {
        const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
        const int64 Size=Files.FileSize(*Candidate);
        if (Size<0) continue;
        Found=true;
        TArray<uint8> Bytes;
        const bool Loaded=Size>0 && Size<=int64(Limit) && FFileHelper::LoadFileToArray(Bytes,*Candidate) && Bytes.Num()==Size;
        const std::string DataBytes=Loaded ? std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num()) : std::string{};
        if (Loaded && (Shop.Budget ? PosadkaShop::Restore(DataBytes,Shop.Budget,Shop.Wallet,Style,Stickers) :
                       PosadkaGarageSave::Restore(DataBytes,Style,Stickers)))
        {
            bPrimaryValid=!Backup;
            if (Backup)
            {
                SaveStatus=TEXT("Восстановлена резервная сборка");
                SaveTimer=5;
            }
            return;
        }
        SaveStatus=TEXT("Не удалось прочитать сборку «Сарая»");
        SaveTimer=6;
    }
    // Не заменяем повреждённый платный профиль новой сборкой при первой же покупке.
    if (Shop.Budget && Found) Error=TEXT("Не удалось прочитать профиль мастерской и его резервную копию");
}

void APosadkaMode::SaveBuild()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    if (bBenchEnabled || bKharovsk)
    {
        DemoNotice(3.f);
        return;
    }
    if (!Shop.Budget) WriteBuild(PosadkaGarageSave::Encode(Style,Stickers));
}

bool APosadkaMode::WriteBuild(const std::string& Value)
{
    const auto Limit=Shop.Budget ? PosadkaShop::MaxBytes : PosadkaGarageSave::MaxBytes;
    SaveTimer=5;
    SaveStatus=TEXT("Не удалось сохранить сборку «Сарая»");
    if (!WriteProfile(BuildPath(Shop.Budget),Value,Limit,bPrimaryValid)) return false;
    SaveStatus=TEXT("Сборка «Сарая» сохранена");
    SaveTimer=2.2f;
    return true;
}

void APosadkaMode::LoadFleetPaint()
{
    const FString Path=FleetPaintPath(Variant);
    for (bool Backup : {false,true})
    {
        const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
        const int64 Size=IFileManager::Get().FileSize(*Candidate);
        if (Size<0) continue;
        TArray<uint8> Bytes;
        if (Size>0 && Size<=int64(FleetPaint.MaxBytes) && FFileHelper::LoadFileToArray(Bytes,*Candidate) &&
            Bytes.Num()==Size && FleetPaint.Restore(std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num())))
        {
            bFleetValid=!Backup;
            if (Backup)
            {
                SaveStatus=TEXT("Окраска машин восстановлена из копии");
                SaveTimer=5;
            }
            return;
        }
        SaveStatus=TEXT("Не удалось прочитать окраску машин");
        SaveTimer=6;
    }
}

void APosadkaMode::LoadFleetWheels()
{
    const FString Path=FleetWheelsPath(Variant);
    bWheelsValid=false;
    for (bool Backup : {false,true})
    {
        const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
        const int64 Size=IFileManager::Get().FileSize(*Candidate);
        if (Size<0) continue;
        TArray<uint8> Bytes;
        if (Size>0 && Size<=int64(FleetWheels.MaxBytes) && FFileHelper::LoadFileToArray(Bytes,*Candidate) &&
            Bytes.Num()==Size && FleetWheels.Restore(std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num())))
        {
            bWheelsValid=!Backup;
            if (Backup)
            {
                SaveStatus=TEXT("Настройки колёс восстановлены из копии");
                SaveTimer=5;
            }
            return;
        }
        SaveStatus=TEXT("Не удалось прочитать настройки колёс");
        SaveTimer=6;
    }
}

void APosadkaMode::LoadFleetRide()
{
    if (Shop.Budget || bBenchEnabled || bKharovsk || FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    const FString Path=FleetRidePath();
    FleetRide.PrimaryValid=false;
    FleetRide.Writable=false;
    bool Found=false;
    for (bool Backup : {false,true})
    {
        const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
        const int64 Size=IFileManager::Get().FileSize(*Candidate);
        if (Size<0) continue;
        Found=true;
        TArray<uint8> Bytes;
        if (Size<=0 || Size>int64(FleetRide.MaxBytes) || !FFileHelper::LoadFileToArray(Bytes,*Candidate) ||
            Bytes.Num()!=Size) continue;
        const std::string Profile(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num());
        // Не затираем профиль другой версии даже при наличии старой резервной копии.
        if (Profile.starts_with("P35RIDE ") && !Profile.starts_with(FleetRide.Header)) break;
        if (!FleetRide.Restore(Profile)) continue;
        FleetRide.PrimaryValid=!Backup;
        FleetRide.Writable=true;
        if (Backup)
        {
            SaveStatus=TEXT("Настройки посадки восстановлены из копии");
            SaveTimer=5;
        }
        return;
    }
    FleetRide.Writable=!Found;
    if (Found)
    {
        SaveStatus=TEXT("Не удалось прочитать посадку машин. Файл сохранён без изменений");
        SaveTimer=6;
    }
}

void APosadkaMode::SaveFleetRide()
{
    if (!Variant || Shop.Budget || FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    if (bBenchEnabled || bKharovsk) { DemoNotice(3.f); return; }
    const bool OK=FleetRide.Writable &&
        WriteProfile(FleetRidePath(),FleetRide.Encode(),FleetRide.MaxBytes,FleetRide.PrimaryValid);
    SaveStatus=OK ? TEXT("Посадка сохранена") : TEXT("Изменения посадки действуют до выхода из игры");
    SaveTimer=OK ? 2.2f : 6.f;
}

void APosadkaMode::SaveFleet(bool Body,bool Wheels)
{
    if ((!Body && !Wheels) || Shop.Budget || FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    if (bBenchEnabled || bKharovsk) { DemoNotice(3.f); return; }
    const bool BodyOK=!Body || WriteProfile(FleetPaintPath(Variant),FleetPaint.Encode(),FleetPaint.MaxBytes,bFleetValid);
    const bool WheelsOK=!Wheels || WriteProfile(FleetWheelsPath(Variant),FleetWheels.Encode(),FleetWheels.MaxBytes,bWheelsValid);
    const auto& Menu=FleetWheels.Menu;
    if (Wheels && !Body && Menu.CompactBody && Menu.Editing && !Menu.Current().Wheel())
    {
        if (Menu.Current().Id=="lashes")
            SaveStatus=WheelsOK ? (Menu.Installed.at("lashes") ? TEXT("Реснички установлены") : TEXT("Реснички сняты")) :
                                   TEXT("Ошибка записи. Реснички изменены до выхода из игры");
        else SaveStatus=WheelsOK ? TEXT("Обвес сохранён") : TEXT("Ошибка записи. Обвес изменён до выхода из игры");
    }
    else if (!BodyOK && !WheelsOK) SaveStatus=TEXT("Ошибка записи. Кузов и колёса изменены до выхода из игры");
    else if (!BodyOK) SaveStatus=TEXT("Ошибка записи. Окраска кузова до выхода из игры");
    else if (!WheelsOK) SaveStatus=TEXT("Ошибка записи. Колёса изменены до выхода из игры");
    else if (Body && Wheels) SaveStatus=TEXT("Окраска кузова и дисков сохранена");
    else SaveStatus=Body ? TEXT("Окраска кузова сохранена") : TEXT("Колёса сохранены");
    SaveTimer=BodyOK && WheelsOK ? 2.2f : 6.f;
}
