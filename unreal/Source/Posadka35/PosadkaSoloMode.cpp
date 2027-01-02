#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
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
    const bool Back=Hit(EKeys::BackSpace),Enter=Hit(EKeys::Enter);
    const bool Beat=Hit(EKeys::E),Mic=Hit(EKeys::Tab),Restart=Hit(EKeys::R);
    const bool One=Hit(EKeys::One),Two=Hit(EKeys::Two),Three=Hit(EKeys::Three);
    const PosadkaChapters::EarlyChoice Controls(One,Two,Three,Beat,Restart,Enter || Back,{.Tab=Mic});
    const bool Conflict=Controls.Conflict || (Back && Enter);
    const bool Tab=Controls.Transfer,Act=Controls.Use,Replay=Controls.Retry;
    const int Pick=Controls.Pick;
    if (!V.Active())
    {
        if (Replay || !CanPassKey()) return false;
        if (Conflict) return true;
        if (Tab)
        {
            PassKey();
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
    if (Back && !Conflict) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay)
    {
        StopSoloSound();
        V.Begin(B,{});
    }
    // На сцене E+Tab и удар с цифрой считаются промахом. Смешанная
    // команда с R, Backspace или Enter только продвигает часы музыки.
    else if (Was==X::Phase::Live && !Back && !Enter && !Restart)
        V.Advance(Dt,int(One)+int(Two)+int(Three),Beat,Mic);
    else if (!Accept) V.Advance(Dt,Pick,Act,Tab);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Pick && V.Passed && V.Progress()==O && O.Valid(B) && B.Record(V.Pick,true))
    {
        B.SharedMic=V.Shared;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || Replay)
    {
        if (V.Audible() || V.Now==X::Phase::Live) SoloSound();
        else StopSoloSound();
    }
    return true;
}
