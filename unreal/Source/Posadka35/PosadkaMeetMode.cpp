#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickMeet(float Dt)
{
    using namespace PosadkaMeet;
    auto& V=Motel.Meet;
    auto& B=Chapters.Book;
    auto& O=MeetOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=67 || Walker || !IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned ||
        Variant!=PosadkaLineup::Torp || Key(EKeys::F) || Key(EKeys::G) || Key(EKeys::M) ||
        Key(EKeys::F6) || Key(EKeys::PageDown) || Key(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Tab=Key(EKeys::Tab),Back=Key(EKeys::BackSpace),Replay=Key(EKeys::R),E=Key(EKeys::E);
    const int Keys=int(Key(EKeys::One))+int(Key(EKeys::Two))+int(Key(EKeys::Three));
    const int Digit=Keys>1 ? -1:Key(EKeys::One) ? 1:Key(EKeys::Two) ? 2:Key(EKeys::Three) ? 3:0;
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
        if (!E || !ChapterRole() || !CanPassKey()) return false;
        const auto At=Car->GetActorLocation();
        if (!(PosadkaMeet::Distance(.01*At.X,.01*At.Y)<=Radius)) return false;
        if (Back || Replay || Keys) return true;
        Motel={};Motel.Number=67;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bMeetMissing=!StartStarlet();
        if (bMeetMissing) StopStarlet();
        else if (V.Audible()) MeetSound();
        return true;
    }
    if (Back || !ChapterRole()) {StopStarlet();return true;}
    const bool Reset=Replay && !Tab && !E && !Keys;
    const auto Was=V.Now;
    const int Setpoint=V.Target;
    const bool Accept=V.Ready() && E && !Replay && !Tab && !Keys;
    if (Reset)
    {
        StopMeetSound();
        V.Begin(B,{});
    }
    else if (!Accept) V.Advance(Dt,Replay ? 0:Digit,!Replay && E,!Replay && Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O)
    {
        O=V.Progress();SaveChapters();
    }
    const bool Valve=V.Now==Phase::Dial && V.Target!=Setpoint;
    if (V.Now!=Was || Reset || Valve)
    {
        if (V.Audible() || Valve) MeetSound();
        else StopMeetSound();
    }
    return true;
}
