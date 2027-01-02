#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSuite(float Dt)
{
    namespace X=PosadkaSuite;
    auto& V=Motel.Suite;
    auto& B=Chapters.Book;
    auto& O=SuiteOrder;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=60 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Hit(EKeys::F) || Hit(EKeys::G) ||
        Hit(EKeys::M) || Hit(EKeys::F6) || Hit(EKeys::PageDown) || Hit(EKeys::I))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    const bool Back=Hit(EKeys::BackSpace),Enter=Hit(EKeys::Enter);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Enter || Back,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    const bool Tab=Controls.Transfer,Act=Controls.Use,Replay=Controls.Retry;
    const int Pick=Controls.Pick==3 ? 0:Controls.Pick;
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Conflict) return true;
        if (Tab)
        {
            if (PassKey() && O.Active())
            {
                O.Swapped=O.Utug==(Story.Lead==PosadkaStory::Hero::Utyug);
                SaveChapters();
            }
            return true;
        }
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        const auto P=Car->GetActorLocation();
        if (!Act || !(X::Distance(.01*P.X,.01*P.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=60;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O,Friend);
        bSuiteMissing=!StartStarlet();
        if (bSuiteMissing) StopStarlet();
        else if (V.Audible()) SuiteSound();
        return true;
    }
    if (Back && !Conflict) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay)
    {
        StopSuiteSound();
        V.Begin(B,{},Friend);
    }
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab,VoiceTail.Held>0.);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Reply && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.SuiteKnock=V.Helped;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || Replay)
    {
        if (V.Audible()) SuiteSound();
        else StopSuiteSound();
    }
    return true;
}
