#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickGarageTake(float Dt)
{
    using Part=PosadkaChapters::GarageTake::Part;
    auto& V=GarageTake;
    auto& B=Chapters.Book;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Choice(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Film=V.Now==Part::Film;
    const bool Exit=Press(EKeys::BackSpace) || Press(EKeys::F6) || Press(EKeys::PageDown) ||
        Press(EKeys::G) || Press(EKeys::F) || Press(EKeys::M) || Press(EKeys::Tab);
    const bool Ready=B.Page==12 && ChapterRole() && !Walker && !Pursuit.Stars &&
        Variant==PosadkaLineup::Torp && IsValid(Car) && Driver->GetPawn()==Car &&
        IsValid(Car->Pilot) && Car->Pilot->HasRole(false) && !Car->TyreState().Overturned;
    const auto Abort=[this,&V](bool Fault)
    {
        if (V.Now==Part::Film) StopEncore();
        V={};
        V.NoStage=Fault;
        return true;
    };
    if (Exit || !Ready)
    {
        if (V.Active()) return Abort(false);
        return false;
    }
    if (!Film && (Press(EKeys::I) || Press(EKeys::Enter))) return V.Active();
    const bool Retry=Press(EKeys::R);
    const bool Held=Driver->IsInputKeyDown(EKeys::E) || Press(EKeys::E);
    if (Film)
    {
        if (!Remix.Open() || !OwnsStage()) return Abort(true);
        const bool Marked=Remix.Sampled;
        // Consume a conflicting press until release, even if the other key
        // disappears next frame. Holding E from a restart must never win.
        if (Held && (Press(EKeys::One) || Press(EKeys::Two) || Press(EKeys::Three) ||
            Press(EKeys::I) || Press(EKeys::Enter))) Remix.Down=true;
        if (Remix.Advance(Dt,Held,false,Retry))
        {
            if (!UpdateEncore()) return Abort(true);
            return true;
        }
        StopEncore();
        V.Now=Part::Review;
        V.Marked=Marked;
        return true;
    }
    const double Range=ChapterDistance();
    if (!CanPassKey() || !(Range>=0. && Range<=45.))
    {
        if (V.Active()) return Abort(false);
        return false;
    }
    if (V.Now==Part::Street)
    {
        if (!Choice.Use || Retry) return false;
        V={};
        V.Now=Part::Offer;
        return true;
    }
    if (V.Now==Part::Offer)
    {
        if (Retry || !Choice.Pick || Choice.Pick>B.OptionsNow().Count()) return true;
        V.Pick=Choice.Pick;
    }
    else if (!Retry)
    {
        if (Choice.Use && B.Record(V.Outcome(),true))
        {
            V={};
            SaveChapters();
        }
        return true;
    }
    V.Now=Part::Film;
    V.Marked=false;
    LoadStoryMaster();
    const auto Mix=V.Pick==2 ? PosadkaStory::Job::Broken:PosadkaStory::Job::Kept;
    Remix.Start(Story.Lead,Mix,Held,V.Pick==3);
    if (!StartEncore()) return Abort(true);
    return true;
}
