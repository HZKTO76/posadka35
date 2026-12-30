// Сборка «Сарая», отдельные профили мастерской, эмаль, колёса и посадка других машин.
// При примерке и в режиме -PosadkaSmoke сохранение не трогаем.
#include "PosadkaMode.h"

#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "PosadkaGarageSave.h"
#include "PosadkaFleetStickers.h"
#include <optional>
#include <filesystem>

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

FString FilmPath(int32 Id)
{
    return FPaths::ProjectSavedDir() / FString::Printf(TEXT("SaveGames/Decals_%s.p35save"),
        UTF8_TO_TCHAR(PosadkaLineup::Cars[Id].Spec.Type));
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
    if (Wheels && !Body && Menu.Editing && !Menu.Current().Wheel())
    {
        if (Menu.Current().Id=="lashes")
            SaveStatus=WheelsOK ? (Menu.Installed.at("lashes") ? TEXT("Реснички установлены") : TEXT("Реснички сняты")) :
                                   TEXT("Ошибка записи. Реснички изменены до выхода из игры");
        else if (Menu.Current().Id=="spoiler" && Menu.SedanSpoiler())
            SaveStatus=WheelsOK ? (Menu.Installed.at("spoiler") ? TEXT("Спойлер установлен") : TEXT("Спойлер снят")) :
                                   TEXT("Ошибка записи. Спойлер изменён до выхода из игры");
        else if (Menu.Current().Id=="headlights")
            SaveStatus=(Variant==PosadkaLineup::Klassik || Variant==PosadkaLineup::Troyka) ?
                (WheelsOK ? TEXT("Фары сохранены") : TEXT("Ошибка записи. Фары изменены до выхода из игры")) :
                (WheelsOK ? TEXT("Блок-фары сохранены") : TEXT("Ошибка записи. Блок-фары изменены до выхода из игры"));
        else SaveStatus=WheelsOK ? TEXT("Обвес сохранён") : TEXT("Ошибка записи. Обвес изменён до выхода из игры");
    }
    else if (!BodyOK && !WheelsOK) SaveStatus=TEXT("Ошибка записи. Кузов и колёса изменены до выхода из игры");
    else if (!BodyOK) SaveStatus=TEXT("Ошибка записи. Окраска кузова до выхода из игры");
    else if (!WheelsOK) SaveStatus=TEXT("Ошибка записи. Колёса изменены до выхода из игры");
    else if (Body && Wheels) SaveStatus=TEXT("Окраска кузова и дисков сохранена");
    else SaveStatus=Body ? TEXT("Окраска кузова сохранена") : TEXT("Колёса сохранены");
    SaveTimer=BodyOK && WheelsOK ? 2.2f : 6.f;
}

