#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaFirstCamera.h"
#include "PosadkaStudioProps.h"
#include "PosadkaApronStage.h"
#include "PosadkaLotStage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "GameFramework/PlayerController.h"

// Loading check for a second, isolated launch of the packaged campaign.
// The car stays at its actual spawn. We rehearse the counter set directly,
// not a drive to the cafe. TickCafe's completion code also handles this take.
bool APosadkaMode::TickChapterProbe()
{
    if (LotProbeFrame>=0) return TickLotProbe();
    if (ApronProbeFrame>=0) return TickApronProbe();
    if (SuiteProbeFrame>=0) return TickSuiteProbe();
    if (CourtesyProbeFrame>=0) return TickCourtesyProbe();
    if (AdvanceProbeFrame>=0) return TickAdvanceProbe();
    if (StudioProbeFrame>=0) return TickStudioProbe();
    if (ChapterProbeCuts==63 && !Cafe.Open && Chapters.Book.Page==1) return TickEncoreProbe();
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Cafe.Open) StopCafe();
        Error=Message;
        return true;
    };
    if (!bChapters || !bFreeDuo || bStory || !bStoryRehearsal || Variant!=PosadkaLineup::Torp ||
        !ChapterWarning.IsEmpty() || !ChapterDisk.empty() || Chapters.Book.Page!=0 ||
        Chapters.Open || Walker || Driver->GetPawn()!=Car)
        return Fail(TEXT("Неверное начальное состояние кампании"));
    if (!IsValid(Car->Pilot)) return Fail(TEXT("Нет компонента водителя"));
    if (!Cafe.Open)
    {
        // The first game tick may precede the pilot's BeginPlay and contact
        // with the road. Let the normal vehicle tick establish both.
        if (bLeadPending) RestoreLead();
        if (bLeadPending || !CanPassKey())
        {
            if (++ChapterProbeWait<300) return false;
            return Fail(TEXT("Читырка не готова к передаче руля на старте"));
        }
        if (Story.Lead!=PosadkaStory::Hero::Tsarev || !Car->Pilot->HasRole(false) ||
            !Car->DriverVisible() || !(ChapterDistance()>=0.) ||
            !PassKey() || !ChapterRole() || !Car->Pilot->HasRole(true) || !Car->DriverVisible())
            return Fail(TEXT("Не удалось передать Читырку Утюгу перед прологом"));
        Cafe={true,false,false,false,1,0.,true};
        if (!StartCafe()) return Fail(TEXT("Не удалось открыть сцену у кофейни"));
    }
    if (!IsValid(FirstEye) || !IsValid(FirstFriend) || !IsValid(FirstAuthor) ||
        !FirstFriend->HasRole(true) || !FirstAuthor->HasRole(false) ||
        FirstAuthor->IsVisible()!=Cafe.Author() || FirstFriend->IsVisible()==Cafe.Author() ||
        Driver->GetViewTarget()!=FirstEye || Car->IsActorTickEnabled() || FirstCut<0 || FirstCut>5)
        return Fail(TEXT("Потеря камеры или роли в прологе"));
    if (!FirstFriend->HasTakeOutfit(PosadkaFirst::Costume(true)) ||
        !FirstAuthor->HasTakeOutfit(PosadkaFirst::Costume(false)))
        return Fail(TEXT("В прологе не загрузился сценический комплект Утюга или Царёва"));
    ChapterProbeCuts|=1<<FirstCut;
    AdvanceCafe(1.f/60.f,Cafe.Window());
    if (Cafe.Open) return false;
    if (ChapterProbeCuts!=63 || CafeHandoff || Chapters.Book.Page!=1 || !Chapters.Book.First(0) ||
        !ChapterRole() || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(false) ||
        !Car->DriverVisible() || !ChapterWarning.IsEmpty() ||
        !ChapterDisk.empty() || FirstRoom || FirstEye || Driver->GetViewTarget()!=Car ||
        !Car->IsActorTickEnabled() || !(ChapterDistance()>=0.))
        return Fail(TEXT("Не подтверждён переход от кофейни к первому делу Царёва"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_START_OK cuts=6 page=1"));
    return false;
}

// Rehearse the actual garage set after the prologue releases its camera.
// No chapter fast-forward, vehicle relocation, input injection or save writes.
// The package check launches with -nosound. This verifies staging, not playback.
bool APosadkaMode::TickEncoreProbe()
{
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Remix.Open()) StopEncore();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || !Chapters.Book.First(0) ||
        Story.Lead!=PosadkaStory::Hero::Tsarev || Driver->GetPawn()!=Car || Walker ||
        !IsValid(Car->Pilot) || !Car->Pilot->HasRole(false))
        return Fail(TEXT("После пролога потеряны водитель или состояние глав"));
    if (!Remix.Open())
    {
        if (EncoreProbeCuts || FirstRoom || FirstEye || !Car->IsActorTickEnabled() || Driver->GetViewTarget()!=Car)
            return Fail(TEXT("Камера не вернулась к Читырке перед записью"));
        LoadStoryMaster();
        Remix.Start(Story.Lead,PosadkaStory::Job::Kept,false);
        if (!StartEncore()) return Fail(TEXT("Не удалось открыть бокс для записи"));
    }
    if (!OwnsStage() || Car->IsActorTickEnabled() || !FirstFriend->HasRole(true) || !FirstAuthor->HasRole(false) ||
        !FirstFriend->HasTakeOutfit(PosadkaFirst::Costume(true)) || !FirstAuthor->HasTakeOutfit(PosadkaFirst::Costume(false)) ||
        !FirstFriend->IsVisible() || !FirstAuthor->IsVisible() ||
        FirstCut<0 || FirstCut>6 || (EncoreProbeCuts!=(1<<FirstCut)-1 && EncoreProbeCuts!=(2<<FirstCut)-1))
        return Fail(TEXT("Потеря плана, актёра или костюма в боксе"));
    EncoreProbeCuts|=1<<FirstCut;
    const bool CapturedBell=Remix.Sampled;
    if (Remix.Advance(1./60.,Remix.Window(),false,false))
    {
        if (!UpdateEncore()) return Fail(TEXT("Обрыв записи в гараже"));
        return false;
    }
    StopEncore();
    if (EncoreProbeCuts!=127 || !CapturedBell || FirstRoom || FirstEye || Driver->GetViewTarget()!=Car ||
        !Car->IsActorTickEnabled() || !Car->DriverVisible() || !ChapterDisk.empty() || Chapters.Book.Page!=1)
        return Fail(TEXT("Не подтверждены звон или возврат к Царёву после записи"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_ENCORE_OK cuts=7 bell=1 page=1"));
    StudioProbeFrame=0;
    return false;
}

// Isolated #51 rehearsal on the actual set, still on page one. Never routes
// through TickStudio, so no writes to StudioOrder or the player's profile.
bool APosadkaMode::TickStudioProbe()
{
    namespace X=PosadkaStudio;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==51 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || StudioOrder.Active() || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        Driver->GetPawn()!=Car || Walker || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Изменилось состояние кампании при проверке радиорубки"));
    auto& V=Motel.Studio;
    if (!StudioProbeFrame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled())
            return Fail(TEXT("Камера не вернулась к Читырке перед радиорубкой"));
        Motel={};Motel.Number=51;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Heard=1;V.Cut(X::Phase::Desk);
        if (!StartStarlet()) return Fail(TEXT("Не загрузилась радиорубка ДК"));
    }
    if (Motel.Number!=51 || V.Now!=X::Phase::Desk || V.Heard!=1 || !StudioSetReady())
        return Fail(TEXT("Потеря плана, актёра или наушников в радиорубке"));
    // Press E at the highest point. The second track may only start on landing.
    V.Advance(1./60.,0,StudioProbeFrame==78,StudioProbeFrame==0);
    Motel.Clock=V.Clock;Motel.T=V.T;
    ++StudioProbeFrame;
    if (!UpdateStarlet() || !StudioSetReady() || !V.Friend)
        return Fail(TEXT("Не обновилась передача наушников Утюгу"));
    if (StudioProbeFrame==78 && (X::Handoff::Grip(V,false)!=1.f || X::Handoff::Grip(V,true)!=1.f ||
        X::Place(V,X::Phones).Z<134.99))
        return Fail(TEXT("Нет совместного захвата наушников"));
    if (StudioProbeFrame<156)
    {
        if (!V.Passing() || V.Now!=X::Phase::Desk || (StudioProbeFrame>78 && V.NextChannel!=X::Phase::Listen))
            return Fail(TEXT("Канал включился до конца передачи или потеряна команда"));
        return false;
    }
    if (V.Now!=X::Phase::Listen || V.Passing() || V.T!=0. || V.Heard!=1)
        return Fail(TEXT("Канал Утюга не включился на пульте"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled() || !Car->DriverVisible() ||
        !ChapterDisk.empty() || StudioOrder.Active() || Chapters.Book.Page!=1)
        return Fail(TEXT("Не подтверждён возврат из радиорубки"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_STUDIO_OK frames=156 grip=2 page=1"));
    AdvanceProbeFrame=0;
    return false;
}

// Сцена залога, без записи выбора в профиль. Запускается только по -PosadkaSmoke.
bool APosadkaMode::TickAdvanceProbe()
{
    using P=PosadkaAdvance::Phase;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==52 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || AdvanceOrder.Active() || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        Driver->GetPawn()!=Car || Walker || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Изменилось состояние кампании у верстака"));
    auto& V=Motel.Fund;
    if (!AdvanceProbeFrame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled())
            return Fail(TEXT("Перед сценой у верстака потеряно управление Читыркой"));
        Motel={};Motel.Number=52;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Seen=3;V.Pick=2;V.Cut(P::Answer);
        if (!StartStarlet()) return Fail(TEXT("Не загрузился бокс БПАН"));
    }
    if (V.Now!=P::Answer || V.Pick!=2 || V.Seen!=3 || !AdvanceSetReady())
        return Fail(TEXT("Потерян актёр или реквизит на верстаке"));
    V.Advance(1./60.,0,false);
    Motel.Clock=V.Clock;Motel.T=V.T;
    ++AdvanceProbeFrame;
    if (!UpdateStarlet() || !AdvanceSetReady())
        return Fail(TEXT("Не совпали камера, ящик или квитанция залога"));
    if (AdvanceProbeFrame<360) return false;
    if (V.Now!=P::Review || V.T!=0. || V.Pick!=2)
        return Fail(TEXT("Не закончилась сцена залога инструмента"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled() || !Car->DriverVisible() ||
        !ChapterDisk.empty() || AdvanceOrder.Active() || Chapters.Book.Page!=1)
        return Fail(TEXT("Не подтверждён возврат из бокса БПАН"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_ADVANCE_OK frames=360 slip=1 page=1"));
    CourtesyProbeFrame=0;
    return false;
}

// Изолированный дубль без переезда и записи в журнал. На улице руль
// передаётся через ту же проверку остановки и смены модели, что при игре.
bool APosadkaMode::TickCourtesyProbe()
{
    using P=PosadkaCourtesy::Phase;
    using Lead=PosadkaStory::Hero;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==55 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || CourtesyOrder.Active() || Walker ||
        Driver->GetPawn()!=Car || !IsValid(Car->Pilot))
        return Fail(TEXT("Изменилось состояние кампании у банка"));
    auto& V=Motel.Courtesy;
    if (!CourtesyProbeFrame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled() ||
            Story.Lead!=Lead::Tsarev || !Car->Pilot->HasRole(false) || !PassKey())
            return Fail(TEXT("Не удалось передать ключи Утюгу у банка"));
        Motel={};Motel.Number=55;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Pick=1;V.Cut(P::Grip);V.T=V.Open();
        V.Advance(1./60.,0,true);
        if (V.Now!=P::Help || V.Recoil!=1. || !StartStarlet())
            return Fail(TEXT("Не начался подъём сторожа"));
    }
    if (Story.Lead!=Lead::Utyug || !Car->Pilot->HasRole(true) || V.Now!=P::Help ||
        V.Pick!=1 || !CourtesySetReady())
        return Fail(TEXT("В банке потеряна рука сторожа, камера или участник сцены"));
    V.Advance(1./60.,0,false);
    Motel.Clock=V.Clock;Motel.T=V.T;
    ++CourtesyProbeFrame;
    if (!UpdateStarlet() || !CourtesySetReady())
        return Fail(TEXT("Не обновилась сцена со сторожем"));
    if (CourtesyProbeFrame<480) return false;
    if (V.Now!=P::Review || V.T!=0. || V.Pick!=1)
        return Fail(TEXT("Подъём сторожа прервался"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled() || !Car->DriverVisible() ||
        !ChapterDisk.empty() || CourtesyOrder.Active() || Chapters.Book.Page!=1 ||
        !PassKey() || Story.Lead!=Lead::Tsarev || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Не подтверждён возврат за руль после банка"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_COURTESY_OK frames=480 hand=1 page=1"));
    SuiteProbeFrame=0;
    return false;
}

// Два нажатия с интервалом 0,8 с запускают первый план с ответом Утюга.
// Первые 54 кадра заняты стуком. Звук проверяется отдельно в SuiteVoice.
bool APosadkaMode::TickSuiteProbe()
{
    using P=PosadkaSuite::Phase;
    using Speaker=PosadkaSuite::Voice;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==60 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || SuiteOrder.Active() || Walker ||
        Driver->GetPawn()!=Car || !IsValid(Car->Pilot) || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        !Car->Pilot->HasRole(false))
        return Fail(TEXT("Изменилось состояние кампании в отеле"));
    auto& V=Motel.Suite;
    if (!SuiteProbeFrame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled())
            return Fail(TEXT("Перед отелем не восстановилась камера машины"));
        Motel={};Motel.Number=60;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Seen=3;V.Pick=1;V.Cut(P::Signal);
        V.Advance(1./60.,0,true);
        for (int I=0;I<48;++I) V.Advance(1./60.,0,false);
        if (!V.OnBeat()) return Fail(TEXT("Нет окна для второго удара"));
        V.Advance(1./60.,0,true);
        if (V.Now!=P::Support || !V.Helped || !StartStarlet())
            return Fail(TEXT("Не началась ночная сцена в отеле"));
    }
    if (V.Now!=P::Support || !V.Helped || V.Reply!=1 || V.Pick!=1 ||
        V.Knocking()!=(SuiteProbeFrame<54) || V.Part()!=SuiteProbeFrame/144 ||
        V.Say().Actor!=(V.Part()==1 ? Speaker::Tsarev:Speaker::Utug) || !SuiteSetReady())
        return Fail(TEXT("Нарушена очерёдность реплик, поза или камера в отеле"));
    V.Advance(1./60.,0,false);
    Motel.Clock=V.Clock;Motel.T=V.T;
    ++SuiteProbeFrame;
    if (!UpdateStarlet() || !SuiteSetReady())
        return Fail(TEXT("Не обновилась ночная сцена в отеле"));
    if (SuiteProbeFrame<432) return false;
    if (V.Now!=P::Review || V.T!=0.)
        return Fail(TEXT("Ответ Утюга в отеле прервался"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled() || !Car->DriverVisible() ||
        !ChapterDisk.empty() || SuiteOrder.Active() || Chapters.Book.Page!=1 ||
        Story.Lead!=PosadkaStory::Hero::Tsarev || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Не подтверждён возврат за руль после отеля"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_SUITE_OK frames=432 knocks=2 page=1"));
    ApronProbeFrame=0;
    return false;
}

// ChapterMode подменяет объекты мира. В клиенте сверяем именно компоненты в кадре.
#if defined(WITH_ENGINE) && WITH_ENGINE
bool APosadkaMode::ApronSetReady() const
{
    namespace X=PosadkaApron;
    const auto& V=Motel.Apron;
    if (Motel.Number!=73 || !V.Active() || Car->IsActorTickEnabled() || StarletCar.Get()!=Car ||
        StarletReturn.Get()!=Car || !IsValid(StarletRoom) || !IsValid(StarletEye) ||
        Driver->GetViewTarget()!=StarletEye || StarletParts.Num()!=X::Total || StarletLights.Num()!=8 ||
        !IsValid(StarletPatient) || !StarletPatient->HasRole(false) || !StarletPatient->IsVisible() ||
        !IsValid(StarletFriend) || !StarletFriend->HasRole(true) || StarletFriend->IsVisible()) return false;
    const auto Shot=X::Camera(V);
    const auto* Lens=StarletEye->GetCameraComponent();
    const FVector Eye=StarletRoom->GetActorLocation()+FVector(Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z);
    if (!IsValid(Lens) || !Lens->IsRegistered() || Lens->FieldOfView!=float(Shot.Fov) || StarletCut!=Shot.Cut ||
        !((StarletEye->GetActorLocation()-Eye).SizeSquared()<.0001)) return false;
    for (int I=0;I<X::Total;++I)
    {
        auto* Part=StarletParts[I];
        if (!IsValid(Part) || !Part->IsRegistered() || !Part->GetNumSections() ||
            Part->IsVisible()!=X::Visible(V,I)) return false;
        const auto P=X::Place(V,I);
        if (Part->IsVisible() && !((Part->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001))
            return false;
    }
    return true;
}
#endif

// №73. Живой переход от сигнала к кнопке, левый выход и позывной.
// Заходим с контрольной точки на копии книги, останавливаемся до выбора игрока.
bool APosadkaMode::TickApronProbe()
{
    using P=PosadkaApron::Phase;
    using Speaker=PosadkaApron::Voice;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==73 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || ApronOrder.Active() || Walker || !Driver ||
        !IsValid(Car) || Driver->GetPawn()!=Car || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(false) ||
        Story.Lead!=PosadkaStory::Hero::Tsarev)
        return Fail(TEXT("Изменилось состояние кампании на перроне"));
    constexpr int Cut=72,Guide=Cut+3*144,Turn=Guide+1,Call=Turn+72,End=Call+4*144;
    const int Frame=ApronProbeFrame;
    auto& V=Motel.Apron;
    if (!Frame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled())
            return Fail(TEXT("Перед перроном не восстановилась камера машины"));
        auto Book=Chapters.Book;
        while (Book.Page<73)
            if (!Book.Record(1,true)) return Fail(TEXT("Не подготовлена копия журнала для перрона"));
        Book.ShowNotice=Book.TowStrap=1;
        Motel={};Motel.Number=73;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(Book,{true});
        V.Advance(1./60.,0,true);
        Motel.T=V.T;Motel.Clock=V.Clock;
        if (V.Now!=P::Signal || !StartStarlet()) return Fail(TEXT("Не начался сигнал на перроне"));
        ApronSound();
    }
    const P Expected=Frame<Cut ? P::Signal:Frame<Guide ? P::Cut:Frame<Turn ? P::Guide:Frame<Call ? P::Turn:P::Call;
    const int First=Frame<Cut ? 0:Frame<Guide ? Cut:Frame<Turn ? Guide:Frame<Call ? Turn:Call;
    if (V.Now!=Expected || !(std::abs(V.T-(Frame-First)/60.)<1.e-6) || V.Heard || V.Pick || !ApronSetReady())
        return Fail(TEXT("Нарушены время, камера или реквизит на перроне"));
    if (V.Window()!=(Frame>=48 && Frame<Cut) || V.Mute!=int(Frame>=Cut) ||
        !(std::abs(V.RunoutSeconds-(Frame>=Cut ? 1.2:0.))<1.e-6))
        return Fail(TEXT("Не совпали сигнал и выключение музыки"));
    if (V.Side!=int(Frame>=Turn) || V.Guided!=(Frame>=Call) || V.Exit()!=1 || V.WasWrong)
        return Fail(TEXT("Не сработал левый указатель на перроне"));
    if (Expected==P::Cut || Expected==P::Call)
    {
        constexpr Speaker Speakers[]={Speaker::None,Speaker::Bpanchik,Speaker::Utug,
            Speaker::Bpanchik,Speaker::None,Speaker::Tsarev,Speaker::Utug};
        constexpr const char* Keys[]={"","m73_father","m73_left","m73_team","","m73_check","m73_gone"};
        const int Part=(Frame-First)/144;
        const int I=Part+(Expected==P::Cut ? 0:3);
        const auto Word=V.Say();
        if (V.Part()!=Part || Word.Actor!=Speakers[I] || Word.Silent!=(Speakers[I]==Speaker::None) ||
            std::string_view(Word.Id)!=Keys[I])
            return Fail(TEXT("Нарушена очерёдность реплик на перроне"));
    }
    V.Advance(1./60.,Frame==Guide ? 1:0,Frame==Cut-1);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (V.Now!=Expected && V.HasSound()) ApronSound();
    ++ApronProbeFrame;
    if (!UpdateStarlet() || !ApronSetReady()) return Fail(TEXT("Не обновилась сцена на перроне"));
    if (ApronProbeFrame<End) return false;
    if (V.Now!=P::Choose || V.T!=0. || !V.Heard || !V.Guided || V.Pick)
        return Fail(TEXT("Ответ Утюга на позывной прервался"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || Driver->GetPawn()!=Car || !Car->IsActorTickEnabled() ||
        !Car->DriverVisible() || !ChapterDisk.empty() || ApronOrder.Active() || Chapters.Book.Page!=1 ||
        Story.Lead!=PosadkaStory::Hero::Tsarev || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Не подтверждён возврат за руль после перрона"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_APRON_OK frames=1153 mute=1 call=1 page=1"));
    LotProbeFrame=0;
    return false;
}

