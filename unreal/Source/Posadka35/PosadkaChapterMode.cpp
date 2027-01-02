// Проверка ветвлений за рулём. Журнал хранится отдельно от слотов «Двух ключей» и свободной поездки.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <filesystem>
#include <string_view>
#include <fcntl.h>
#ifdef _WIN32
#include <io.h>
#include <share.h>
#include <sys/stat.h>
#else
#include <sys/file.h>
#include <unistd.h>
#endif

namespace
{
constexpr bool ChapterFileSizeValid(int64 Size) {return Size>0 && Size<=128;}
static_assert(!ChapterFileSizeValid(0) && ChapterFileSizeValid(128) && !ChapterFileSizeValid(129));

FString ChapterFile()
{
    return FPaths::ProjectSavedDir()/TEXT("SaveGames/ChapterReading.p35story");
}
bool ReadChapterJournalFile(const FString& Path,std::string& Out)
{
    auto& Files=IFileManager::Get();
    const auto Size=Files.FileSize(*Path);
    if (Size<0)
    {
        const FString Local=Files.ConvertToAbsolutePathForExternalAppForRead(*Path);
        if (Local.IsEmpty()) return false;
        std::error_code Ec;
        const auto Status=std::filesystem::symlink_status(std::filesystem::path(*Local),Ec);
        if (Status.type()!=std::filesystem::file_type::not_found ||
            (Ec && Ec!=std::errc::no_such_file_or_directory)) return false;
        Out.clear();
        return true;
    }
    TArray<uint8> Bytes;
    if (!ChapterFileSizeValid(Size) || !FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()!=Size) return false;
    Out.assign(reinterpret_cast<const char*>(Bytes.GetData()),Bytes.Num());
    return true;
}

bool ReadChapters(std::string& Out)
{
    return ReadChapterJournalFile(ChapterFile(),Out);
}

// Не удаляем файл замка. При закрытии дескриптора (включая аварийный
// выход) ОС сама снимает блокировку. Два клиента используют один путь.
class FChapterJournalLock
{
    int Descriptor=-1;
public:
    explicit FChapterJournalLock(const std::filesystem::path& Path)
    {
#ifdef _WIN32
        if (_wsopen_s(&Descriptor,Path.c_str(),_O_WRONLY|_O_CREAT|_O_NOINHERIT,
                      _SH_DENYRW,_S_IREAD|_S_IWRITE)!=0) Descriptor=-1;
#else
        Descriptor=::open(Path.c_str(),O_WRONLY|O_CREAT|O_CLOEXEC,0600);
        if (Descriptor>=0 && ::flock(Descriptor,LOCK_EX|LOCK_NB)!=0)
        {
            ::close(Descriptor);
            Descriptor=-1;
        }
#endif
    }
    ~FChapterJournalLock()
    {
        if (Descriptor<0) return;
#ifdef _WIN32
        _close(Descriptor);
#else
        ::close(Descriptor);
#endif
    }
    FChapterJournalLock(const FChapterJournalLock&)=delete;
    FChapterJournalLock& operator=(const FChapterJournalLock&)=delete;
    bool Held() const {return Descriptor>=0;}
};

// Не открываем .tmp на усечение, если это ссылка на журнал или чужой файл.
// Основной путь также не должен быть ссылкой на .tmp.
bool ChapterJournalWritablePath(const std::filesystem::path& Path)
{
    std::error_code Ec;
    const auto Status=std::filesystem::symlink_status(Path,Ec);
    if (Status.type()==std::filesystem::file_type::not_found)
        return !Ec || Ec==std::errc::no_such_file_or_directory;
    return !Ec && std::filesystem::is_regular_file(Status) &&
           std::filesystem::hard_link_count(Path,Ec)==1 && !Ec;
}

bool WriteChapterJournal(const std::string& State,const std::string& Expected)
{
    const FString Path=ChapterFile();
    const FString Temp=Path+TEXT(".tmp");
    auto& Files=IFileManager::Get();
    if (!Files.MakeDirectory(*FPaths::GetPath(Path),true)) return false;
    const FString Destination=Files.ConvertToAbsolutePathForExternalAppForWrite(*Path);
    const FString Source=Files.ConvertToAbsolutePathForExternalAppForWrite(*Temp);
    if (Destination.IsEmpty() || Source.IsEmpty()) return false;
    const FChapterJournalLock Lock(*(Destination+TEXT(".lock")));
    std::string Check;
    if (!Lock.Held() || !ChapterJournalWritablePath(*Destination) ||
        !ChapterJournalWritablePath(*Source) || !ReadChapters(Check) || Check!=Expected) return false;
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(State.data()),int32(State.size()));
    if (!FFileHelper::SaveArrayToFile(Bytes,*Temp) ||
        !ReadChapterJournalFile(Temp,Check) || Check!=State ||
        !ReadChapters(Check) || Check!=Expected) return false;

    // Замена в том же каталоге без предварительного удаления текущего
    // журнала. При ошибке переименования остаётся прежняя запись.
    std::error_code Ec;
    std::filesystem::rename(std::filesystem::path(*Source),std::filesystem::path(*Destination),Ec);
    return !Ec;
}
}

