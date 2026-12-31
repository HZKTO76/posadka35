#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickCinema(float Dt)
{
    using P=PosadkaCinema::Phase;
    auto& V=Motel.Cinema;
    auto& B=Chapters.Book;
    auto& O=CinemaOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=64 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::F) || Key(EKeys::G) ||
        Key(EKeys::M) || Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Key(EKeys::Tab),Back=Key(EKeys::BackSpace),Replay=Key(EKeys::R),E=Key(EKeys::E);
    const int Keys=int(Key(EKeys::One))+int(Key(EKeys::Two))+int(Key(EKeys::Three));
    const int Digit=Keys>1 ? -1:Key(EKeys::One) ? 1:Key(EKeys::Two) ? 2:Key(EKeys::Three) ? 3:0;
    const bool Utug=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Tab)
        {
            if (!E && !Keys && !Back) PassKey();
            return true;
        }
        if (Back && O.Active() && !E && !Keys) {O={};SaveChapters();return true;}
        const auto At=Car->GetActorLocation();
        if (!E || Back || Keys || !(PosadkaCinema::Distance(.01*At.X,.01*At.Y)<=PosadkaCinema::Radius))
            return false;
        Motel={};Motel.Number=64;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O,Utug);
        bCinemaMissing=!StartStarlet();
        if (bCinemaMissing) StopStarlet();
        else if (V.Audible()) CinemaSound();
        return true;
    }
    if (Back) {StopStarlet();return true;}
    const bool Reset=Replay && !Tab && !E && !Keys;
    const auto Was=V.Now;
    const bool Heard=V.Hit;
    const bool Accept=V.Ready() && E && !Tab && !Keys && !Replay;
    if (Reset)
    {
        StopCinemaSound();
        V.Begin(B,{},Utug);
    }
    else if (!Accept) V.Advance(Dt,Replay ? 0:Digit,!Replay && E,!Replay && Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(1,true))
    {
        B.CinemaCopy=O.Pick;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O && (V.Progress().Active() || O.Active()))
    {
        O=V.Progress();SaveChapters();
    }
    // Одна непрерывная прокрутка. Звуковая очередь меняется ровно на срезе,
    // не на границе реплики мэра и не при каждом обновлении кадра.
    if (V.Now!=Was || Reset || (V.Now==P::Play && V.Hit!=Heard))
    {
        if (V.Audible() || V.Now==P::Play) CinemaSound();
        else StopCinemaSound();
    }
    return true;
}
