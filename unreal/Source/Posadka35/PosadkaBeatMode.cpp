#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBeatDrive(float Dt)
{
    auto& V=BeatRide;
    auto& B=Chapters.Book;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    // Утюг один может вести. Tab не прерывает такт и не отвечает за игрока.
    const bool Transfer=Press(EKeys::Tab);
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Action=Decision.Use && !Transfer && !Press(EKeys::Enter) && !Press(EKeys::R);
    const bool Back=Press(EKeys::BackSpace) && !Transfer;
    const bool Leave=Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::F) ||
        Press(EKeys::G) || Press(EKeys::M) || (Transfer && !ChapterRole()) || Press(EKeys::I);
    if (IsValid(Car))
    {
        const auto P=Car->GetActorLocation(),F=Car->GetActorForwardVector();
        V.Observe(.01*P.X,.01*P.Y,F.X,F.Y,.01*P.Z);
    }
    if (Leave || Back || !IsValid(Car) || Walker || Pursuit.Stars || Driver->GetPawn()!=Car ||
        Variant!=PosadkaLineup::Torp || Car->TyreState().Overturned || !ChapterRole())
    {
        if (V.Playing()) StopRowSound();
        V.Interrupt();
        if (Back && !Leave && V.Taken && ChapterRole() && CanPassKey())
        {
            V={};
            SaveChapters();
            return true;
        }
        return false;
    }
    if (!V.Taken)
    {
        if (Action && V.From>=0. && V.From<=32. && CanPassKey())
        {
            V.Taken=true;
            SaveChapters();
        }
        return false;
    }
    if (V.Playing() && Press(EKeys::R))
    {
        if (Transfer) return true; // Tab + R не перезапускает ни дубль, ни машину.
        StopRowSound();
        V.Interrupt(); V.T=0.;
        BeatSound(false);
        return true; // не посылать машину на старт клавишей повтора
    }
    if (V.Due())
    {
        V.T=0.;
        BeatSound(false);
        return false;
    }
    if (V.Playing())
    {
        if (!(Dt>0.f) || !std::isfinite(Dt)) return false;
        const double Before=V.T;
        const bool WasOpen=V.Window();
        V.T+=std::min(.1,double(Dt));
        // Учитываем последнее нарисованное окно, но не удержание прежнего E.
        if (!V.Hit && Action && (WasOpen || V.Window()))
        {
            V.At=std::clamp(V.T,2.4,4.2);
            V.Hit=true;
            BeatSound(true);
        }
        else if (!V.Hit && Before<4.2-1.e-6 && V.T>=4.2-1.e-6) BeatSound(true);
        if (V.T>=5.2-1.e-6)
        {
            V.Answers+=V.Hit;
            ++V.Line;
            V.Interrupt();
            SaveChapters();
        }
        return false; // продолжить Stream, управление и трафик даже на ответе
    }
    if (V.Line==3 && Action && V.Parked && CanPassKey() && B.Record(V.Duet() ? 2:1,true))
    {
        StopRowSound();
        V={};
        SaveChapters();
        return true;
    }
    return false;
}
