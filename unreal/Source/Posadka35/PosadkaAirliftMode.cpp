#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickAirlift(float Dt)
{
    namespace X=PosadkaAirlift;
    using P=X::Phase;
    auto& V=Motel.Airlift;
    auto& B=Chapters.Book;
    auto& O=AirliftOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Stop=[&]()
    {
        if (V.Road()) {StopAirliftSound();V={};}
        else StopStarlet();
    };
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter);
    const int Exit=int(Key(EKeys::F))+int(Key(EKeys::G))+int(Key(EKeys::M))+
        int(Key(EKeys::F6))+int(Key(EKeys::PageDown))+int(Key(EKeys::I));
    const int Other=Exit+int(Back)+int(Enter);
    const PosadkaChapters::EarlyChoice Controls(Key(EKeys::One),Key(EKeys::Two),Key(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Other!=0,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || Other>1;
    if (B.Page!=69 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || (Exit && !Conflict) || (V.Road() && Controls.Retry))
    {
        if (!V.Active()) return false;
        const bool Road=V.Road();
        Stop();
        // В дороге M и F должны дойти до обычного обработчика управления.
        return !Road || Key(EKeys::I) || Key(EKeys::Tab);
    }
    const auto At=Car->GetActorLocation();
    const double FromYard=X::Distance(false,.01*At.X,.01*At.Y);
    const bool Park=X::Distance(O.Aboard,.01*At.X,.01*At.Y)<=X::Radius && CanPassKey();
    if (!V.Active())
    {
        if (Conflict) return true;
        if (Controls.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        if (Back && O.Active() && ChapterRole() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        if (!ChapterRole() || Back || Enter || Controls.Retry || Controls.Pick) return false;
        // Тихий разговор в салоне начинается после отъезда с базы.
        // После прерывания его можно дослушать и на стоянке у проходной.
        const bool Ride=O.Aboard && !O.Heard && FromYard>=15.;
        if (!Ride && !(Park && Controls.Use && (!O.Aboard || O.Heard))) return false;
        V.Begin(B,O);
        if (V.Road())
        {
            AirliftSound();
            return true;
        }
        Motel.Number=69;Motel.Now=PosadkaStarlet::Step::Bed;Motel.T=Motel.Clock=0.;
        bAirliftMissing=!StartStarlet();
        if (bAirliftMissing) StopStarlet();
        else AirliftSound();
        return true;
    }
    if ((Back && !Conflict) || !ChapterRole() || (V.Now==P::Board && !Park)) {Stop();return true;}
    if (V.Road())
    {
        V.Advance(Dt,0,false);
        if (!V.Active())
        {
            StopAirliftSound();
            O=V.Progress();V={};SaveChapters();
        }
        return true;
    }
    const bool Reset=Controls.Retry;
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Controls.Use;
    if (Reset)
    {
        StopAirliftSound();
        V.Begin(B,{true,true});
    }
    else if (!Accept) V.Advance(Dt,Controls.Pick,Controls.Use,Controls.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        B.FlightStub=O.Copy;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O)
    {
        O=V.Progress();SaveChapters();
    }
    if (V.Now!=Was || Reset)
    {
        if (V.Parts() || V.Now==P::Sweep) AirliftSound();
        else StopAirliftSound();
    }
    return true;
}
