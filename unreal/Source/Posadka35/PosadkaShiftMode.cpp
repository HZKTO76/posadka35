#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "PosadkaShiftCues.h"

bool APosadkaMode::TickShift(float Dt)
{
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    auto& Book=Chapters.Book;
    if (!IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned || !ChapterRole() ||
        Variant!=PosadkaLineup::Torp || Book.Page!=26 || Hit(EKeys::BackSpace) || Hit(EKeys::I) ||
        Hit(EKeys::Tab) || Hit(EKeys::M) || Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::PageDown))
    {
        if (!Duty.Active()) return false;
        StopBulletin();
        return true;
    }
    const PosadkaChapters::EarlyChoice Decision(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),
        Duty.Now==PosadkaShift::Phase::Search ? PosadkaChapters::CounterKeys{Hit(EKeys::A),Hit(EKeys::D)}:
            PosadkaChapters::CounterKeys{});
    const bool Act=Decision.Use;
    if (!Duty.Active() || Decision.Retry)
    {
        const bool Again=Duty.Active();
        if (!Again && Decision.EntryConflict) return CanEnterBulletin();
        if (!Again && (!Act || !CanEnterBulletin())) return false;
        if (Again) StopShiftSound();
        Duty.Begin(Book);
        if (!(Again ? UpdateBulletin():StartBulletin())) StopBulletin();
        else ShiftSound(PosadkaShift::Foley::Event::Service);
        return true;
    }
    const bool Commit=Act && Duty.Ready();
    const int Step=Decision.Shift;
    const int Pick=Decision.Pick;
    const auto Before=Duty;
    Duty.Advance(Dt,{Pick,Step,Act});
    if (!UpdateBulletin()) {StopBulletin();return true;}
    if (Commit)
    {
        const auto Result=Duty;
        StopBulletin();
        if (Book.Record(Result.Choice,true))
        {
            Book.ShiftHelp=Result.Clean();
            SaveChapters();
        }
        return true;
    }
    if (const auto Signal=PosadkaShift::Cue(Before,Duty)) ShiftSound(*Signal);
    return true;
}
