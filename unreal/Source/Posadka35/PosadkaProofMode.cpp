#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickProofDeck(float Dt)
{
    auto& V=Motel.Proof;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    if (B.Page!=40 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && ProofOrder.Active()) {ProofOrder={};SaveChapters();return true;}
        if (Hit(EKeys::Tab))
        {
            if (!Hit(EKeys::R) && CanPassKey()) PassKey();
            return true;
        }
        const auto BayPose=Car->GetActorLocation();
        if (!Act || !ChapterRole() || Hit(EKeys::R) || !CanPassKey() ||
            !(PosadkaProof::Distance(.01*BayPose.X,.01*BayPose.Y)<=PosadkaProof::Road::Radius)) return false;
        Motel={};Motel.Number=40;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,ProofOrder);
        bProofMissing=!StartStarlet();
        if (bProofMissing) StopStarlet();
        else if (V.Audible()) ProofSound(V.Sound());
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Replay=Hit(EKeys::R);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:Hit(EKeys::Three) ? 3:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopProofSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Edit && V.Progress()==ProofOrder && B.Record(V.Pick,true))
    {
        B.MaskedVoices=V.Edit==2;
        StopStarlet();ProofOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=ProofOrder)
    {
        ProofOrder=V.Progress();
        SaveChapters();
    }
    if ((V.Now!=Was || Replay) && V.Audible()) ProofSound(V.Sound());
    return true;
}
