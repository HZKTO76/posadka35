#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDitch(float Dt)
{
    auto& Book=Chapters.Book;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Leave=Press(EKeys::F) || Press(EKeys::Tab) || Press(EKeys::PageDown) ||
        Press(EKeys::F6) || Press(EKeys::G) || Press(EKeys::M) || Press(EKeys::R);
    if (Leave || Press(EKeys::BackSpace) || !ChapterRole() || Pursuit.Stars || !Ditch.Ear.Ready ||
        Variant!=PosadkaLineup::Torp || !Car || Car->TyreState().Overturned)
    {
        // F belongs to this interaction until the rescue is cancelled.
        // Do not also start a reach into a nearby parked car this frame.
        const bool CancelledByF=Ditch.Pull && Press(EKeys::F);
        if (Ditch.Pull) StopPull();
        Ditch.Cancel();
        return CancelledByF;
    }
    if (Ditch.Pull)
    {
        if (!Ditch.Ear.AtDoor() || (Ditch.T>.93 && Ditch.Ear.Door>.035))
        {
            StopPull();
            Ditch.Cancel();
            Ditch.Retry=true;
        }
        else if (Ditch.Step(Dt,Driver->IsInputKeyDown(EKeys::E)))
        {
            StopPull();
            if (Ditch.Freed) SaveChapters();
        }
        return true;
    }
    if (Ditch.CanCall(Book) && Decision.Pick==3)
    {
        Ditch.Called=true;
        SaveChapters();
        return true;
    }
    if (!Ditch.Ear.AtDoor()) return false;
    if (Ditch.Freed)
    {
        const int Pick=Ditch.Called ? (Decision.Use ? 3:0):
            (Decision.Pick<=2 ? Decision.Pick:0);
        if (Pick && Book.Record(Pick,true))
        {
            Ditch={};
            SaveChapters();
            return true;
        }
    }
    else if (Decision.Use)
    {
        Ditch.Cancel();
        Ditch.Pull=true;
        BeginPull();
        return true;
    }
    return false;
}
