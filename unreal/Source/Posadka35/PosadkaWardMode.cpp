#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickWard(float Dt)
{
    auto& V=WardRun;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    if (IsValid(Car))
    {
        const auto P=Car->GetActorLocation(),F=Car->GetActorForwardVector();
        V.Road(.01*P.X,.01*P.Y,F.X,F.Y,.01*P.Z);
    }
    const bool Leave=Press(EKeys::BackSpace) || Press(EKeys::F) || Press(EKeys::F6) ||
        Press(EKeys::G) || Press(EKeys::M) || Press(EKeys::I) || Press(EKeys::PageDown);
    if (Leave || !IsValid(Car) || !Walker || !V.Ready || !V.AtGrip || !V.Parked ||
        !ChapterRole() || Pursuit.Stars || Car->TyreState().Overturned || Variant!=PosadkaLineup::Torp)
    {
        if (V.Open()) StopRowSound();
        V.Reset();
        return false;
    }
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),Press(EKeys::Three),
        Press(EKeys::E),Press(EKeys::R),Press(EKeys::Tab) || Press(EKeys::Enter));
    const bool Act=Decision.Use;
    if (!V.Open() || Decision.Retry)
    {
        if (!V.Open() && !Act) return false;
        if (V.Open()) StopRowSound();
        V.Begin();
        WardSound(true,false);
        return true;
    }
    if (V.Review())
    {
        if (Act && Chapters.Book.Record(V.Caught ? 1:2,true))
        {
            StopRowSound();
            V={};
            SaveChapters();
        }
        return true;
    }
    if (V.Advance(Dt,Act,Driver->IsInputKeyDown(EKeys::E))) WardSound(false,V.Caught);
    return true;
}
