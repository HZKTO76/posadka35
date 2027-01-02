#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaFirstCamera.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"

// Loading check for a second, isolated launch of the packaged campaign.
// The car stays at its actual spawn. We rehearse the counter set directly,
// not a drive to the cafe. TickCafe's completion code also handles this take.
bool APosadkaMode::TickChapterProbe()
{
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
    return true;
}
