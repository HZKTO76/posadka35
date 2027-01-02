#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBoxes(float Dt)
{
    using PosadkaBox::Phase;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    auto& B=Chapters.Book;
    const PosadkaChapters::EarlyChoice Decision(Key(EKeys::One),Key(EKeys::Two),
        Key(EKeys::Three),Key(EKeys::E));
    const bool Abort=Key(EKeys::BackSpace),Trigger=Decision.Use,Swap=Key(EKeys::Tab);
    const bool Leave=Key(EKeys::PageDown) || Key(EKeys::G) || Key(EKeys::M) ||
        Key(EKeys::F6) || Key(EKeys::F);
    const bool Road=IsValid(Car) && !Walker && Driver->GetPawn()==Car && !Pursuit.Stars &&
        Variant==PosadkaLineup::Torp && !Car->TyreState().Overturned;
    const bool Still=Road && CanPassKey();
    const auto End=[this]()
    {
        CloseSpotter();
        BoxRun.Now=Phase::Approach;
        BoxRun.Passed=0;
        BoxRun.Lowest=1000.;
    };
    if (B.Page==10)
    {
        if (!Road || Leave || Abort || Key(EKeys::R) || (Swap && !BoxRun.Running()))
        {
            End();
            return false;
        }
        const auto P=BoxPosition();
        if (!P.Valid()) {End();return false;}
        const bool WasDriving=BoxRun.Now==Phase::Drive;
        BoxRun.Move(P,Dt);
        if (WasDriving && BoxRun.Now==Phase::Scrape) BoxContact(BoxRun.ContactB,P.Kmh);
        if (!BoxRun.Running())
        {
            if (Trigger && Still && BoxRun.Ready && P.Aligned())
            {
                BoxRun.Start();
                if (!ShowSpotter(Dt)) End();
                return true;
            }
            return false;
        }
        if (!ShowSpotter(Dt)) {End();return false;}
        // Считываем проезд даже на кадрах с Tab, но не передаём ключи.
        if (Swap) return true;
        if (Still && Trigger)
        {
            // Подтверждение при остановке. Наезд сам по себе не тратит деньги.
            const bool Tow=BoxRun.Now==Phase::Scrape && P.S>=1. && P.S<=30. && std::abs(P.B)<=2.;
            if ((Tow || BoxRun.ParkedAtEnd()) && B.Record(Tow ? 2:1,true))
            {
                End();
                SaveChapters();
                return true;
            }
        }
        return false;
    }

    const double Range=ChapterDistance();
    if (!Still || Leave || Abort || Swap || !(Range>=0. && Range<=45.))
    {
        if (bBoxMenu) StopCheck();
        return false;
    }
    if (!bBoxMenu)
    {
        if (Trigger) bBoxMenu=true;
        return Trigger;
    }
    const auto Start=[&]()
    {
        CheckSet.Start(B.Extra(6));
        PlayCheck(-1);
    };
    const auto Commit=[&](int Pick)
    {
        if (B.Record(Pick,true))
        {
            StopCheck();
            SaveChapters();
        }
    };
    if (CheckSet.Active || CheckSet.T>0.)
    {
        if (Key(EKeys::R)) {Start();return true;}
        if (CheckSet.Active)
        {
            const int I=CheckSet.Resolved();
            CheckSet.Advance(Dt,Trigger);
            if (CheckSet.Resolved()>I) PlayCheck(I);
        }
        else if (Trigger)
        {
            if (CheckSet.Success()) Commit(3);
            else { StopCheck(); bBoxMenu=true; }
        }
        return true;
    }
    if (Decision.Pick==1 || Decision.Pick==2) Commit(Decision.Pick);
    else if (Decision.Pick==3 && B.OptionsNow().Count()==3) Start();
    return true;
}
