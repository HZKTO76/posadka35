#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaDelightsCues.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDelights(float Dt)
{
    namespace S=PosadkaDelights;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Cancel=Press(EKeys::BackSpace) || Press(EKeys::I) || Press(EKeys::F) || Press(EKeys::F6) ||
        Press(EKeys::G) || Press(EKeys::PageDown) || Press(EKeys::M) || Press(EKeys::Tab);
    auto& Book=Chapters.Book;
    auto& V=Motel.Show;
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),Press(EKeys::Three),
        Press(EKeys::E),Press(EKeys::R),Press(EKeys::Enter));
    const bool Act=Decision.Use;
    if (Cancel || !IsValid(Car) || !ChapterRole() || Variant!=PosadkaLineup::Torp || Pursuit.Stars ||
        Car->TyreState().Overturned || Book.Page!=30 || (Motel.Active() && Motel.Number!=30))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    if (!V.Active())
    {
        if (Decision.EntryConflict) return !Motel.Active() && CanEnterStarlet();
        if (!Act || !CanEnterStarlet() || Motel.Active()) return false;
        Motel.Number=30;
        Motel.Now=PosadkaStarlet::Step::Desk;
        V.Begin(Book);
        if (!StartStarlet()) StopStarlet();
        else DelightsSound(S::Foley::Event::Doors);
        return true;
    }
    const S::Input K{Act,Decision.Pick};
    const bool Again=Decision.Retry;
    const bool Send=V.Review() && Act && !K.Pick && !Again;
    const auto Before=V.Now;
    if (Again)
    {
        StopDelightsSound();
        V.Begin(Book);
    }
    else V.Advance(Dt,K);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Send)
    {
        const int Choice=V.Choice;
        const bool Ticket=V.Ticket();
        StopStarlet();
        if (Book.Record(Choice,true))
        {
            Book.DelightsPass=Ticket;
            SaveChapters();
        }
        return true;
    }
    if (Again || Before!=V.Now)
        if (const auto Signal=S::Cue(V)) DelightsSound(*Signal,V.Late);
    return true;
}
