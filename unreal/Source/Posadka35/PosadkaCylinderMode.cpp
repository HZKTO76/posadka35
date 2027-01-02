#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickCylinder(float Dt)
{
    namespace X=PosadkaCylinder;
    using X::Event;
    using X::Cue;
    auto& V=CylinderRun;
    auto& O=CylinderOrder;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Tell=[&](Event E)
    {
        V.Playing=E;V.Left=.001*X::DurationMs;
        CylinderSound(E);
    };
    const auto Quiet=[&]()
    {
        V.Playing=Event::None;V.Left=0.;V.BadPending=false;StopCylinderSound();
    };
    if (!IsValid(Car) || Walker) return false;
    const auto P=Car->GetActorLocation();
    const X::Point At{.01*P.X,.01*P.Y};
    const bool AtHotel=X::Gap(At)<=X::Radius,Park=CanPassKey();
    const bool Locked=V.Running() || CylinderOwn || V.Desk;
    const bool Back=Hit(EKeys::BackSpace),Map=Hit(EKeys::M),Journal=Hit(EKeys::I);
    const bool Reset=Hit(EKeys::PageDown);
    const int Exit=int(Hit(EKeys::F))+int(Hit(EKeys::G))+int(Hit(EKeys::F6));
    const int Other=int(Back)+int(Map)+int(Journal)+int(Reset)+int(Hit(EKeys::Enter))+Exit;
    const PosadkaChapters::EarlyChoice Keys(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Other!=0,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Keys.Conflict || Other>1;
    const bool Act=Keys.Use;
    const int Key=Keys.Pick;
    if (V.Left>0. && std::isfinite(Dt) && Dt>0.)
    {
        const float Step=VoiceTail.Step(.001*X::DurationMs-V.Left,Dt);
        V.Left=std::max(0.,V.Left-Step);
    }
    // Прокат и исходная машина меняются только после согласия контроллера.
    // При отказе можно повторить команду, не потеряв последний кадр круга.
    const auto GiveBack=[&]()
    {
        V.ReturnFailed=!ReturnCylinder();
        return !V.ReturnFailed;
    };
    if (Keys.Retry || (!Conflict && Reset) || P.Z<-3000.)
    {
        if (CylinderOwn && Pursuit.Stars && P.Z>=-3000.)
        {
            // На крыше нельзя оторваться. Штатный R поднимает только прокат
            // здесь же, без поездки к отелю, зачёта круга и сброса звёзд.
            if (V.Running() || V.Left>0.) {V.Abort();Quiet();}
            if (Keys.Retry && Car->TyreState().Overturned) Car->Repair();
            return true;
        }
        const bool Lease=CylinderOwn!=nullptr;
        if (Lease && !GiveBack()) return true;
        Quiet();V={};
        return Lease;
    }
    const bool Block=Conflict || (Locked && (Exit || Keys.Transfer)) || (Journal && (Locked || O.Active()));
    if (Pursuit.Stars || Car->TyreState().Overturned)
    {
        if (V.Running() || V.Desk || V.Left>0.) {V.Abort();Quiet();}
        return Block;
    }
    if (!Block && (Exit || Keys.Transfer || Map || Journal))
    {
        if (V.Left>0.) Quiet();
        return false;
    }
    if (!ChapterRole() || Variant!=(CylinderOwn ? PosadkaLineup::Troyka:PosadkaLineup::Torp)) return Block;
    if (!Block && Back && (Locked || O.Active()))
    {
        if (V.Running()) {Quiet();V.Abort();return true;}
        if (CylinderOwn)
        {
            if (AtHotel && Park && GiveBack()) {Quiet();V={};}
            return true;
        }
        if (V.Shot)
        {
            if (V.Left>0.) {V.Reconsider=true;return true;}
            V.Shot=0;V.Reconsider=false;Quiet();
        }
        else if (V.Compare) V.Compare=false;
        else if (V.Desk) {Quiet();V={};}
        else if (Park) {O={};SaveChapters();}
        return true;
    }
    if (V.Running())
    {
        const int Before=V.Seen;
        const auto Velocity=Car->GetVelocity(),Forward=Car->GetActorForwardVector();
        const double Kmh=.036*(Velocity.X*Forward.X+Velocity.Y*Forward.Y);
        V.Observe(Dt,At,Kmh,Act);
        if (!V.Running())
        {
            if (!V.BadPending) Tell(Event::Bad);
            return Block;
        }
        if (V.Seen!=Before) CylinderSound(V.LastCue==Cue::Kept ? Event::Kept:Event::Missed);
        if (V.Finish() && AtHotel && Park && Act)
        {
            if (CylinderOwn && !GiveBack()) return true;
            const bool Whole=V.Good==7,Blank=!O.Active() && !V.Good;
            if (V.Park(At,O))
            {
                V.Desk=true;V.Blooper=Blank;Tell(Whole ? Event::Whole:Event::Done);SaveChapters();
            }
            return true;
        }
        return Block;
    }
    if (V.BadPending && V.Left<=0.) {V.BadPending=false;Tell(Event::Bad);}
    if (!V.Desk && V.Left>0.) return Block || Act;
    if (CylinderOwn)
    {
        if (Act && AtHotel && Park)
        {
            if (GiveBack()) {V={};Quiet();V.Desk=true;}
            return true;
        }
        return Block;
    }
    if (!AtHotel || !Park)
    {
        if (V.Desk) {V={};Quiet();}
        return Block;
    }
    if (!V.Desk)
    {
        if (Back || !Act) return Block;
        V={};V.Desk=true;Tell(Event::Intro);return true;
    }
    if (V.Left>0.) return Block || Act || Key;
    if (V.Playing==Event::Intro && B.SuiteKnock) {Tell(Event::Song);return true;}
    if (V.Reconsider) {V.Shot=0;V.Reconsider=false;Quiet();return true;}
    if (Block) return true;
    if (V.Shot)
    {
        if (Act && O.Both() && B.Record(V.Shot,true))
        {
            B.FullReel=O.Mask(V.Shot)==7;
            Quiet();O={};V={};SaveChapters();return true;
        }
        return false;
    }
    if (!Key) return false;
    if (V.Compare && O.Both())
    {
        if (Key<=2) {V.Shot=Key;Tell(Key==1 ? Event::Clip:Event::Vintage);}
        return true;
    }
    if (Key==3) {V.Compare=O.Both();return true;}
    if (Key==2 && !RentCylinder()) {V.Failed=true;return true;}
    V.Start(Key,At);Tell(Key==1 ? Event::Own:Event::Rent);
    return true;
}