void APosadkaMode::BeginChapters()
{
    if (Motel.Halt.Speaker.Active()) StopHaltSound();
    if (Chapters.Reply.Active() || (Chapters.Book.Page==92 && Chapters.Book.Answered)) StopSpoolSound();
    Chapters.Ring={};Chapters.Reply={};
    if (bChapterProbe) return; // Проверка клиента работает с чистой книгой в памяти.
    if (SignalTrial)
    {
        // Снимки до выбора у номера и до выбора дороги. ThroughSignal и
        // ThroughWharf проверяют совпадение с живым проходом от кофейни.
        constexpr std::string_view Snapshots[]={
            "R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33LO313231P1T1VXadi313Zjlqtv12Q.",
            "P35C3/0B/2222212221122122121112212221121112222222B321222212231112S2U22222g12222o1s2211.",
            "R/K/E30/B29/L20/D28/S26/P35A3/0G/13323323311311132122211213323333331313313E1G1H11KM122221Q1T3WXcfh2111kmqrv12z.",
            "R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33LO313231P1T1VXadi313Zjlqtv12Q1afg.",
            "P35C3/0B/2222212221122122121112212221121112222222B321222212231112S2U22222g12222o1s22112212.",
            "R/K/E30/B29/L20/D28/S26/P35A3/0G/13323323311311132122211213323333331313313E1G1H11KM122221Q1T3WXcfh2111kmqrv12zkbeo."
        };
        if (SignalTrial<1 || SignalTrial>6 || !Chapters.Book.Decode(Snapshots[SignalTrial-1]) ||
            Chapters.Book.Page!=(SignalTrial>3 ? 81:77) || Chapters.Book.Choice[63]!=(SignalTrial-1)%3+1)
            ChapterWarning=TEXT("Не удалось открыть эпизод. Без записи.");
        else
        {
            Story.Lead=PosadkaStory::Hero::Tsarev;
            ChapterWarning=SignalTrial>3 ? TEXT("Выезд от ДК    ·    без записи"):TEXT("Номер 405    ·    без записи");
        }
        return;
    }
    if (ApronTrial)
    {
        // ThroughAirfield сверяет снимки на выходе из ангара с полным проходом.
        constexpr std::string_view AfterHangar[]={
            "R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33LO313231P1T1VXadi313Zjlqt.",
            "P35C3/0B/2222212221122122121112212221121112222222B321222212231112S2U22222g12222o1s.",
            "R/K/E30/B29/L20/D28/S26/P35A3/0G/13323323311311132122211213323333331313313E1G1H11KM122221Q1T3WXcfh2111kmqr."
        };
        if (ApronTrial<1 || ApronTrial>3 || !Chapters.Book.Decode(AfterHangar[ApronTrial-1]) ||
            Chapters.Book.Page!=73 || Chapters.Book.Choice[63]!=ApronTrial)
            ChapterWarning=TEXT("Не удалось открыть перрон. Без записи.");
        else
        {
            Story.Lead=PosadkaStory::Hero::Tsarev;
            ChapterWarning=TEXT("Перрон    ·    пробная поездка без записи");
        }
        return;
    }
    if (CinemaTrial)
    {
        // Реальные сохранения после №63. ThroughCinema сравнивает их с тремя
        // проходами от кофейни. В этом режиме диск вообще не открываем.
        constexpr std::string_view Concerts[]={
            "R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33LO313231P1T1VXad.",
            "P35C3/0B/2222212221122122121112212221121112222222B321222212231112S2U22222.",
            "R/K/E30/B29/L20/D28/S26/P35A3/0G/13323323311311132122211213323333331313313E1G1H11KM122221Q1T3WXcf."
        };
        if (CinemaTrial<1 || CinemaTrial>3 || !Chapters.Book.Decode(Concerts[CinemaTrial-1]) ||
            Chapters.Book.Page!=64 || Chapters.Book.Choice[63]!=CinemaTrial)
            ChapterWarning=TEXT("Не удалось открыть кинозал. Без записи.");
        else
        {
            Story.Lead=PosadkaStory::Hero::Tsarev;
            ChapterWarning=TEXT("Кинозал    ·    пробная поездка без записи");
        }
        return;
    }
    if (bBankTrial)
    {
        // Снимок с пути 0 в ThroughBank. Проверяется по журналу от пролога.
        constexpr std::string_view AfterBus="R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33LO31323.";
        if (!Chapters.Book.Decode(AfterBus) || Chapters.Book.Page!=55 || !Chapters.Book.FareCovered())
            ChapterWarning=TEXT("Не удалось открыть пробную поездку. Без записи.");
        else
        {
            Story.Lead=PosadkaStory::Hero::Tsarev;
            ChapterWarning=TEXT("Банк    ·    пробная поездка без записи");
        }
        return;
    }
    if (bStudioTrial)
    {
        // После совместного выступления. ThroughStudio сверяет этот снимок
        // с непрерывным прохождением от кофейни без подстановки решений.
        constexpr std::string_view AfterConcert="R/K/B29/S26/P35A3/0H/33313333311333312123313131113121133111131D3G3J33L.";
        if (!Chapters.Book.Decode(AfterConcert) || Chapters.Book.Page!=49 || !Chapters.Book.BothNamed)
            ChapterWarning=TEXT("Не удалось открыть пробную поездку. Без записи.");
        else
        {
            Story.Lead=PosadkaStory::Hero::Utyug;
            ChapterWarning=TEXT("Пробная поездка    ·    без записи");
        }
        return;
    }
    if (!ReadChapters(ChapterDisk) || (!ChapterDisk.empty() &&
        !DeskOrder.Load(ChapterDisk,Chapters.Book,PardonOrder,LandingOrder,RotorOrder,RoccoOrder,RoofOrder,GraceOrder,PriceOrder,WharfOrder,GiftOrder,LineOrder,ReelOrder,HaltOrder,SpoolOrder,LotOrder,SilenceOrder,PierOrder,BackwaterOrder,ApronOrder,CargoOrder,RelayOrder,MidnightOrder,AirliftOrder,LeftOrder,MeetOrder,ScoreOrder,HeirOrder,CinemaOrder,SoloOrder,TourOrder,CylinderOrder,SuiteOrder,FundOrder,EscapeOrder,EightOrder,BraceOrder,CourtesyOrder,BusStopOrder,YardOrder,AdvanceOrder,StudioOrder,WindowOrder,ContractOrder,ConcertOrder,ConvoyOrder,SidingOrder,SpareOrder,LatchOrder,WallOrder,LetterOrder,DuetOrder,ProofOrder,AppraisalOrder,MarketOrder,WarmOrder,SpotOrder,Delivery,ReturnRide,Evac,Fair,Motel.Trip,WestNote,AshYard,BeatRide,Gate,Ditch,Freight,CafeRoad)))
    {
        ChapterWarning=TEXT("Не удалось прочитать журнал. Файл сохранён, репетиция без записи.");
    }
    // В режиме глав обычный слот дуэта не читается. До RestoreLead выбираем
    // владельца руля по этапу, включая холодный запуск после передачи на Tab.
    else if (PosadkaBeat::Injury(Chapters.Book.Page) || Chapters.Book.Page==91) Story.Lead=PosadkaStory::Hero::Utyug;
    else if (Chapters.Book.Page==90 && PardonOrder.Active())
        Story.Lead=PardonOrder.WantsFriend() ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==89 && LandingOrder.Active())
        Story.Lead=LandingOrder.WantsFriend() ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==88 && RotorOrder.Active()) Story.Lead=PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==87 && RoccoOrder.Active()) Story.Lead=PosadkaStory::Hero::Utyug;
    else if (Chapters.Book.Page==86 && RoofOrder.Active())
        Story.Lead=RoofOrder.Partner ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==70)
        Story.Lead=MidnightOrder.Tsarev ? PosadkaStory::Hero::Tsarev:PosadkaStory::Hero::Utyug;
    else if (Chapters.Book.Page==81 && LineOrder.Active())
        Story.Lead=LineOrder.Partner ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==79 && HaltOrder.Active())
        Story.Lead=HaltOrder.Partner ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==55)
        Story.Lead=PosadkaCourtesy::Partner(CourtesyOrder.Resume) ?
            PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==60 && SuiteOrder.Active())
        Story.Lead=SuiteOrder.UtugDrives() ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==59)
        Story.Lead=FundOrder.Trip ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if (Chapters.Book.Page==58)
        Story.Lead=EscapeOrder.Swapped ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
    else if ((Chapters.Book.Page==80 && ReelOrder.Active()) || Chapters.Book.Page==57 || Chapters.Book.Page==63 || Chapters.Book.Page==71 || Chapters.Book.Page==73 || Chapters.Book.Page==75 || Chapters.Book.Page==76 || Chapters.Book.Page==77 ||
             (Chapters.Book.Page==68 && LeftOrder.Active()))
        Story.Lead=PosadkaStory::Hero::Tsarev;
    else if ((Chapters.Book.Page==82 && GiftOrder.Active()) || (Chapters.Book.Page==78 && SpoolOrder.Active()) || Chapters.Book.Page==74 || Chapters.Book.Page==72 || Chapters.Book.Page==56 || (Chapters.Book.Page==62 && TourOrder.Active()) ||
             (Chapters.Book.Page==66 && ScoreOrder.Active()) || (Chapters.Book.Page==67 && MeetOrder.Active()) ||
             (Chapters.Book.Page==69 && AirliftOrder.Active()))
        Story.Lead=PosadkaStory::Hero::Utyug;
    else if (Chapters.Book.Page==9 && (!CafeRoad.Active() || CafeRoad.WantsFriend()))
        Story.Lead=PosadkaStory::Hero::Utyug;
}

