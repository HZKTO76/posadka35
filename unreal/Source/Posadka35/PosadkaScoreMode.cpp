#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickScore(float Dt)
{
    using namespace PosadkaScore;
    auto& V=Motel.Score;
    auto& B=Chapters.Book;
    auto& O=ScoreOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=66 || Walker || !IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned ||
        Variant!=PosadkaLineup::Torp || Key(EKeys::F) || Key(EKeys::G) || Key(EKeys::M) ||
        Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter);
    const PosadkaChapters::EarlyChoice Controls(Key(EKeys::One),Key(EKeys::Two),Key(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Enter || Back,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    if (!V.Active())
    {
        if (Conflict) return true;
        if (Controls.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        if (Back && O.Active() && ChapterRole() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        if (!Controls.Use || !ChapterRole() || !CanPassKey()) return false;
        const auto At=Car->GetActorLocation();
        if (!(PosadkaScore::Distance(.01*At.X,.01*At.Y)<=Radius)) return false;
        Motel={};Motel.Number=66;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bScoreMissing=!StartStarlet();
        if (bScoreMissing) StopStarlet();
        else if (V.Audible()) ScoreSound();
        return true;
    }
    if ((Back && !Conflict) || !ChapterRole()) {StopStarlet();return true;}
    const bool Reset=Controls.Retry;
    const auto Was=V.Now;
    const bool Found=V.Hit;
    const bool Accept=V.Ready() && Controls.Use;
    if (Reset)
    {
        StopScoreSound();
        V.Begin(B,{});
    }
    else if (!Accept) V.Advance(Dt,Controls.Pick,Controls.Use,Controls.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O)
    {
        O=V.Progress();SaveChapters();
    }
    if (V.Now!=Was || Reset || (V.Now==Phase::Sweep && Found!=V.Hit))
    {
        if (V.Audible() || V.Now==Phase::Sweep) ScoreSound();
        else StopScoreSound();
    }
    return true;
}
