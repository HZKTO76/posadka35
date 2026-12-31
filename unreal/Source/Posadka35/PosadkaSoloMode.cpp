#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSolo(float Dt)
{
    namespace X=PosadkaSolo;
    auto& V=Motel.Solo;
    auto& B=Chapters.Book;
    auto& O=SoloOrder;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=63 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I) || (V.Active() && !ChapterRole()))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const int Keys=int(Hit(EKeys::One))+int(Hit(EKeys::Two))+int(Hit(EKeys::Three));
    const bool Mic=Tab && !Back && !Replay && !Keys && !Hit(EKeys::E);
    const bool Act=Hit(EKeys::E) && !Tab && !Back && !Replay && !Keys;
    const int Pick=Keys!=1 || Hit(EKeys::E) || Tab ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:3;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Tab)
        {
            if (Mic) PassKey();
            return true;
        }
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        const auto At=Car->GetActorLocation();
        if (!Act || !ChapterRole() || !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=63;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bSoloMissing=!StartStarlet();
        if (bSoloMissing) StopStarlet();
        else if (V.Audible()) SoloSound();
        return true;
    }
    if (Back) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay && !Tab)
    {
        StopSoloSound();
        V.Begin(B,{});
    }
    // Не превращать одновременное нажатие E и Tab в пропуск кадра без ввода.
    else if (Was==X::Phase::Live && !Replay) V.Advance(Dt,Keys,Hit(EKeys::E),Tab);
    else if (!Accept) V.Advance(Dt,Pick,Act,Mic);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Passed && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.SharedMic=V.Shared;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || (Replay && !Tab))
    {
        if (V.Audible() || V.Now==X::Phase::Live) SoloSound();
        else StopSoloSound();
    }
    return true;
}
