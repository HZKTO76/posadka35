#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickHeir(float Dt)
{
    using namespace PosadkaHeir;
    auto& V=Motel.Heir;
    auto& B=Chapters.Book;
    auto& O=HeirOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (Walker || !ChapterRole() || Pursuit.Stars || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Car->TyreState().Overturned || Key(EKeys::Tab) || Key(EKeys::M) || Key(EKeys::I) || Key(EKeys::F))
        HeirBump.Left=0.;
    else
    {
        const auto Pos=Car->GetActorLocation();
        HeirBump.Step(Dt,.01*Pos.X,.01*Pos.Y,.01*Car->GetVelocity().X);
    }
    if (B.Page!=65 || !IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned ||
        Variant!=PosadkaLineup::Torp || Key(EKeys::F) || Key(EKeys::G) || Key(EKeys::M) ||
        Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Key(EKeys::Tab),Back=Key(EKeys::BackSpace),Replay=Key(EKeys::R),E=Key(EKeys::E);
    const int Keys=int(Key(EKeys::One))+int(Key(EKeys::Two))+int(Key(EKeys::Three));
    const int Digit=Keys>1 ? -1:Key(EKeys::One) ? 1:Key(EKeys::Two) ? 2:Key(EKeys::Three) ? 3:0;
    if (!Walker && !V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Tab)
        {
            if (!E && !Back && !Keys) PassKey();
            return true;
        }
        if (Back && O.Active() && !E && !Keys) {O={};SaveChapters();return true;}
        return false;
    }
    if (!IsValid(Walker) || !ChapterRole() || Back)
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    if (!V.Active())
    {
        if (!E || !CanEnterStarlet()) return false;
        const auto At=Car->GetActorLocation(),FootAt=Walker->GetActorLocation();
        if (!(PosadkaHeir::Distance(.01*At.X,.01*At.Y)<=Radius && AtBank(.01*FootAt.X,.01*FootAt.Y)))
            return false;
        // Не отдаём Tab обработчику смены героя вместе с попыткой начать разговор.
        if (Replay || Tab || Keys) return true;
        Motel={};Motel.Number=65;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bHeirMissing=!StartStarlet();
        if (bHeirMissing) StopStarlet();
        else if (V.Audible()) HeirSound();
        return true;
    }
    const bool Reset=Replay && !Tab && !E && !Keys;
    const auto Was=V.Now;
    const bool Rewound=V.Hit;
    const bool Accept=V.Ready() && E && !Replay && !Tab && !Keys;
    if (Reset)
    {
        StopHeirSound();
        V.Begin(B,{});
    }
    else if (!Accept) V.Advance(Dt,Replay ? 0:Digit,!Replay && E,!Replay && Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O && (V.Progress().Active() || O.Active()))
    {
        O=V.Progress();SaveChapters();
    }
    if (V.Now!=Was || Reset || (V.Now==Phase::Play && V.Hit!=Rewound))
    {
        if (V.Audible() || V.Now==Phase::Play) HeirSound();
        else StopHeirSound();
    }
    return true;
}
