#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "PosadkaBillCues.h"

bool APosadkaMode::TickBill(float Dt)
{
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Down=[this](const FKey& K){return Driver->IsInputKeyDown(K);};
    auto& Book=Chapters.Book;
    if (!IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned || !ChapterRole() ||
        Variant!=PosadkaLineup::Torp || Book.Page!=27 || Hit(EKeys::BackSpace) || Hit(EKeys::I) ||
        Hit(EKeys::Tab) || Hit(EKeys::M) || Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::PageDown))
    {
        if (!BillRun.Active()) return false;
        StopBulletin();
        return true;
    }
    const bool Act=Hit(EKeys::E);
    if (!BillRun.Active() || Hit(EKeys::R))
    {
        const bool Again=BillRun.Active();
        if (!Again && (!Act || !CanEnterBulletin())) return false;
        if (Again) StopBillSound();
        BillRun.Begin(Book);
        if (!(Again ? UpdateBulletin():StartBulletin())) StopBulletin();
        else BillSound(PosadkaBill::Foley::Event::Entry);
        return true;
    }
    const auto Before=BillRun;
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    BillRun.Advance(Dt,{Pick,int(Down(EKeys::A))-int(Down(EKeys::D)),Down(EKeys::W),
        Down(EKeys::S),Act,Down(EKeys::E)});
    if (!UpdateBulletin()) {StopBulletin();return true;}
    if (Act && Before.Ready())
    {
        StopBulletin();
        if (Book.Record(Before.Choice,true)) SaveChapters();
        return true;
    }
    if (const auto Signal=PosadkaBill::Cue(Before,BillRun)) BillSound(*Signal);
    return true;
}
