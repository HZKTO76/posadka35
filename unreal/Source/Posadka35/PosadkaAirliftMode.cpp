#include "PosadkaMode.h"
#include "PosadkaCar.h"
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
    if (B.Page!=69 || Walker || !IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned ||
        Variant!=PosadkaLineup::Torp || Key(EKeys::F) || Key(EKeys::G) || Key(EKeys::M) ||
        Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::I) || (V.Road() && Key(EKeys::R)))
    {
        if (!V.Active()) return false;
        const bool Road=V.Road();
        Stop();
        // В дороге M и F должны дойти до обычного обработчика управления.
        return !Road || Key(EKeys::I) || Key(EKeys::Tab);
    }
    const bool Tab=Key(EKeys::Tab),Back=Key(EKeys::BackSpace),Replay=Key(EKeys::R),E=Key(EKeys::E);
    const int Keys=int(Key(EKeys::One))+int(Key(EKeys::Two))+int(Key(EKeys::Three));
    const int Digit=Keys>1 ? -1:Key(EKeys::One) ? 1:Key(EKeys::Two) ? 2:Key(EKeys::Three) ? 3:0;
    const auto At=Car->GetActorLocation();
    const double FromYard=X::Distance(false,.01*At.X,.01*At.Y);
    const bool Park=X::Distance(O.Aboard,.01*At.X,.01*At.Y)<=X::Radius && CanPassKey();
    if (!V.Active())
    {
        if (Tab)
        {
            if (!E && !Back && !Keys && !Replay && CanPassKey()) PassKey();
            return true;
        }
        if (Back && O.Active() && !E && !Keys && !Replay && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        if (!ChapterRole() || Back || Replay || Keys) return false;
        // Тихий разговор в салоне начинается после отъезда с базы.
        // После прерывания его можно дослушать и на стоянке у проходной.
        const bool Ride=O.Aboard && !O.Heard && FromYard>=15.;
        if (!Ride && !(Park && E && (!O.Aboard || O.Heard))) return false;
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
    if (Back || !ChapterRole() || (V.Now==P::Board && !Park)) {Stop();return true;}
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
    const bool Reset=Replay && !Tab && !E && !Keys;
    const auto Was=V.Now;
    const bool Accept=V.Ready() && E && !Replay && !Tab && !Keys;
    if (Reset)
    {
        StopAirliftSound();
        V.Begin(B,{true,true});
    }
    else if (!Accept) V.Advance(Dt,Replay ? 0:Digit,!Replay && E,!Replay && Tab);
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