// Подгружаем только описания слоёв, без копий текстуры 2048×2048.
// Менять машину и выбирать чужой набор можно без чтения диска на каждом шаге.
void APosadkaMode::LoadFilms()
{
    PosadkaStickers::Editor Copy;
    Copy.Stamps=Stickers.Stamps;
    if (!Copy.Init()) return;
    const auto Read=[](const FString& File)
    {
        const int64 Size=IFileManager::Get().FileSize(*File);
        TArray<uint8> Bytes;
        if (Size<=0 || Size>int64(PosadkaFleetStickers::MaxBytes) ||
            !FFileHelper::LoadFileToArray(Bytes,*File) || Bytes.Num()!=Size) return std::string{};
        return std::string(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num());
    };
    const FString Root=FPaths::ProjectContentDir()/TEXT("PosadkaExamples");
    const auto Rally=Read(Root/TEXT("Rally35.p35save"));
    if (PosadkaFleetStickers::Restore(PosadkaLineup::Matiz,Rally,Copy) && !Copy.Installed.empty())
        Films.Examples.push_back({PosadkaLineup::Matiz,"Ралли 35",std::move(Copy.Installed)});
    for (const bool Town:{false,true})
    {
        const auto Example=Read(Root/(Town ? TEXT("Kharovsk.p35save") : TEXT("Sever35.p35save")));
        auto Sample=Style;
        if (PosadkaGarageSave::Restore(Example,Sample,Copy) && !Copy.Installed.empty())
            Films.Examples.push_back({0,Town ? "Харовск" : "Север 35",std::move(Copy.Installed)});
    }
    if (bBenchEnabled || bKharovsk || FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    for (int32 I=1;I<PosadkaLineup::Count;++I)
    {
        const FString Path=FilmPath(I);
        using FilmSource=PosadkaFleetStickers::Source;
        const auto Source=PosadkaFleetStickers::Load(I,Copy,[&](bool Backup)->std::optional<std::string>
        {
            const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
            if (!IFileManager::Get().FileExists(*Candidate)) return std::nullopt;
            return Read(Candidate);
        });
        Films.Valid[I]=Source==FilmSource::Primary;
        Films.Writable[I]=Source!=FilmSource::Protected;
        if (Source==FilmSource::Primary || Source==FilmSource::Backup)
            Films.Saved[I]=std::move(Copy.Installed);
        if (Source==FilmSource::Backup)
        {
            SaveStatus=TEXT("Наклейки восстановлены из резервной копии");
            SaveTimer=5;
        }
        else if (Source==FilmSource::Protected)
        {
            SaveStatus=TEXT("Не удалось прочитать наклейки. Файлы оставлены без изменений");
            SaveTimer=6;
        }
    }
}

void APosadkaMode::SaveFilms()
{
    if (!Variant) { SaveBuild(); return; }
    if (Shop.Budget || FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"))) return;
    if (bBenchEnabled || bKharovsk) { DemoNotice(3.f); return; }
    if (!Films.Writable[Variant])
    {
        SaveStatus=TEXT("Файл наклеек защищён. Изменения действуют до выхода из игры");
        SaveTimer=6;
        return;
    }
    const bool OK=WriteProfile(FilmPath(Variant),PosadkaFleetStickers::Encode(Variant,Stickers),
                               PosadkaFleetStickers::MaxBytes,Films.Valid[Variant]);
    SaveStatus=OK ? TEXT("Наклейки сохранены") : TEXT("Ошибка записи. Наклейки изменены до выхода из игры");
    SaveTimer=OK ? 2.2f : 6.f;
}

namespace
{
FString StoryPath(bool Free)
{
    if (Free) return FPaths::ProjectSavedDir()/TEXT("SaveGames/FreeRoam.p35save");
    return FPaths::ProjectSavedDir()/TEXT("SaveGames/Story.p35save");
}

bool StorySaveEnabled(bool Free)
{
    return Free!=FParse::Param(FCommandLine::Get(),TEXT("PosadkaStory")) &&
          !FParse::Param(FCommandLine::Get(),TEXT("StoryRehearsal")) &&
          !FParse::Param(FCommandLine::Get(),TEXT("PosadkaSmoke"));
}

bool ReadStoryPair(const FString& Path,PosadkaStory::Campaign& Campaign,bool& Primary,bool Free)
{
    auto& Files=IFileManager::Get();
    Primary=false;
    bool Found=false;
    for (bool Backup:{false,true})
    {
        const FString Candidate=Backup ? Path+TEXT(".bak") : Path;
        const int64 Size=Files.FileSize(*Candidate);
        if (Size<0)
        {
            // FileSize возвращает -1 и при отказе в доступе. Начинаем
            // новую игру только при подтверждённом отсутствии обоих файлов.
            const FString Local=Files.ConvertToAbsolutePathForExternalAppForRead(*Candidate);
            if (Local.IsEmpty()) return false;
            std::error_code Error;
            const auto Status=std::filesystem::symlink_status(std::filesystem::path(*Local),Error);
            if (Status.type()!=std::filesystem::file_type::not_found ||
                (Error && Error!=std::errc::no_such_file_or_directory)) return false;
            continue;
        }
        Found=true;
        if (Size!=8) continue;
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*Candidate) || Bytes.Num()!=Size) return false;
        if (!Campaign.Decode(Bytes.GetData(),Bytes.Num())) continue;
        if (Free && Campaign.Place!=PosadkaStory::Stop::Start) return false;
        Primary=!Backup;
        return true;
    }
    return !Found;
}
}

bool APosadkaMode::ReadStory()
{
    PosadkaStory::Campaign Loaded;
    if (!StorySaveEnabled(bFreeDuo) || !ReadStoryPair(StoryPath(bFreeDuo),Loaded,bStoryPrimary,bFreeDuo)) return false;
    Story=Loaded;
    StoryDisk=Story.Encode();
    return true;
}

bool APosadkaMode::SaveStory()
{
    if (!StorySaveEnabled(bFreeDuo) || (bFreeDuo && Story.Place!=PosadkaStory::Stop::Start)) return false;
    const FString Path=StoryPath(bFreeDuo);
    // Перед ротацией проверяем, что основной файл по-прежнему пригоден
    // для копирования. После восстановления из .bak сохраняем копию.
    PosadkaStory::Campaign Checkpoint;
    bool Primary=false;
    if (!ReadStoryPair(Path,Checkpoint,Primary,bFreeDuo) || Primary!=bStoryPrimary || Checkpoint.Encode()!=StoryDisk)
        return false;
    const auto Bytes=Story.Encode();
    if (!WriteProfile(Path,std::string(reinterpret_cast<const char*>(Bytes.data()),Bytes.size()),8,bStoryPrimary))
        return false;
    StoryDisk=Bytes;
    return true;
}
