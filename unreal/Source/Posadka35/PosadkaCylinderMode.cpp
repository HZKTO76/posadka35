#include "PosadkaMode.h"
#include "PosadkaCar.h"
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
    const auto Quiet=[&](){V.Playing=Event::None;V.Left=0.;StopCylinderSound();};
    if (!IsValid(Car) || Walker) return false;
    const auto P=Car->GetActorLocation();
    const X::Point At{.01*P.X,.01*P.Y};
    const bool AtHotel=X::Gap(At)<=X::Radius,Park=CanPassKey();
    const bool Busy=V.Running() || CylinderOwn;
    const bool Locked=Busy || V.Desk;
    if (V.Left>0. && std::isfinite(Dt) && Dt>0.)
    {
        const float Step=V.Playing==Event::Song ? VoiceTail.Step(.001*X::DurationMs-V.Left,Dt):Dt;
        V.Left=std::max(0.,V.Left-Step);
    }
    if (Hit(EKeys::R) || Hit(EKeys::PageDown) || P.Z<-3000.)
    {
        if (CylinderOwn && Pursuit.Stars && P.Z>=-3000.)
        {
            // На крыше нельзя оторваться. Штатный R поднимает только прокат
            // здесь же, без поездки к отелю, зачёта круга и сброса звёзд.
            if (Hit(EKeys::R) && Car->TyreState().Overturned)
            {
                V.Abort();Quiet();Car->Repair();
            }
            return true;
        }
        Quiet();V={};
        if (CylinderOwn) {ReturnCylinder();return true;}
        return false;
    }
    if (Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::Tab))
    {
        if (Locked) return true;
        if (V.Left>0.) Quiet();
        return false;
    }
    if (Hit(EKeys::M)) {Quiet();return false;}
    if (Hit(EKeys::I)) return Locked || O.Active();
    const bool Back=Hit(EKeys::BackSpace);
    if (Pursuit.Stars || Car->TyreState().Overturned)
    {
        if (V.Running()) {V.Abort();Quiet();}
        if (V.Desk) {V={};Quiet();}
        return false;
    }
    if (!ChapterRole() || Variant!=(CylinderOwn ? PosadkaLineup::Troyka:PosadkaLineup::Torp)) return false;
    const int Buttons=int(Hit(EKeys::One))+int(Hit(EKeys::Two))+int(Hit(EKeys::Three));
    const int Key=Buttons!=1 || Hit(EKeys::E) ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:3;
    const bool Act=Hit(EKeys::E) && !Buttons;
    if (Back && (Locked || O.Active()))
    {
        if (V.Running()) {Quiet();V.Abort();return true;}
        if (CylinderOwn)
        {
            if (AtHotel && Park && ReturnCylinder()) {Quiet();V={};}
            return true;
        }
        if (V.Shot) {V.Shot=0;Quiet();}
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
        if (!V.Running()) {Tell(Event::Bad);return false;}
        if (V.Seen!=Before) CylinderSound(V.LastCue==Cue::Kept ? Event::Kept:Event::Missed);
        if (V.Finish() && AtHotel && Park && Act)
        {
            if (CylinderOwn && !ReturnCylinder()) return true;
            const bool Whole=V.Good==7,Blank=!O.Active() && !V.Good;
            if (V.Park(At,O))
            {
                V.Desk=true;V.Blooper=Blank;Tell(Whole ? Event::Whole:Event::Done);SaveChapters();
            }
            return true;
        }
        return false;
    }
    if (CylinderOwn)
    {
        if (Act && AtHotel && Park && ReturnCylinder()) {V={};Quiet();V.Desk=true;return true;}
        return false;
    }
    if (!AtHotel || !Park)
    {
        if (V.Desk) {V={};Quiet();}
        return false;
    }
    if (!V.Desk)
    {
        if (Back || !Act) return false;
        V={};V.Desk=true;Tell(Event::Intro);return true;
    }
    if (V.Left>0.) return Act || Key;
    if (V.Playing==Event::Intro && B.SuiteKnock) {Tell(Event::Song);return true;}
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
