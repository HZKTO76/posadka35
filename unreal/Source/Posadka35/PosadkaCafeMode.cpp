// Ветка у кофейни доступна через E из поездки. I остаётся быстрым
// способом читать сценарий, в том числе без актёров и карты.
#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

// Сначала возвращаем игровую камеру, чтобы PassKey проверял реального
// водителя и опору машины. После ареста в №1 за рулём должен быть Царёв.
bool APosadkaMode::FinishCafe()
{
    if (!CafeHandoff || Chapters.Book.Page!=0) return false;
    auto Next=Chapters.Book;
    if (!Next.Record(CafeHandoff,true) || Story.Lead!=PosadkaStory::Hero::Utyug || !PassKey())
        return false;
    Chapters.Book=Next;
    CafeHandoff=0;
    SaveChapters();
    return true;
}

void APosadkaMode::AdvanceCafe(float Dt,bool bRespond)
{
    const bool WasMissed=Cafe.Missed();
    const bool Done=Cafe.Advance(Dt,bRespond);
    // Потеря камеры даже на последнем кадре отменяет незавершённый дубль.
    if (!UpdateCafe())
    {
        StopCafe();
        return;
    }
    if (Done)
    {
        if (Cafe.Return) CafeRoad.Start(Chapters.Book,Cafe.Hit);
        else CafeHandoff=Cafe.Actual();
        StopCafe();
        if (CafeHandoff) FinishCafe();
        else SaveChapters();
        return;
    }
    if (!WasMissed && Cafe.Missed() && !Cafe.Return && Cafe.Pick!=2) CafeSound();
}

bool APosadkaMode::TickCafe(float Dt)
{
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    auto& Book=Chapters.Book;
    if (Cafe.Open)
    {
        if (Walker || Pursuit.Stars || Driver->GetPawn()!=Car || Car->TyreState().Overturned ||
            Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::BackSpace))
        {
            StopCafe();
            return true;
        }
        if (Press(EKeys::R))
        {
            Cafe.T=0.;
            Cafe.Hit=false;
            CafeSound();
        }
        AdvanceCafe(Dt,Decision.Use);
        return true;
    }
    if (Remix.Open() || Chapters.Open || (Book.Page!=0 && Book.Page!=9)) return false;
    const bool Ready=!Walker && CanPassKey() && Variant==PosadkaLineup::Torp &&
        !Press(EKeys::F) && !Press(EKeys::F6) && !Press(EKeys::G) &&
        !Press(EKeys::PageDown) && !Press(EKeys::M) && !Press(EKeys::R);
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    if (CafeHandoff)
    {
        // Не выдаём сюжетный результат при отказе сетки. До отмены можно
        // повторить передачу без переигрывания удачного сигнала у окна.
        const double D=ChapterDistance();
        if (!Ready || !Friend || Book.Page!=0 || !(D>=0. && D<=45.) ||
            Press(EKeys::BackSpace) || Press(EKeys::I))
        {
            CafeHandoff=0;
            return false;
        }
        if (Press(EKeys::Tab)) FinishCafe();
        return true;
    }
    if (CafeRoad.Active())
    {
        // При отказе от выезда остаёмся перед стойкой. Закончить можно
        // и через читку, если точка пропала из локальных данных карты.
        const bool Cancel=Press(EKeys::BackSpace),Tab=Press(EKeys::Tab);
        const double Metres=ChapterDistance();
        const bool AtLot=CafeRoad.Next==PosadkaCafe::Stop::Lot;
        const bool Cranking=Ready && !Tab && !Cancel && Friend && AtLot && Metres>=0. && Metres<=35.;
        const auto Turn=Starter.Tick(Dt,Cranking,Decision.Use,Driver->IsInputKeyDown(EKeys::E),Book.LotPaid());
        if (Turn!=PosadkaCafe::Ignition::Event::None) StarterSound(Turn);
        if (Cancel)
        {
            CafeRoad={};
            SaveChapters();
            return true;
        }
        const bool Confirm=AtLot ? Turn==PosadkaCafe::Ignition::Event::Started:Decision.Use;
        if (Ready && !Tab && Confirm && CafeRoad.Arrive(Book,Friend,Metres))
        {
            SaveChapters();
            return true;
        }
        return Starter.Active() || (Press(EKeys::I) && !Tab);
    }
    if (!Ready || !Friend || Press(EKeys::Tab) || Press(EKeys::I) || Press(EKeys::BackSpace))
    {
        bCafeMenu=false;
        return false;
    }
    const double Distance=ChapterDistance();
    if (!(Distance>=0. && Distance<=45.))
    {
        bCafeMenu=false;
        return false;
    }
    if (!bCafeMenu && !Decision.Use) return false;
    if (Book.Page==0 && !bCafeMenu)
    {
        bCafeMenu=true;
        return true;
    }
    const int Pick=Book.Page==9 ? Book.Choice[0]:
        Decision.Pick;
    if (!Pick) return true;
    bCafeMenu=false;
    Cafe={true,Book.Page==9,Book.LotPaid(),false,Pick,0.,Book.Choice[2]!=2};
    if (!StartCafe())
    {
        StopCafe();
        Chapters.Open=true;
    }
    return true;
}