#if defined(WITH_ENGINE) && WITH_ENGINE
bool APosadkaMode::LotSetReady() const
{
    namespace X=PosadkaLot;
    const auto& V=Motel.Lot;
    if (Motel.Number!=77 || !V.Active() || Car->IsActorTickEnabled() || StarletCar.Get()!=Car ||
        StarletReturn.Get()!=Car || !IsValid(StarletRoom) || !IsValid(StarletEye) ||
        Driver->GetViewTarget()!=StarletEye || StarletParts.Num()!=X::Total || StarletLights.Num()!=9) return false;
    const auto InPlace=[&](const UPosadkaHero* Actor,bool Friend)
    {
        const auto P=X::Where(V,Friend);
        return IsValid(Actor) && Actor->IsRegistered() && Actor->GetOwner()==StarletRoom &&
            Actor->IsVisible() && Actor->HasRole(Friend) &&
            (Actor->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001;
    };
    if (StarletPatient==StarletFriend || !InPlace(StarletPatient,false) || !InPlace(StarletFriend,true))
        return false;
    const auto Shot=X::Camera(V);
    const auto* Lens=StarletEye->GetCameraComponent();
    const FVector Eye=StarletRoom->GetActorLocation()+FVector(Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z);
    const FVector Aim=StarletRoom->GetActorLocation()+FVector(Shot.Target.X,Shot.Target.Y,Shot.Target.Z);
    if (!IsValid(Lens) || !Lens->IsRegistered() || Lens->FieldOfView!=float(Shot.Fov) || StarletCut!=Shot.Cut ||
        !((StarletEye->GetActorLocation()-Eye).SizeSquared()<.0001) ||
        !((StarletEye->GetActorForwardVector()-(Aim-Eye).GetSafeNormal()).SizeSquared()<1.e-6)) return false;
    for (int I=0;I<X::Total;++I)
    {
        auto* Part=StarletParts[I];
        if (!IsValid(Part) || !Part->IsRegistered() || Part->GetOwner()!=StarletRoom || !Part->GetNumSections() ||
            Part->IsVisible()!=X::Visible(V,I)) return false;
        const auto P=X::Place(V,I);
        if (Part->IsVisible() && !((Part->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001))
            return false;
    }
    return StarletParts[X::Buzzing]->IsVisible()==V.Window() &&
        StarletParts[X::QuietScreen]->IsVisible()==(V.Now==X::Phase::Buzz && V.Muted);
}
#endif

// №77. Копия журнала задаёт вступление у номера 405. Выключаем вибрацию
// после появления подсказки и дослушиваем ответ Утюга до выбора игрока.
bool APosadkaMode::TickLotProbe()
{
    using P=PosadkaLot::Phase;
    using Speaker=PosadkaLot::Voice;
    const auto Fail=[this](const TCHAR* Message)
    {
        if (Motel.Number==77 && Motel.Active()) StopStarlet();
        Error=Message;
        return true;
    };
    if (!bChapterProbe || !bChapters || !bStoryRehearsal || Chapters.Book.Page!=1 || !ChapterDisk.empty() ||
        !ChapterWarning.IsEmpty() || Chapters.Open || LotOrder.Active() || Walker || !Driver ||
        !IsValid(Car) || Variant!=PosadkaLineup::Torp || Driver->GetPawn()!=Car || !IsValid(Car->Pilot) ||
        !Car->Pilot->HasRole(false) || Story.Lead!=PosadkaStory::Hero::Tsarev)
        return Fail(TEXT("Изменилось состояние кампании у номера 405"));
    constexpr int Slot=168,Buzz=3*Slot,Mute=Buzz+72,Reveal=Buzz+Slot,End=Reveal+3*Slot;
    const int Frame=LotProbeFrame;
    if (Frame<0 || Frame>=End) return Fail(TEXT("Недопустимый кадр у номера 405"));
    auto& V=Motel.Lot;
    if (!Frame)
    {
        if (Motel.Active() || Driver->GetViewTarget()!=Car || !Car->IsActorTickEnabled())
            return Fail(TEXT("Перед гостиницей не восстановилась камера машины"));
        auto Book=Chapters.Book;
        while (Book.Page<77)
            if (!Book.Record(1,true)) return Fail(TEXT("Не подготовлена копия журнала для гостиницы"));
        Motel={};Motel.Number=77;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(Book,{});
        if (V.Now!=P::Entry || !StartStarlet()) return Fail(TEXT("Не начался разговор у номера 405"));
        LotSound();
    }
    const P Expected=Frame<Buzz ? P::Entry:Frame<Reveal ? P::Buzz:P::Reveal;
    const int First=Frame<Buzz ? 0:Frame<Reveal ? Buzz:Reveal;
    if (V.Now!=Expected || !(std::abs(V.T-(Frame-First)/60.)<1.e-6) ||
        !(std::abs(V.Clock-Frame/60.)<1.e-6) || V.Pick || V.Done || V.Entered!=(Frame>=Buzz) || !LotSetReady())
        return Fail(TEXT("Нарушены роли, камера или время у номера 405"));
    if (V.Window()!=(Frame>=Buzz+60 && Frame<=Mute) || V.Muted!=(Frame>Mute) || V.Repeated ||
        !(std::abs(V.Hit-(Frame>Mute ? 1.2:-1.))<1.e-6))
        return Fail(TEXT("Не совпали вибрация и выключение телефона Царёва"));
    constexpr Speaker Speakers[]={Speaker::Utug,Speaker::Tsarev,Speaker::Vika,Speaker::None,
        Speaker::Vika,Speaker::Vika,Speaker::Utug};
    constexpr const char* Keys[]={"m77_hush","m77_north","m77_bid","","m77_raise","m77_sold","m77_heard"};
    const int I=Frame/Slot;
    const auto Word=V.Say();
    if (V.Part()!=(Frame-First)/Slot || Word.Actor!=Speakers[I] || Word.Silent!=(Expected==P::Buzz) ||
        std::string_view(Word.Id)!=Keys[I])
        return Fail(TEXT("Перепутаны реплики у двери Вики"));
    V.Advance(1./60.,0,Frame==Mute);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet() || !LotSetReady()) return Fail(TEXT("Не обновилась сцена у номера 405"));
    if (V.Now!=Expected && V.HasSound()) LotSound();
    if (Frame==Mute && V.Muted) LotGain(.04f);
    if (++LotProbeFrame<End) return false;
    if (V.Now!=P::Choice || V.T!=0. || V.Progress()!=PosadkaLot::Order{true,true,true,0})
        return Fail(TEXT("Прерван ответ Утюга после признания Вики"));
    StopStarlet();
    if (Motel.Active() || Driver->GetViewTarget()!=Car || Driver->GetPawn()!=Car || !Car->IsActorTickEnabled() ||
        !Car->DriverVisible() || !ChapterDisk.empty() || LotOrder.Active() || Chapters.Book.Page!=1 ||
        Story.Lead!=PosadkaStory::Hero::Tsarev || !Car->Pilot->HasRole(false))
        return Fail(TEXT("Царёв не вернулся за руль после гостиницы"));
    UE_LOG(LogTemp,Display,TEXT("POSADKA_CHAPTER_LOT_OK frames=1176 mute=1 vika=1 page=1"));
    return true;
}
