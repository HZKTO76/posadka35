#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

const char* APosadkaMode::ChapterPoint() const
{
    const auto Page=Chapters.Book.Page;
    if (Page==13 || Page==14) return "дк";
    if (Page==10 || Page==11) return "гараж";
    if (Page>=6 && Page<=8) return PosadkaGate::Visit::Point(Page);
    if (Page==5) return "дк";
    return Page==3 || Page==4 ? Freight.Point():PosadkaCafe::Target(Chapters.Book,CafeRoad);
}

bool APosadkaMode::TickFreight(float Dt)
{
    using State=PosadkaVerse::Recording::State;
    auto& Book=Chapters.Book;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Back=Press(EKeys::BackSpace),TapKey=Decision.Use;
    const bool Reset=Press(EKeys::R),SwapKey=Press(EKeys::Tab);
    const bool Unavailable=!IsValid(Car) || Walker || Variant!=PosadkaLineup::Torp || Driver->GetPawn()!=Car ||
        Pursuit.Stars || Car->TyreState().Overturned || !ChapterRole();
    const bool Leave=Press(EKeys::PageDown) || Press(EKeys::F6) || Press(EKeys::F) ||
        Press(EKeys::M) || Press(EKeys::G) || SwapKey;
    auto Quit=[this]()
    {
        StopVerseSound();
        StopVerse();
        Verse={};
    };
    if (Verse.Live())
    {
        if (Unavailable || Back || Leave || Book.Page!=4)
        {
            Quit();
            return true;
        }
        if (Reset)
        {
            Verse.Start(Verse.Truth,Verse.Roof,Verse.Clean);
            PlayVerse();
        }
        const bool Done=Verse.Advance(Dt,TapKey && !Reset);
        if (!UpdateVerse(Dt)) {Quit();return true;}
        if (Done)
        {
            StopVerseSound();
            StopVerse();
            Verse.Now=State::Review;
        }
        return true;
    }
    const bool Read=Press(EKeys::I);
    const bool Parked=!Unavailable && CanPassKey();
    const double M=ChapterDistance();
    if (Freight.Moving())
    {
        if (Back)
        {
            Freight={};
            SaveChapters();
            return true;
        }
        if (!Unavailable && Press(EKeys::M) && !Reset)
        {
            TickChapterMap(Dt);
            return false;
        }
        if (Unavailable || Leave || Reset)
        {
            Freight.Crate.Sampling=false;
            return false;
        }
        if (Freight.Update(Book,Dt,M,Parked,TapKey)) SaveChapters();
        return false;
    }
    if (Unavailable || Leave || Read || !Parked || !(M>=0. && M<=45.) || Back)
    {
        Freight.Offer=false;
        Verse={};
        if (Read && !Leave && !Walker && CanPassKey() && Variant==PosadkaLineup::Torp) Chapters.Open=true;
        return false;
    }
    const int Pick=(Decision.Pick<=2 ? Decision.Pick:0);
    if (Book.Page==3)
    {
        if (!Freight.Offer) Freight.Offer=TapKey;
        else if (Pick)
        {
            Freight.Begin(Pick);
            SaveChapters();
        }
        return false;
    }
    if (Verse.Now==State::Idle)
    {
        if (TapKey) Verse.Now=State::Choose;
        return false;
    }
    const bool Reviewing=Verse.Now==State::Review;
    if (Reviewing && !Reset)
    {
        // Промах не заставляет отправлять ложь. Можно оставить короткое письмо.
        if (TapKey && Book.Record(Verse.Result(),true))
        {
            Freight={}; Verse={};
            SaveChapters();
        }
        return false;
    }
    if (Pick || (Reviewing && Reset))
    {
        Verse.Start(Reviewing ? Verse.Truth:Pick==1,Book.Extra(0),!Book.DemoDamaged);
        if (!StartVerse())
        {
            Quit();
            Chapters.Open=true;
            return true;
        }
        PlayVerse();
        return true;
    }
    return false;
}
