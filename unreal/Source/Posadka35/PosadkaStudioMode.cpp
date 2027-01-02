#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickStudio(float Dt)
{
    auto& V=Motel.Studio;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Hit(EKeys::Enter),{.Tab=Hit(EKeys::Tab)});
    const bool Switching=Controls.Transfer,Act=Controls.Use,Back=Hit(EKeys::BackSpace);
    if (B.Page!=51 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        // В машине только одиночный Backspace может сбросить сохранённую сцену.
        const bool MixedBack=Back && (Switching || Act || Controls.Pick || Controls.Retry || Hit(EKeys::Enter));
        if ((Controls.Conflict || MixedBack) && CanPassKey()) return true;
        if (Back && StudioOrder.Active() && CanPassKey()) {StudioOrder={};SaveChapters();return true;}
        if (Switching)
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaStudio::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaStudio::Radius)) return false;
        Motel={};Motel.Number=51;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,StudioOrder,Story.Lead==PosadkaStory::Hero::Utyug);
        bStudioMissing=!StartStarlet();
        if (bStudioMissing) StopStarlet();
        else if (V.Audible()) StudioSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    // У пульта Tab передаёт наушники. Водитель и актёры остаются на своих местах.
    const bool Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    const bool Handling=V.Handling();
    if (Replay) {StopStudioSound();V.Begin(B,{},Story.Lead==PosadkaStory::Hero::Utyug);}
    else if (!Accept) V.Advance(Dt,Pick,Act,Switching,VoiceTail.Held>0.);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==StudioOrder && B.Record(V.Pick,true))
    {
        StopStarlet();StudioOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=StudioOrder)
    {
        StudioOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Replay || V.Handling()!=Handling)
    {
        if (V.Audible() || V.Handling()) StudioSound();
        else StopStudioSound();
    }
    return true;
}
