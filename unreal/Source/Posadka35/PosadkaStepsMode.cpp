#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaStepsCues.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSteps(float Dt)
{
    namespace S=PosadkaSteps;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Cancel=Press(EKeys::BackSpace) || Press(EKeys::I) || Press(EKeys::F) || Press(EKeys::F6) ||
        Press(EKeys::G) || Press(EKeys::PageDown) || Press(EKeys::M) || Press(EKeys::Tab);
    auto& Book=Chapters.Book;
    auto& V=Motel.Steps;
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),Press(EKeys::Three),
        Press(EKeys::E),Press(EKeys::R),Press(EKeys::Enter));
    const bool Act=Decision.Use;
    if (Cancel || !IsValid(Car) || !ChapterRole() || Variant!=PosadkaLineup::Torp || Pursuit.Stars ||
        Car->TyreState().Overturned || Book.Page!=29 || (Motel.Active() && Motel.Number!=29))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    if (!V.Active())
    {
        if (Decision.EntryConflict) return !Motel.Active() && CanEnterStarlet();
        if (!Act || !CanEnterStarlet() || Motel.Active()) return false;
        Motel.Number=29;
        Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(Book);
        if (!StartStarlet()) StopStarlet();
        else StepsSound(S::Foley::Event::Start);
        return true;
    }
    const S::Input K{Press(EKeys::A),Press(EKeys::D),Act,Decision.Pick};
    const bool Again=Decision.Retry;
    const bool Send=V.Saved() && Act && !K.Pick && !Again;
    const auto Before=V.Now;
    if (Again)
    {
        StopStepsSound();
        V.Begin(Book);
    }
    else V.Advance(Dt,K);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Send)
    {
        const int Mix=V.Mix;
        const bool Together=V.Together();
        const unsigned Late=Mix==2 ? 0:V.Late;
        StopStarlet();
        if (Book.Record(Mix,true))
        {
            Book.StepsTogether=Together;
            Book.StepsLate=Late;
            SaveChapters();
        }
        return true;
    }
    if (Again || Before!=V.Now)
        if (const auto Signal=S::Cue(V)) StepsSound(*Signal,V.Late);
    return true;
}