void APosadkaMode::SaveChapters()
{
    if (bChapterProbe || bStudioTrial || bBankTrial || CinemaTrial || ApronTrial || SignalTrial) return;
    if (!ChapterWarning.IsEmpty()) return;
    std::string Check;
    if (!ReadChapters(Check) || Check!=ChapterDisk)
    {
        ChapterWarning=TEXT("Журнал изменился. Дальше без записи.");
        return;
    }
    const auto Previous=Evac.Save(Chapters.Book,Fair.Save(Chapters.Book,Motel.Trip.Save(Chapters.Book,WestNote.Save(Chapters.Book,AshYard.Save(Chapters.Book,
        BeatRide.Save(Chapters.Book,Gate.Save(Chapters.Book,Ditch,Freight,CafeRoad)))))));
    const auto Station=WarmOrder.Save(Chapters.Book,SpotOrder.Save(Chapters.Book,Delivery.Save(Chapters.Book,ReturnRide.Save(Chapters.Book,Previous))));
    const auto Shop=AppraisalOrder.Save(Chapters.Book,MarketOrder.Save(Chapters.Book,Station));
    const auto Act=DuetOrder.Save(Chapters.Book,ProofOrder.Save(Chapters.Book,Shop));
    const auto Workshop=WallOrder.Save(Chapters.Book,LetterOrder.Save(Chapters.Book,Act));
    const auto Yard=LatchOrder.Save(Chapters.Book,Workshop);
    const auto Keys=SpareOrder.Save(Chapters.Book,Yard);
    const auto Tour=ConcertOrder.Save(Chapters.Book,ConvoyOrder.Save(Chapters.Book,SidingOrder.Save(Chapters.Book,Keys)));
    const auto Desk=StudioOrder.Save(Chapters.Book,WindowOrder.Save(Chapters.Book,ContractOrder.Save(Chapters.Book,Tour)));
    const auto Street=YardOrder.Save(Chapters.Book,AdvanceOrder.Save(Chapters.Book,Desk));
    const auto Bank=CourtesyOrder.Save(Chapters.Book,BusStopOrder.Save(Chapters.Book,Street));
    const auto ChaseExit=EscapeOrder.Save(Chapters.Book,EightOrder.Save(Chapters.Book,BraceOrder.Save(Chapters.Book,Bank)));
    const auto Hotel=SuiteOrder.Save(Chapters.Book,FundOrder.Save(Chapters.Book,ChaseExit));
    const auto Receipt=TourOrder.Save(Chapters.Book,CylinderOrder.Save(Chapters.Book,Hotel));
    const auto RiverBank=HeirOrder.Save(Chapters.Book,CinemaOrder.Save(Chapters.Book,SoloOrder.Save(Chapters.Book,Receipt)));
    const auto Show=MeetOrder.Save(Chapters.Book,ScoreOrder.Save(Chapters.Book,RiverBank));
    const auto Flight=AirliftOrder.Save(Chapters.Book,LeftOrder.Save(Chapters.Book,Show));
    const auto MidnightSave=MidnightOrder.Save(Chapters.Book,Flight);
    const auto RadioSave=RelayOrder.Save(Chapters.Book,MidnightSave);
    const auto HangarSave=CargoOrder.Save(Chapters.Book,RadioSave);
    const auto ApronSave=ApronOrder.Save(Chapters.Book,HangarSave);
    const auto PierSave=PierOrder.Save(Chapters.Book,BackwaterOrder.Save(Chapters.Book,ApronSave));
    const auto DeskSave=SilenceOrder.Save(Chapters.Book,PierSave);
    const auto HutSave=HaltOrder.Save(Chapters.Book,SpoolOrder.Save(Chapters.Book,LotOrder.Save(Chapters.Book,DeskSave)));
    const auto CafeSave=GiftOrder.Save(Chapters.Book,LineOrder.Save(Chapters.Book,ReelOrder.Save(Chapters.Book,HutSave)));
    const auto PierOffice=PriceOrder.Save(Chapters.Book,WharfOrder.Save(Chapters.Book,CafeSave));
    const auto RoofTop=RoofOrder.Save(Chapters.Book,GraceOrder.Save(Chapters.Book,PierOffice));
    const auto Stadium=RoccoOrder.Save(Chapters.Book,RoofTop);
    const auto RiverFlight=RotorOrder.Save(Chapters.Book,Stadium);
    const auto Shore=LandingOrder.Save(Chapters.Book,RiverFlight);
    const auto Square=PardonOrder.Save(Chapters.Book,Shore);
    const auto State=DeskOrder.Save(Chapters.Book,Square);
    // Нельзя заменять рабочий журнал данными, которые отвергнет ReadChapters.
    if (!ChapterFileSizeValid(int64(State.size())))
    {
        ChapterWarning=TEXT("Журнал не помещается в файл. Предыдущая запись сохранена.");
        return;
    }
    if (!WriteChapterJournal(State,ChapterDisk))
    {
        ChapterWarning=TEXT("Не удалось записать журнал. Дальше без записи.");
        return;
    }
    ChapterDisk=State;
}

bool APosadkaMode::ChapterRole() const
{
    if (Chapters.Book.Finished()) return true;
    const char Role=PosadkaChapters::Cards[Chapters.Book.Page].Role;
    return Role=='B' || Role==(Story.Lead==PosadkaStory::Hero::Tsarev ? 'T':'U');
}

double APosadkaMode::ChapterDistance() const
{
    if (Chapters.Book.Page==15) return River.BusM;
    const auto* Point=ChapterPoint();
    if (!Point || !IsValid(Car)) return -1.;
    const auto* Target=StoryPoints.Find(UTF8_TO_TCHAR(Point));
    if (!Target) return -1.;
    const auto P=Car->GetActorLocation();
    return .01*FVector2D::Distance(FVector2D(P.X,P.Y),*Target);
}

