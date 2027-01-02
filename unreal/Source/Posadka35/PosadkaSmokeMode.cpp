#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaSmokeSound.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSmoke(float Dt)
{
    using PosadkaSmoke::Cue;
    using PosadkaSmoke::Step;
    auto& V=AshYard;
    auto& B=Chapters.Book;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),Press(EKeys::Three),
        Press(EKeys::E),Press(EKeys::R),Press(EKeys::Tab) || Press(EKeys::Enter));
    const bool Phone=B.Page==19,Action=Decision.Use,Repeat=Decision.Retry;
    const bool Leave=Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::F) ||
        Press(EKeys::G) || Press(EKeys::M) || Press(EKeys::I);
    if (IsValid(Car))
    {
        const auto P=Car->GetActorLocation(),F=Car->GetActorForwardVector();
        V.Road(.01*P.X,.01*P.Y,F.X,F.Y,.01*P.Z);
    }
    const bool Usable=IsValid(Car) && V.Ready && V.Parked && !Pursuit.Stars && ChapterRole() &&
        Variant==PosadkaLineup::Torp && !Car->TyreState().Overturned &&
        (Phone ? !Walker && Driver->GetPawn()==Car && CanPassKey():Walker && V.Foot && V.GateM<=20.);
    const bool OnBolt=V.Now==Step::Listen || V.Now==Step::Hold || V.Now==Step::Miss;
    // Карта ставит сопровождение на паузу. Явная отмена возвращает к калитке.
    if (Usable && V.Now==Step::Lead && Press(EKeys::M) && !Press(EKeys::BackSpace)) return false;
    if (Leave || !Usable || Press(EKeys::BackSpace) || (OnBolt && !V.AtGate) ||
        (V.Now==Step::Bag && !V.AtDoor))
    {
        if (V.Now!=Step::Street) StopRowSound();
        V.Cancel();
        return false;
    }
    const bool Time=Dt>0.f && std::isfinite(Dt);
    const double Delta=Time ? std::min(.1,double(Dt)):0.;
    const auto Ring=[&]()
    {
        V.Start(Step::Reply);
        SmokeSound(V.Pick==1 ? Cue::Roma:Cue::Neighbours);
    };
    const auto Accept=[&](int Result)
    {
        if (B.Record(Result,true))
        {
            StopRowSound();
            V={};
            SaveChapters();
        }
        return true;
    };
    if (Phone)
    {
        if (Repeat && (V.Now==Step::Reply || V.Now==Step::Review)) {Ring();return true;}
        if (V.Now==Step::Street && Action)
        {
            V.Start(Step::Call);
            SmokeSound(Cue::Ring);
        }
        else if (V.Now==Step::Call)
        {
            const int Pick=Decision.Pick;
            if (Pick && Pick<=B.OptionsNow().Count()) {V.Pick=Pick;Ring();}
        }
        else if (V.Now==Step::Reply && (V.T+=Delta)>=4.8-1.e-6) V.Start(Step::Review);
        else if (V.Now==Step::Review && Action) return Accept(V.Pick);
        return Press(EKeys::R) && V.Now!=Step::Street;
    }

    const auto OpenLatch=[&](int Result)
    {
        V.Outcome=Result;
        V.Start(Step::Swing);
        SmokeSound(Cue::Signal);
        SaveChapters(); // подтверждённый исход, без долей поворота створки
    };
    const auto Listen=[&]()
    {
        V.Start(Step::Listen);
        SmokeSound(Cue::Signal);
    };
    const bool Help=B.Choice[19]==2;
    switch (V.Now)
    {
    case Step::Street:
        if (V.Safe && V.Bag) {V.Start(Step::Ward);SmokeSound(Cue::Ward);}
        else if (Action && V.AtDoor && !V.Bag && (!V.Outcome || V.Safe))
        {
            V.Start(Step::Bag);
            SmokeSound(Cue::Bag);
        }
        else if (Action && V.AtGate && !V.Safe)
        {
            if (!V.Outcome) Listen();
            else {V.Start(Step::Lead);SmokeSound(Cue::Cough);}
        }
        break;
    case Step::Bag:
        if ((V.T+=Delta)>=1.4-1.e-6)
        {
            V.Bag=true;
            V.Start(Step::Street);
            SaveChapters();
        }
        break;
    case Step::Listen:
        V.T+=Delta;
        if (Action && V.T>=.45-1.e-6) V.Start(Step::Hold);
        break;
    case Step::Hold:
        if (!Time) break;
        // Засчитываем отпускание на последнем показанном зелёном кадре.
        if (!Driver->IsInputKeyDown(EKeys::E))
        {
            if (V.Window(Help)) OpenLatch(V.Bag ? 2:3);
            else V.Start(Step::Miss);
        }
        else if ((V.T+=Delta)>=V.Deadline(Help)-1.e-6) V.Start(Step::Miss);
        break;
    case Step::Miss:
        V.T+=Delta;
        if (Repeat) Listen();
        else if (Decision.Pick==1) OpenLatch(1);
        break;
    case Step::Swing:
        if (V.Blocked) break;
        if ((V.T+=Delta)>=.8-1.e-6) {V.Start(Step::Lead);SmokeSound(Cue::Cough);}
        break;
    case Step::Lead:
        // Не тянуть за героем через весь переулок. За шагом легче следовать, чем за бегом.
        V.Follow(Delta);
        if (V.Safe)
        {
            V.Start(Step::Clear);
            SmokeSound(Cue::Safe);
            SaveChapters();
        }
        else if ((V.T+=Delta)>=1.2 && Action) {V.T=0.;SmokeSound(Cue::Cough);}
        break;
    case Step::Clear:
        if ((V.T+=Delta)>=2.5-1.e-6) V.Start(Step::Street);
        break;
    case Step::Ward:
        if ((V.T+=Delta)>=3.-1.e-6) V.Start(Step::Finish);
        break;
    case Step::Finish:
        if (Action) return Accept(V.Outcome);
        break;
    default: break;
    }
    return Press(EKeys::R) && V.Now!=Step::Street;
}
