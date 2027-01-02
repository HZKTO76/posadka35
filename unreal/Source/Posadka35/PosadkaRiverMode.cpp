#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "PosadkaRiverSound.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickRiver(float Dt)
{
    using PosadkaRiver::Beat;
    using PosadkaRiver::Cue;
    auto& V=River;
    auto& B=Chapters.Book;
    const int N=B.Page;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool BusPage=N==15,LockerPage=N==16;
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Single=!Press(EKeys::Enter) && !Press(EKeys::I);
    const bool Action=Single && Decision.Use,Again=Press(EKeys::R),Switch=Press(EKeys::Tab);
    const bool Leave=Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::F) ||
        Press(EKeys::G) || Press(EKeys::M) || Switch || Press(EKeys::BackSpace);
    const bool Road=IsValid(Car) && !Pursuit.Stars && !Car->TyreState().Overturned &&
        Variant==PosadkaLineup::Torp && ChapterRole();
    const bool At=BusPage ? !Walker && CanPassKey() && Driver->GetPawn()==Car &&
        ((V.Ready && V.Stopped) || (V.EndM>=0. && V.EndM<=12.)):
        Walker && V.Ready && V.EndM>=0. && V.EndM<=32. && (LockerPage ? V.NearDoor:V.AtRamp);
    if (!Road || Leave || !At)
    {
        if (V.Open()) StopRowSound();
        V.Start(Beat::Street);
        return false;
    }
    const auto Start=[&](Beat Phase)
    {
        V.Start(Phase);
        if (Phase==Beat::Battery) RiverSound(Cue::Weak);
        if (Phase==Beat::Call) RiverSound(Cue::Warning);
        if (Phase==Beat::Locker) RiverSound(Cue::Locker);
        if (Phase==Beat::Ramp) RiverSound(Cue::Ambush);
    };
    if (!V.Open())
    {
        if (Again) return false;
        if (Single && BusPage && V.Stopped && Decision.Pick==3 && B.Extra(11))
        {
            Start(Beat::Call);
            return true;
        }
        if (!Action) return false;
        Start(BusPage ? (V.Stopped ? Beat::Battery:Beat::Bypass):
            LockerPage ? Beat::Locker:Beat::Ramp);
        return true;
    }
    if (Again)
    {
        StopRowSound();
        Start(BusPage ? (V.Stopped ? (V.Pick==3 || V.Now==Beat::Call ? Beat::Call:Beat::Battery):Beat::Bypass):
            LockerPage ? Beat::Locker:Beat::Ramp);
        return true;
    }
    if (V.Now==Beat::Review)
    {
        if (Action && B.Record(V.Pick,true))
        {
            V.Start(Beat::Street);
            SaveChapters();
        }
        return true;
    }
    if (V.Retry) return true; // Зафиксировать причину отказа до повтора.
    if (!std::isfinite(Dt) || !(Dt>0.f)) return true;
    const double Old=V.T;
    V.T+=std::min(.1,double(Dt));
    const auto Cross=[&](double AtTime){return Old<AtTime-1.e-6 && V.T>=AtTime-1.e-6;};
    const auto Lit=[&](double A,double Z)
    {
        return V.Inside(Old,A,Z) || V.Inside(V.T,A,Z);
    };
    if (V.Now==Beat::Battery)
    {
        // Первое E подводит провода. Стартер — только новое нажатие.
        if (V.Moving)
        {
            if (V.T>=2.4-1.e-6) V.Finish(1);
            return true;
        }
        if (!V.WasDown && Cross(1.22)) RiverSound(Cue::Cable);
        if (!V.WasDown)
        {
            if (Action && V.T>=1.72-1.e-6) {V.WasDown=true;V.T=0.;}
            return true;
        }
        if (!Driver->IsInputKeyDown(EKeys::E))
        {
            if (Lit(1.1,1.85)) {V.Moving=true;V.T=0.;RiverSound(Cue::Start);}
            else V.Retry=true;
        }
        else if (V.T>=1.85-1.e-6) V.Retry=true;
    }
    else if (V.Now==Beat::Call && Cross(2.7)) V.Finish(3);
    else if (V.Now==Beat::Bypass && Cross(1.4)) V.Finish(2);
    else if (V.Now==Beat::Locker)
    {
        if (Cross(1.)) RiverSound(Cue::Keys);
        const double Warn=V.Notice(B);
        if (Cross(Warn) && V.Heard(B)) RiverSound(Cue::Warning);
        if (Action && Lit(Warn,3.65) && V.Count<2)
        {
            V.Knock(V.T);
            RiverSound(Cue::Tap);
        }
        if (Cross(4.85)) V.Finish(V.Count==2 ? 2:1);
    }
    else if (V.Now==Beat::Ramp)
    {
        if (!V.Moving && Action && Lit(1.,1.+V.Span(B))) {V.Moving=true;V.FirstTap=V.T;}
        if (Cross(3.8)) V.Finish(V.Moving ? 1:2);
    }
    return true;
}