bool APosadkaMode::TickChapters(float Dt)
{
    const int Page=Chapters.Book.Page;
    // Дать автоматическому стыку те же 80 мс, что и звуковой очереди.
    // Отмена, выход и повтор по-прежнему обрабатываются в этом кадре.
    // В №87 TickRocco отдельно ведёт движение и время очереди речи.
    if (Page!=87 && Motel.Active() && Page==Motel.Number && ((Page>=49 && Page<=63) || (Page>=74 && Page<=80) || Page==82 || Page==83 || Page==84 || (Page>=85 && Page<=91)))
        Dt=VoiceTail.Step(Motel.T,Dt);
    if (Page==93 && Chapters.Open && Driver->WasInputKeyJustPressed(EKeys::Tab) &&
        (Driver->WasInputKeyJustPressed(EKeys::M) || Driver->WasInputKeyJustPressed(EKeys::G))) return true;
    if ((Motel.Summit.Active() || (Page==93 && !Chapters.Open)) && TickSummit(Dt)) return true;
    if ((Motel.Clash.Active() || (Page==92 && !Chapters.Open)) && TickClash(Dt)) return true;
    if (Motel.Desk.Active() || (Page==91 && !Chapters.Open))
    {
        if (TickDesk(Dt)) return true;
        if (DeskOrder.Active()) return false;
    }
    if (Motel.Pardon.Active() || (Page==90 && !Chapters.Open))
    {
        if (TickPardon(Dt)) return true;
        if (PardonOrder.Active()) return false;
    }
    if (Motel.Landing.Active() || (Page==89 && !Chapters.Open))
    {
        if (TickLanding(Dt)) return true;
        if (LandingOrder.Active()) return false;
    }
    if (Motel.Rotor.Active() || (Page==88 && !Chapters.Open))
    {
        if (TickRotor(Dt)) return true;
        if (RotorOrder.Active()) return false;
    }
    if (Motel.Rocco.Active() || (Page==87 && !Chapters.Open))
    {
        if (TickRocco(Dt)) return true;
        if (RoccoOrder.Active()) return false;
    }
    if (Motel.Roof.Active() || (Page==86 && !Chapters.Open))
    {
        if (TickRoof(Dt)) return true;
        if (RoofOrder.Active()) return false;
    }
    if (Motel.Grace.Active() || (Page==85 && !Chapters.Open))
    {
        if (TickGrace(Dt)) return true;
        if (GraceOrder.Active()) return false;
    }
    if (Motel.Price.Active() || (Page==84 && !Chapters.Open))
    {
        if (TickPrice(Dt)) return true;
        if (PriceOrder.Active()) return false;
    }
    if (Motel.Wharf.Active() || (Page==83 && !Chapters.Open))
    {
        if (TickWharf(Dt)) return true;
        if (WharfOrder.Active()) return false;
    }
    if (Motel.Gift.Active() || (Page==82 && !Chapters.Open))
    {
        if (TickGift(Dt)) return true;
        if (GiftOrder.Active()) return false;
    }
    if (Page==81 && !Chapters.Open)
    {
        if (TickLine(Dt)) return true;
        if (LineOrder.Active()) return false;
    }
    if (Motel.Reel.Active() || (Page==80 && !Chapters.Open))
    {
        if (TickReel(Dt)) return true;
        if (ReelOrder.Active()) return false;
    }
    if (Motel.Halt.Active() || (Page==79 && !Chapters.Open))
    {
        if (TickHalt(Dt)) return true;
        if (HaltOrder.Active()) return false;
    }
    if (Motel.Spool.Active() || (Page==78 && !Chapters.Open))
    {
        if (TickSpool(Dt)) return true;
        if (SpoolOrder.Active()) return false;
    }
    if (Motel.Lot.Active() || (Page==77 && !Chapters.Open))
    {
        if (TickLot(Dt)) return true;
        if (LotOrder.Active()) return false;
    }
    if (Motel.Silence.Active() || (Page==76 && !Chapters.Open))
    {
        if (TickSilence(Dt)) return true;
        if (SilenceOrder.Active()) return false;
    }
    if (Motel.Pier.Active() || (Page==75 && !Chapters.Open))
    {
        if (TickPier(Dt)) return true;
        if (PierOrder.Active()) return false;
    }
    if (Motel.Backwater.Active() || (Page==74 && !Chapters.Open))
    {
        if (TickBackwater(Dt)) return true;
        if (BackwaterOrder.Active()) return false;
    }
    if (Motel.Apron.Active() || (Page==73 && !Chapters.Open))
    {
        if (TickApron(Dt)) return true;
        if (ApronOrder.Active()) return false;
    }
    if (Motel.Cargo.Active() || (Page==72 && !Chapters.Open))
    {
        if (TickCargo(Dt)) return true;
        if (CargoOrder.Active()) return false;
    }
    if (Motel.Relay.Active() || (Page==71 && !Chapters.Open))
    {
        if (TickRelay(Dt)) return true;
        if (RelayOrder.Active()) return false;
    }
    if (Motel.Midnight.Active() || (Page==70 && !Chapters.Open))
    {
        if (TickMidnight(Dt)) return true;
        if (MidnightOrder.Active()) return false;
    }
    if (Motel.Airlift.Active() || (Page==69 && !Chapters.Open))
    {
        const bool WasInCar=Motel.Airlift.Road();
        if (TickAirlift(Dt))
        {
            // Обработанный кадр пропускает Stream и UpdateTraffic (включая ДПС).
            // Во время разговора в машине оставляем обычный дорожный тик.
            if (WasInCar || Motel.Airlift.Road())
            {
                // Одиночные R, F, M и прочие дорожные действия уже вышли из TickAirlift
                // через false. Здесь поглощаем конфликт до общего сброса и выхода из авто.
                const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
                return Key(EKeys::Tab) || Key(EKeys::R) || Key(EKeys::F) || Key(EKeys::G) ||
                    Key(EKeys::M) || Key(EKeys::F6) || Key(EKeys::PageDown);
            }
            return true;
        }
        if (AirliftOrder.Active()) return false;
    }
    if (Motel.Left.Active() || (Page==68 && !Chapters.Open))
    {
        if (TickLeft(Dt)) return true;
        if (LeftOrder.Active()) return false;
    }
    if (Motel.Meet.Active() || (Page==67 && !Chapters.Open))
    {
        if (TickMeet(Dt)) return true;
        if (MeetOrder.Active()) return false;
    }
    if (Motel.Score.Active() || (Page==66 && !Chapters.Open))
    {
        if (TickScore(Dt)) return true;
        if (ScoreOrder.Active()) return false;
    }
    if (Motel.Heir.Active() || (Page==65 && !Chapters.Open))
    {
        if (TickHeir(Dt)) return true;
        if (HeirOrder.Active()) return false;
    }
    if (Motel.Cinema.Active() || (Page==64 && !Chapters.Open))
    {
        if (TickCinema(Dt)) return true;
        if (CinemaOrder.Active()) return false;
    }
    if (Motel.Solo.Active() || (Page==63 && !Chapters.Open))
    {
        if (TickSolo(Dt)) return true;
        if (SoloOrder.Active()) return false;
    }
    if (Motel.Tour.Active() || (Page==62 && !Chapters.Open))
    {
        if (TickTour(Dt)) return true;
        if (TourOrder.Active()) return false;
    }
    if (Page==61 && !Chapters.Open)
    {
        if (TickCylinder(Dt)) return true;
        if (CylinderOwn || CylinderRun.Running() || CylinderOrder.Active() || CylinderRun.Desk) return false;
    }
    if (Motel.Suite.Active() || (Page==60 && !Chapters.Open))
    {
        if (TickSuite(Dt)) return true;
        if (SuiteOrder.Active()) return false;
    }
    if (Motel.Pool.Active() || (Page==59 && !Chapters.Open))
    {
        if (TickFund(Dt)) return true;
        if (FundOrder.Active()) return false;
    }
    if (Page==58 && !Chapters.Open)
    {
        if (TickEscape(Dt)) return true;
        if (EscapeOrder.Active()) return false;
    }
    if (Motel.Eight.Active() || (Page==57 && !Chapters.Open))
    {
        if (TickEight(Dt)) return true;
        if (EightOrder.Active()) return false;
    }
    if (Motel.Brace.Active() || (Page==56 && !Chapters.Open))
    {
        if (TickBrace(Dt)) return true;
        if (BraceOrder.Active()) return false;
    }
    if (Motel.Courtesy.Active() || (Page==55 && !Chapters.Open))
    {
        if (TickCourtesy(Dt)) return true;
        if (CourtesyOrder.Active()) return false;
    }
    if (Motel.BusStop.Active() || (Page==54 && !Chapters.Open))
    {
        if (TickBusStop(Dt)) return true;
        if (BusStopOrder.Active()) return false;
    }
    if (Page==53 && !Chapters.Open)
    {
        if (TickBankYard(Dt)) return true;
        if (YardOrder.Active()) return false;
    }
    if (Motel.Fund.Active() || (Page==52 && !Chapters.Open))
    {
        if (TickAdvance(Dt)) return true;
        if (AdvanceOrder.Active()) return false;
    }
    if (Motel.Studio.Active() || (Page==51 && !Chapters.Open))
    {
        if (TickStudio(Dt)) return true;
        if (StudioOrder.Active()) return false;
    }
    if (Motel.Window.Active() || (Page==50 && !Chapters.Open))
    {
        if (TickWindow(Dt)) return true;
        if (WindowOrder.Active()) return false;
    }
    if (Motel.Contract.Active() || (Page==49 && !Chapters.Open))
    {
        if (TickContract(Dt)) return true;
        if (ContractOrder.Active()) return false;
    }
    if (Motel.Concert.Active() || (Page==48 && !Chapters.Open))
    {
        if (TickOpenAir(Dt)) return true;
        if (ConcertOrder.Active()) return false;
    }
    if (Page==47 && !Chapters.Open)
    {
        if (TickConvoy(Dt)) return true;
        if (ConvoyOrder.Active()) return false;
    }
    if (Siding.Active() || (Page==46 && !Chapters.Open))
    {
        if (TickSiding(Dt)) return true;
        if (SidingOrder.Active()) return false;
    }
    if (Motel.Change.Active() || (Page==45 && !Chapters.Open))
    {
        if (TickSpare(Dt)) return true;
        if (SpareOrder.Active()) return false;
    }
    if (Motel.Knock.Active() || (Page==44 && !Chapters.Open))
    {
        if (TickLatch(Dt)) return true;
        if (LatchOrder.Active()) return false;
    }
    if (Motel.Dub.Active() || (Page==43 && !Chapters.Open))
    {
        if (TickWall(Dt)) return true;
        if (WallOrder.Active()) return false;
    }
    if (Motel.Visit.Active() || (Page==42 && !Chapters.Open))
    {
        if (TickLetter(Dt)) return true;
        if (LetterOrder.Active()) return false;
    }
    if (Motel.Showcase.Active() || (Page==41 && !Chapters.Open))
    {
        if (TickDuet(Dt)) return true;
        if (DuetOrder.Active()) return false;
    }
    if (Motel.Proof.Active() || (Page==40 && !Chapters.Open))
    {
        if (TickProofDeck(Dt)) return true;
        if (ProofOrder.Active()) return false;
    }
    if (Motel.Appraisal.Active() || (Page==39 && !Chapters.Open))
    {
        if (TickAppraisal(Dt)) return true;
        if (AppraisalOrder.Active()) return false;
    }
    if (Motel.Market.Active() || (Page==38 && !Chapters.Open))
    {
        if (TickMarket(Dt)) return true;
        if (MarketOrder.Active()) return false;
    }
    if (Motel.Warm.Active() || (Page==37 && !Chapters.Open))
    {
        if (TickWarm(Dt)) return true;
        if (WarmOrder.Active()) return false;
    }
    if (Motel.Spot.Active() || (Page==36 && !Chapters.Open))
    {
        if (TickSpot(Dt)) return true;
        if (SpotOrder.Active()) return false;
    }
    if (Page==35 && !Chapters.Open)
    {
        if (TickDelivery(Dt)) return true;
        if (Delivery.Active()) return false;
    }
    if (Motel.Home.Active() || (Page==34 && !Chapters.Open))
    {
        if (TickHome(Dt)) return true;
        if (ReturnRide.Active()) return false;
    }
    if (Motel.Escape.Local() || (Page==33 && !Chapters.Open))
    {
        if (TickCheckout(Dt)) return true;
        if (Evac.Active()) return false;
    }
    if ((Familiar.Active() || (Page==32 && !Chapters.Open)) && TickFamiliar(Dt)) return true;
    if (Fair.Active() || (Page==31 && !Chapters.Open))
    {
        if (TickFair(Dt)) return true;
        if (Fair.Active()) return false;
    }
    if (Motel.Show.Active() || (Page==30 && !Chapters.Open))
    {
        if (TickDelights(Dt)) return true;
    }
    if (Motel.Steps.Active() || (Page==29 && !Chapters.Open))
    {
        if (TickSteps(Dt)) return true;
    }
    // Утюг один, пока Царёв в больнице. Из старого слота можно передать ему руль.
    // Пока раненый ещё виден на каталке, нельзя посадить его копию за руль.
    if (Motel.Trip.Active() || (Page==28 && !Chapters.Open))
    {
        if (TickDawn(Dt)) return true;
        // В дороге продолжают работать карта, педали и прохожие.
        if (Motel.Trip.Active()) return false;
    }
    if (BillRun.Active() || (Page==27 && !Chapters.Open))
    {
        if (TickBill(Dt)) return true;
    }
    if (Duty.Active() || (Page==26 && !Chapters.Open))
    {
        if (TickShift(Dt)) return true;
    }
    if (Broadcast.Active() || (Page==25 && !Chapters.Open))
    {
        if (TickBulletin(Dt)) return true;
    }
    if (Page>21 && Page<35 && WardRun.Ready && !Motel.Active() && !WestRun.Active() && Driver->WasInputKeyJustPressed(EKeys::Tab)) return true;
    if (Motel.Active() || (PosadkaStarlet::Page(Page) && !Chapters.Open))
    {
        if (TickStarlet(Dt)) return true;
    }
    if (Page==22 && !Chapters.Open)
    {
        const bool Used=TickWest(Dt);
        if (Used || Walker || !Driver->WasInputKeyJustPressed(EKeys::I)) return Used;
    }
    if (Page>=19 && Page<=21 && Driver->WasInputKeyJustPressed(EKeys::Tab)
        && !(Page==21 && WardRun.Open() && ChapterRole())
        && !(Page<=20 && AshYard.Now!=PosadkaSmoke::Step::Street && ChapterRole())) return ChapterRole();
    if (Page==21 && !Chapters.Open)
    {
        const bool Used=TickWard(Dt);
        if (Used || Walker || !Driver->WasInputKeyJustPressed(EKeys::I)) return Used;
    }
    if (PosadkaSmoke::Page(Page) && !Chapters.Open)
    {
        const bool Used=TickSmoke(Dt);
        if (Used || Walker || !Driver->WasInputKeyJustPressed(EKeys::I)) return Used;
    }
    if (Chapters.Book.Page==18 && !Chapters.Open)
    {
        const bool Used=TickBeatDrive(Dt);
        if (Used || !Driver->WasInputKeyJustPressed(EKeys::I)) return Used;
    }
    if (PosadkaRiver::Page(Chapters.Book.Page) && !Chapters.Open &&
        (Walker || River.Open() || !Driver->WasInputKeyJustPressed(EKeys::I))) return TickRiver(Dt);
    if (GarageTake.Active() || (Page==12 && !Chapters.Open && !Remix.Open() &&
        !Driver->WasInputKeyJustPressed(EKeys::I))) return TickGarageTake(Dt);
    if (!Remix.Open() && !Chapters.Open && (Chapters.Book.Page==13 || Chapters.Book.Page==14) &&
        (RowScene.Open() || !Driver->WasInputKeyJustPressed(EKeys::I))) return TickRow(Dt);
    if (!Chapters.Open && (Chapters.Book.Page==10 || Chapters.Book.Page==11) &&
        (BoxRun.Running() || bBoxMenu || !Driver->WasInputKeyJustPressed(EKeys::I)))
        return TickBoxes(Dt);
    if (!Chapters.Open && Chapters.Book.Page>=6 && Chapters.Book.Page<=8)
    {
        if (Gate.Scene.Open || Gate.Handoff || !Driver->WasInputKeyJustPressed(EKeys::I))
            return TickGate(Dt);
        Gate.Menu=PosadkaGate::Desk::Closed;
    }
    if (Chapters.Book.Page==5 && !Chapters.Open && (!Driver->WasInputKeyJustPressed(EKeys::I) || Walker))
        return TickDitch(Dt);
    if (!Chapters.Open && (Chapters.Book.Page==3 || Chapters.Book.Page==4 || Verse.Live()))
        return TickFreight(Dt);
    // Выбор у окна и поворот ключа происходят в живом городе.
    // Пропускаем ввод читки, но оставляем погоду и трафик в Tick.
    if (TickCafe(Dt)) return !bCafeMenu && !Starter.Active();
    if (TickDebt(Dt)) return Driver->WasInputKeyJustPressed(EKeys::R);
    const auto Press=[this](const FKey& Key) { return Driver->WasInputKeyJustPressed(Key); };
    // «На спор» использует ту же сцену, музыку, одежду и живой сигнал,
    // но только журнал глав хранит её результат. До конца дубля на диске
    // остаётся страница 12 — при прерывании процесса её можно переиграть.
    if (Remix.Open())
    {
        const bool Sampled=Remix.Sampled;
        const bool Interrupted=!OwnsStage() || Walker || Pursuit.Stars || Press(EKeys::F6) || Press(EKeys::PageDown) ||
            Car->TyreState().Overturned || Driver->GetPawn()!=Car;
        const bool Held=Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E);
        if (Held && (Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three) ||
            Press(EKeys::I) || Press(EKeys::Enter))) Remix.Down=true;
        const bool Playing=!Interrupted && Remix.Advance(Dt,Held,Press(EKeys::BackSpace),Press(EKeys::R));
        if (Playing && UpdateEncore()) return true;
        StopEncore();
        if (Interrupted || Playing)
        {
            Chapters.Book.Undo();
            Chapters.Close();
            return true;
        }
        // Дубль сохранили, но без звона не будет условного сигнала в главе 4.
        if (!Sampled && Chapters.Book.Extra(12)) Chapters.Book.Choice[12]=1;
        Chapters.Open=true;
        SaveChapters();
        return true;
    }
    const bool Safe=!Walker && CanPassKey() && Variant==PosadkaLineup::Torp &&
        !Press(EKeys::F) && !Press(EKeys::F6) && !Press(EKeys::G) && !Press(EKeys::M) &&
        !Press(EKeys::R) && !Press(EKeys::PageDown);
    const auto StopTape=[&]()
    {
        if (Page==91) StopPardonSound();
        else if (Page==82) StopLotSound();
        else if (Page==48) StopSpareSound();
        else StopWallSound();
        Chapters.Tape=-1.;
    };
    const bool PipeTail=Page==92 && Chapters.Open && Chapters.Book.Answered;
    // Tab остаётся у TickDuo. Нельзя одновременно подменить героя и принять решение.
    // От автобазы до признания Бати конфликт не передаёт руль и не выбирает
    // исход. Часы оклика и группировки должны идти и в спорный кадр.
    const bool MixedField=Safe && Chapters.Open && Page>=69 && Page<=84 &&
        int(Press(EKeys::Tab))+int(Press(EKeys::One))+int(Press(EKeys::Two))+int(Press(EKeys::Three))+
        int(Press(EKeys::E))+int(Press(EKeys::BackSpace))+int(Press(EKeys::Enter))+int(Press(EKeys::I))>1;
    const bool MixedTab=Safe && Press(EKeys::Tab) && Chapters.Open &&
        ((Page>=43 && Page<=51) || (Page>=89 && Page<=93)) &&
        (Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three) ||
         Press(EKeys::I) || Press(EKeys::BackSpace) || Press(EKeys::E) || Press(EKeys::Enter));
    // №92. До решения о Вите можно разыграть побег. Ни одно нажатие
    // внутри эпизода не проходит в выбор ниже, даже на последнем кадре.
    auto& Escape=Chapters.Bend;
    if (Page==92 && Chapters.Open && Safe)
    {
        const bool Hit=Press(EKeys::E);
        const bool Other=Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three) || Press(EKeys::Enter);
        const bool Back=Press(EKeys::BackSpace),Leave=Press(EKeys::I),Tab=Press(EKeys::Tab);
        if (Escape.Active())
        {
            const bool Alone=int(Hit)+int(Other)+int(Tab)+int(Back)+int(Leave)==1;
            if (Alone && (Back || Leave))
            {
                StopBendSound();Escape={};
                if (Leave) Chapters.Close();
                return true;
            }
            if (Escape.Now==PosadkaBend::Phase::Pass && Alone && Tab)
            {
                TickDuo();
                Escape.PassTo(Story.Lead==PosadkaStory::Hero::Utyug);
            }
            const int Cue=Escape.Advance(Dt,Alone && Hit);
            if (Cue) BendSound(Cue);
            if (!Escape.Active()) StopBendSound();
            return true;
        }
        if (Hit && !Other && !Tab && !Back && !Leave)
        {
            const auto& R=Chapters.Book;
            StopSpoolSound();
            Escape.Begin(Story.Lead==PosadkaStory::Hero::Utyug,R.Extra(86),R.Extra(91),R.Answered,R.Extra(29));
            BendSound(1);
            return true;
        }
    }
    else if (Escape.Active()) {StopBendSound();Escape={};}
    if (Safe && Press(EKeys::Tab) && !MixedTab && !MixedField)
    {
        if (Page==30 && Chapters.Open) StopStepsSound();
        if (Chapters.Tape>=0.) StopTape();
        if (PipeTail || Chapters.Reply.Active()) {StopSpoolSound();Chapters.Reply={};}
        Chapters.Elapsed=-1.;
        Chapters.Ring={};
        return false;
    }
    const bool MixedEarly=Page>=0 && Page<=51 && Chapters.Open &&
        int(Press(EKeys::One))+int(Press(EKeys::Two))+int(Press(EKeys::Three))+
        int(Press(EKeys::Enter))+int(Press(EKeys::E))>1;
    const bool MixedBoat=Page==75 && int(Press(EKeys::One))+int(Press(EKeys::Two))+int(Press(EKeys::Three))>1;
    const int Pick=MixedEarly ? 0:MixedBoat ? -1:Press(EKeys::One) ? 1:Press(EKeys::Two) ? 2:Press(EKeys::Three) ? 3:0;
    const double D=ChapterDistance();
    const int Before=Chapters.Book.Page;
    if (Before==7 && Gate.Missed && Pick==3 && Chapters.Open && Safe &&
        !Press(EKeys::I) && !Press(EKeys::BackSpace)) return true;
    if (Before==5 && Ditch.Called && Pick && Pick!=3 && Chapters.Open && Safe &&
        !Press(EKeys::I) && !Press(EKeys::BackSpace)) return true;
    if (Before==15 && Chapters.Open && Safe && Pick==3 && !Press(EKeys::I) && !Press(EKeys::BackSpace))
    {
        if (!(River.Ready && River.Stopped && D>=0. && D<=45. && Chapters.Book.Extra(11))) return true;
        Chapters.Close();
        return TickRiver(Dt);
    }
    if ((Before==13 || Before==14) && Chapters.Open && Safe && Pick==3 && Chapters.Book.OptionsNow().Count()==3 &&
        D>=0. && D<=45. && ChapterRole() && !Press(EKeys::I) && !Press(EKeys::BackSpace))
    {
        Chapters.Close();
        RowScene.Now=PosadkaRow::Part::Menu;
        return TickRow(Dt);
    }
    // Аппаратуру дают только после пробы. В читке 3 открывает тот же сет.
    if (Before==11 && Chapters.Open && Safe && Pick==3 && Chapters.Book.OptionsNow().Count()==3 &&
        D>=0. && D<=45. && ChapterRole() && !Press(EKeys::I) && !Press(EKeys::BackSpace))
    {
        Chapters.Close();
        bBoxMenu=true;
        return TickBoxes(Dt);
    }
    // Третий ответ — живая запись. Кнопка читки сама по себе не даёт демку.
    if (Before==4 && Chapters.Open && Safe && Pick==3 && !Chapters.Book.DemoDamaged &&
        D>=0. && D<=45. && ChapterRole() && !Press(EKeys::I) && !Press(EKeys::BackSpace))
    {
        Chapters.Close();
        Verse.Now=PosadkaVerse::Recording::State::Choose;
        return true;
    }
    const bool WasCabaret=Before==30 && Chapters.Open;
    // Сравнение у Ромы и ответ в прокуратуре не должны принимать две команды за кадр.
    // При спорном вводе часы уже запущенной записи продолжают идти.
    const bool HallTape=Before==82 && Chapters.Book.LotTape;
    const bool AtWall=Before==91 && Chapters.Open && Chapters.Book.CanReply();
    // До последнего решения включительно не принимаем несколько команд за один кадр.
    const bool MixedHall=MixedField || MixedTab || (((Before>=49 && Before<=51) || (Before>=85 && Before<=93)) &&
        Chapters.Open && Safe &&
        int(Press(EKeys::One))+int(Press(EKeys::Two))+int(Press(EKeys::Three))+
        int(Press(EKeys::E))+int(Press(EKeys::BackSpace))+int(Press(EKeys::Enter))+int(Press(EKeys::I))>1);
    auto& Reply=Chapters.Reply;
    const bool Matched=AtWall && Reply.Matched();
    const bool Changed=MixedField ? Chapters.Step(Dt,Safe,false,false,false,false,0,D>=0. && D<=45.,ChapterRole()):
        !MixedHall && Chapters.Step(Dt,Safe,Press(EKeys::I),Press(EKeys::BackSpace),!MixedEarly && Press(EKeys::Enter),
        !MixedEarly && Press(EKeys::E),Before==67 && Pick==2 ? 0:Pick,D>=0. && D<=45.,ChapterRole());
    if (AtWall && Chapters.Open && !Changed && ChapterRole() && Chapters.Tape<0.)
    {
        const int Cue=Reply.Step(Dt,!MixedHall && Press(EKeys::E));
        if (Cue) SpoolKnockSound(Cue);
    }
    else if (Reply.Active())
    {
        if (Matched && Changed && Chapters.Book.Page==92 && Chapters.Book.First(91))
            Chapters.Book.Answered=true;
        else StopSpoolSound();
        Reply={};
    }
    // Дать последнему удару и отражению затихнуть на следующей странице.
    if (PipeTail && (Changed || !Chapters.Open)) StopSpoolSound();
    if (WasCabaret && (Changed || !Chapters.Open)) StopStepsSound();
    // В №44 и №46 воспроизводится копия из №43. В №48 у Утюга отдельный дубль со двора.
    // При передаче руля или смене страницы звук не должен переходить в новую сцену.
    const bool CoinPage=Before==48 && Chapters.Book.CoinTake;
    const bool Copy=Before==91 && Chapters.Book.HasLawyerCall();
    const bool TapePage=(Before==44 || Before==46 || CoinPage || HallTape || Copy) &&
        !Changed && Chapters.Open && ChapterRole();
    const bool Listening=Chapters.Tape>=0.;
    if (Chapters.Tape>=0.)
    {
        if (std::isfinite(Dt) && Dt>0.f) Chapters.Tape+=Dt;
        if (!TapePage || Chapters.Tape+1.e-6>=(Copy ? PosadkaPardon::OfferLength:4.)) StopTape();
    }
    // Enter не отнимает E у стука. Во время ритма не перебиваем реплику
    // Царёва и не стираем уже принятый ответ. Выйти или выбрать можно всегда.
    if (Copy && TapePage && !MixedHall && !Reply.Active() && Press(EKeys::Enter) && !Press(EKeys::I))
    {
        if (Listening) StopTape();
        else {Chapters.Tape=0.;OfferPlayback();}
    }
    if (!Copy && !MixedHall && !MixedEarly && TapePage && Press(EKeys::E) && !Press(EKeys::I) && !Pick && !Press(EKeys::BackSpace))
    {
        Chapters.Tape=0.;
        if (HallTape) LotCompareSound();
        else if (CoinPage) SpareSound(PosadkaSpare::Event::Listen,false);
        else WallSound(Chapters.Book.ShortCut ? PosadkaWall::Event::Edit:PosadkaWall::Event::Full);
    }
    if (!Changed && Before==30 && Chapters.Open && ChapterRole() && (Press(EKeys::I) || Press(EKeys::E)))
    {
        // Слышен монтаж, который друг действительно оставил на балконе.
        using Clip=PosadkaSteps::Foley::Event;
        StepsSound(Chapters.Book.Extra(29) ? Clip::Duet:Chapters.Book.First(29) ? Clip::Voice:Clip::Clean,
            Chapters.Book.StepsLate);
    }
    // A failed setup leaves the decision unmade. In the reader the player
    // can then choose a text-only 1/2, or explicitly retry the live bell.
    const bool TextOnly=GarageTake.NoStage && !Chapters.Book.Extra(12);
    if (Changed) GarageTake.NoStage=false;
    if (Changed && Before==12 && Chapters.Book.Page==13 && !TextOnly)
    {
        const auto Mix=Chapters.Book.Choice[12]==2 ? PosadkaStory::Job::Broken:PosadkaStory::Job::Kept;
        LoadStoryMaster();
        Remix.Start(Story.Lead,Mix,Driver->IsInputKeyDown(EKeys::E),Chapters.Book.Extra(12));
        if (StartEncore())
        {
            Chapters.Close();
            return true;
        }
        StopEncore();
        Chapters.Book.Undo();
        GarageTake.NoStage=true;
        return true;
    }
    if (Changed)
    {
        if (Before==92 || Chapters.Book.Page==92) Escape={};
        if (Before==81 || Chapters.Book.Page==81) {LineOrder={};LineRun={};StopLineSound();}
        if (Before==91 || Chapters.Book.Page==91) {DeskOrder={};bDeskMissing=false;StopDeskSound();}
        if (Before==90 || Chapters.Book.Page==90) {PardonOrder={};bPardonMissing=false;StopPardonSound();}
        if (Before==89 || Chapters.Book.Page==89) {LandingOrder={};bLandingMissing=false;StopLandingSound();}
        if (Before==88 || Chapters.Book.Page==88) {RotorOrder={};bRotorMissing=false;StopRotorSound();}
        if (Before==87 || Chapters.Book.Page==87) {RoccoOrder={};bRoccoMissing=false;StopRoccoSound();}
        if (Before==86 || Chapters.Book.Page==86) {RoofOrder={};bRoofMissing=false;StopRoofSound();}
        if (Before==85 || Chapters.Book.Page==85) {GraceOrder={};bGraceMissing=false;StopGraceSound();}
        if (Before==84 || Chapters.Book.Page==84) {PriceOrder={};bPriceMissing=false;StopPriceSound();}
        if (Before==83 || Chapters.Book.Page==83) {WharfOrder={};bWharfMissing=false;StopWharfSound();}
        if (Before==82 || Chapters.Book.Page==82) {GiftOrder={};bGiftMissing=false;StopGiftSound();}
        if (Before==80 || Chapters.Book.Page==80) {ReelOrder={};bReelMissing=false;StopReelSound();}
        if (Before==79 || Chapters.Book.Page==79) {HaltOrder={};bHaltMissing=false;StopHaltSound();}
        if (Before==78 || Chapters.Book.Page==78) {SpoolOrder={};bSpoolMissing=false;StopSpoolSound();}
        if (Before==77 || Chapters.Book.Page==77) {LotOrder={};bLotMissing=false;StopLotSound();}
        if (Before==76 || Chapters.Book.Page==76) {SilenceOrder={};bSilenceMissing=false;StopSilenceSound();}
        if (Before==75 || Chapters.Book.Page==75) {PierOrder={};bPierMissing=false;StopPierSound();}
        if (Before==74 || Chapters.Book.Page==74) {BackwaterOrder={};bBackwaterMissing=false;StopBackwaterSound();}
        if (Before==73 || Chapters.Book.Page==73) {ApronOrder={};bApronMissing=false;StopApronSound();}
        if (Before==72 || Chapters.Book.Page==72) {CargoOrder={};bCargoMissing=false;StopCargoSound();}
        if (Before==71 || Chapters.Book.Page==71) {RelayOrder={};bRelayMissing=false;StopRelaySound();}
        if (Before==70 || Chapters.Book.Page==70) {MidnightOrder={};bMidnightMissing=false;StopMidnightSound();}
        if (Before==69 || Chapters.Book.Page==69) {AirliftOrder={};bAirliftMissing=false;StopAirliftSound();}
        if (Before==68 || Chapters.Book.Page==68) {LeftOrder={};bLeftMissing=false;StopLeftSound();}
        if (Before==67 || Chapters.Book.Page==67) {MeetOrder={};bMeetMissing=false;StopMeetSound();}
        if (Before==66 || Chapters.Book.Page==66) {ScoreOrder={};bScoreMissing=false;StopScoreSound();}
        if (Before==65 || Chapters.Book.Page==65) {HeirOrder={};HeirBump={};bHeirMissing=false;StopHeirSound();}
        if (Before==64 || Chapters.Book.Page==64) {CinemaOrder={};bCinemaMissing=false;StopCinemaSound();}
        if (Before==63 || Chapters.Book.Page==63) {SoloOrder={};bSoloMissing=false;StopSoloSound();}
        if (Before==62 || Chapters.Book.Page==62) {TourOrder={};bTourMissing=false;StopTourSound();}
        if (Before==61 || Chapters.Book.Page==61) {CylinderOrder={};CylinderRun={};StopCylinderSound();}
        if (Before==60 || Chapters.Book.Page==60) {SuiteOrder={};bSuiteMissing=false;StopSuiteSound();}
        if (Before==59 || Chapters.Book.Page==59) {FundOrder={};FundSignal={};bFundMissing=false;StopFundSound();}
        if (Before==58 || Chapters.Book.Page==58) {EscapeOrder={};EscapeRun={};StopEscapeSound();}
        if (Before==57 || Chapters.Book.Page==57) {EightOrder={};bEightMissing=false;StopEightSound();}
        if (Before==56 || Chapters.Book.Page==56) {BraceOrder={};bBraceMissing=false;StopBraceSound();}
        if (Before==55 || Chapters.Book.Page==55) {CourtesyOrder={};bCourtesyMissing=false;StopCourtesySound();}
        if (Before==54 || Chapters.Book.Page==54) {BusStopOrder={};bBusStopMissing=false;StopBusStopSound();}
        if (Before==53 || Chapters.Book.Page==53) {YardOrder={};BankYard={};StopBankYardSound();ClearBankYard();}
        if (Before==52 || Chapters.Book.Page==52) {AdvanceOrder={};bAdvanceMissing=false;StopAdvanceSound();}
        if (Before==51 || Chapters.Book.Page==51) {StudioOrder={};bStudioMissing=false;StopStudioSound();}
        if (Before==50 || Chapters.Book.Page==50) {WindowOrder={};bWindowMissing=false;StopWindowSound();}
        if (Before==49 || Chapters.Book.Page==49) {ContractOrder={};bContractMissing=false;StopContractSound();}
        if (Before==48 || Chapters.Book.Page==48) {ConcertOrder={};bConcertMissing=false;StopOpenAirSound();}
        if (Before==47 || Chapters.Book.Page==47) {ConvoyOrder={};Convoy={};ClearConvoy();StopConvoySound();}
        if (Before==46 || Chapters.Book.Page==46) {SidingOrder={};StopSidingSound();}
        if (Before==45 || Chapters.Book.Page==45) {SpareOrder={};bSpareMissing=false;StopSpareSound();}
        if (Before==44 || Chapters.Book.Page==44) {LatchOrder={};bLatchMissing=false;StopLatchSound();}
        if (Before==43 || Chapters.Book.Page==43) {WallOrder={};bWallMissing=false;StopWallSound();}
        if (Before==42 || Chapters.Book.Page==42) {LetterOrder={};bLetterMissing=false;StopLetterSound();}
        if (Before==41 || Chapters.Book.Page==41) {DuetOrder={};bDuetMissing=false;StopDuetSound();}
        if (Before==40 || Chapters.Book.Page==40) {ProofOrder={};bProofMissing=false;StopProofSound();}
        if (Before==39 || Chapters.Book.Page==39) {AppraisalOrder={};bAppraisalMissing=false;StopAppraisalSound();}
        if (Before==38 || Chapters.Book.Page==38) {MarketOrder={};bMarketMissing=false;StopMarketSound();}
        if (Before==37 || Chapters.Book.Page==37) {WarmOrder={};bWarmMissing=false;StopWarmSound();}
        if (Before==36 || Chapters.Book.Page==36) {SpotOrder={};bSpotMissing=false;StopSpotSound();}
        if (Before==35 || Chapters.Book.Page==35) {Delivery={};StopDeliverySound();}
        if (Before==22) {WestNote={};WestRun={};}
        if (Before==21) WardRun={};
        if (PosadkaSmoke::Page(Before)) AshYard={};
        if (Before==18) BeatRide={};
        if (PosadkaRiver::Page(Before)) River.Start(PosadkaRiver::Beat::Street);
        if (Before>=6 && Before<=8) Gate={};
        if (Before==5) Ditch={};
        if (Before==4 || Before==3) Freight={};
        if (Chapters.Book.Page==Before+1)
        {
            if ((Before==0 && Chapters.Book.Extra(0)) || (Before==91 && Chapters.Book.First(91) && !Chapters.Book.Answered))
                ChapterReply(false);
            if (Before==68 && Pick!=2) ChapterReply(Chapters.Book.Extra(68));
        }
        SaveChapters();
    }
    return MixedField || (Chapters.Open && (MixedTab || Changed || Press(EKeys::I) || Press(EKeys::Enter) || Pick || Press(EKeys::E)));
}
