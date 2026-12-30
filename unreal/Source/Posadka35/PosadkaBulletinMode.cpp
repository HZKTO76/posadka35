#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBulletin(float Dt)
{
    using PosadkaBulletin::Phase;
    using PosadkaBulletin::Foley::Event;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    auto& Book=Chapters.Book;
    auto& N=Broadcast;
    if (!IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned || !ChapterRole() ||
        Variant!=PosadkaLineup::Torp || Book.Page!=25 || Hit(EKeys::BackSpace) || Hit(EKeys::I) ||
        Hit(EKeys::Tab) || Hit(EKeys::M) || Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::PageDown))
    {
        if (!N.Active()) return false;
        StopBulletin();
        return true;
    }
    const bool Act=Hit(EKeys::E);
    if (!N.Active())
    {
        if (!Act || !CanEnterBulletin()) return false;
        N.Begin(Book);
        if (!StartBulletin()) StopBulletin();
        else BulletinSound(Event::Air);
        return true;
    }
    if (Hit(EKeys::R))
    {
        StopBulletinSound();
        N.Begin(Book);
        if (!UpdateBulletin()) StopBulletin();
        else BulletinSound(Event::Air);
        return true;
    }
    const bool Commit=Act && N.Ready();
    const int Shift=int(Hit(EKeys::D))-int(Hit(EKeys::A));
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Listen=Hit(EKeys::H);
    const Phase From=N.Now;
    N.Advance(Dt,{Pick,Shift,Act,Listen});
    if (!UpdateBulletin()) {StopBulletin();return true;}
    if (Commit)
    {
        const int Choice=N.Choice;
        StopBulletin();
        if (Book.Record(Choice,true)) SaveChapters();
        return true;
    }
    if (From==N.Now && !(From==Phase::Align && (Listen || Shift))) return true;
    switch (N.Now)
    {
    case Phase::Lead:BulletinSound(Event::Air);break;
    case Phase::Faces:BulletinSound(Event::Names);break;
    case Phase::Replay:BulletinSound(Event::Replay);break;
    case Phase::Align:BulletinSound(Event::Align,N.Offset);break;
    case Phase::Reject:BulletinSound(Event::Missed);break;
    case Phase::Proof:BulletinSound(Event::Matched);break;
    case Phase::Answer:BulletinSound(N.Choice==3 ? Event::Mix:N.Choice==1 ? Event::Save:Event::Radio);break;
    default:break;
    }
    return true;
}
