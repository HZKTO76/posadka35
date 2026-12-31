#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickEight(float Dt)
{
    namespace X=PosadkaEight;
    auto& V=Motel.Eight;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Tab=Hit(EKeys::Tab),Back=Hit(EKeys::BackSpace),Replay=Hit(EKeys::R);
    const bool Act=!Tab && Hit(EKeys::E);
    if (B.Page!=57 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (V.Active()) {StopStarlet();return true;}
        return false;
    }
    if (!V.Active())
    {
        if (Back && EightOrder.Active() && CanPassKey()) {EightOrder={};SaveChapters();return true;}
        if (Tab) return false;
        const auto Parking=Car->GetActorLocation();
        if (!Act || Replay || !ChapterRole() || !CanPassKey() ||
            !(X::Distance(.01*Parking.X,.01*Parking.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=57;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,EightOrder);
        bEightMissing=!StartStarlet();
        if (bEightMissing) StopStarlet();
        else if (V.Audible()) EightSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const int Previous=V.Serial,Bar=V.Bar;
    const int Pick=Tab ? 0:Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const bool Accept=V.Ready() && Act && !Pick && !Replay;
    const auto Was=V.Now;
    if (Replay) {StopEightSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Pick,Act);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Progress()==EightOrder && B.Record(V.Pick,true))
    {
        StopStarlet();EightOrder={};SaveChapters();
        return true;
    }
    if (V.Progress()!=EightOrder)
    {
        EightOrder=V.Progress();
        SaveChapters();
    }
    if (V.Now!=Was || Bar!=V.Bar || Replay)
    {
        if (V.Audible()) EightSound();
        else StopEightSound();
    }
    if (!Replay && Previous!=V.Serial) EightTap(V.Last,V.Good);
    return true;
}
