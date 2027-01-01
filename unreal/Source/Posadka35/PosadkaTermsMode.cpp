// Отбойник. Отдельное подтверждение, чтобы клавиши из побега или
// повторный выбор пункта не могли вызвать необратимую реакцию героев.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::TickTerms(float Dt)
{
    using S=PosadkaTerms::Scene;
    auto& Q=Motel.Terms;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool A=Key(EKeys::One),B=Key(EKeys::Two),C=Key(EKeys::Three);
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter),Replay=Key(EKeys::R),Read=Key(EKeys::I);
    const bool Single=int(A)+int(B)+int(C)+int(Enter)+int(Back)+int(Read)+int(Replay)+
        int(Key(EKeys::Tab))+int(Key(EKeys::E))==1;
    if (Single && (Read || (Back && Q.Now!=S::Confirm)))
    {
        StopStarlet();
        if (Read) Chapters.Open=true;
        return;
    }
    const auto Old=Q.Now;
    const int Before=Q.BeatIndex;
    if (Single && Replay) Q.Begin(Motel.Clash,Chapters.Book);
    else Q.Advance(VoiceTail.Step(Q.T,Dt),Single ? (A ? 1:B ? 2:C ? 3:0):0,Single && Enter,Single && Back);
    Motel.Clock=Motel.Clash.Clock+Q.Clock;
    Motel.T=Q.T;
    if (!UpdateClashWorld())
    {
        StopStarlet();return;
    }
    if (Q.Now==S::End)
    {
        auto& Journal=Chapters.Book;
        const int Choice=Q.Pick;
        const bool Done=Journal.Page==92 && (Choice==1 || Choice==2) && Journal.Record(Choice,false);
        StopStarlet();
        if (Done) SaveChapters();
        Chapters.Open=true;
        return;
    }
    if ((Replay && Single) || Old!=Q.Now || Before!=Q.BeatIndex) TermsSound();
}
