#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBackwater(float Dt)
{
    namespace X=PosadkaBackwater;
    auto& B=Chapters.Book;
    auto& V=Motel.Backwater;
    auto& O=BackwaterOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const auto Digit=[&](const FKey& K)
    {
        return Key(K) || (V.Now==X::Phase::Level && Driver->IsInputKeyDown(K));
    };
    const bool Back=Key(EKeys::BackSpace);
    const int Exit=int(Key(EKeys::I))+int(Key(EKeys::F))+int(Key(EKeys::G))+
        int(Key(EKeys::M))+int(Key(EKeys::PageDown))+int(Key(EKeys::F6));
    const int Other=Exit+int(Back)+int(Key(EKeys::Enter));
    const PosadkaChapters::EarlyChoice Keys(Digit(EKeys::One),Digit(EKeys::Two),Digit(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Other!=0,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Keys.Conflict || Other>1;
    if (B.Page!=74 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || (Exit && !Conflict))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    if (!V.Active())
    {
        if (Conflict) return true;
        if (Keys.Transfer)
        {
            if (CanPassKey()) PassKey();
            return true;
        }
        if (Back && O.Active() && ChapterRole() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (!Keys.Use || !ChapterRole() || !CanPassKey() ||
            !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=74;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bBackwaterMissing=!StartStarlet();
        if (bBackwaterMissing) StopStarlet();
        else if (V.HasSound()) BackwaterSound();
        return true;
    }
    if ((Back && !Conflict) || !ChapterRole()) {StopStarlet();return true;}
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    const auto Was=V.Now;
    const bool Buckled=V.Braced;
    const bool Accept=V.Ready() && Keys.Use;
    if (Keys.Retry) {StopBackwaterSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Keys.Pick,Keys.Use,Keys.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (!Buckled && V.Braced) BackwaterBelt();
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        StopStarlet();O={};SaveChapters();
        return true;
    }
    // На естественной паузе не обрезаем последнюю фразу. Очередь доиграет
    // сама через StopDelayed. Прерывание, повтор и выход останавливают её явно.
    if ((V.Now!=Was || Keys.Retry) && V.HasSound()) BackwaterSound();
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    return true;
}
