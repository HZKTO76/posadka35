#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaWharfRoad.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickPrice(float Dt)
{
    auto& B=Chapters.Book;
    auto& V=Motel.Price;
    auto& O=PriceOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Key(EKeys::BackSpace);
    const int Exit=int(Key(EKeys::I))+int(Key(EKeys::F))+int(Key(EKeys::G))+
        int(Key(EKeys::M))+int(Key(EKeys::PageDown))+int(Key(EKeys::F6));
    const int Other=Exit+int(Back)+int(Key(EKeys::Enter));
    const PosadkaChapters::EarlyChoice Keys(Key(EKeys::One),Key(EKeys::Two),Key(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Other!=0,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Keys.Conflict || Other>1;
    if (B.Page!=84 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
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
        if (Back && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (!Keys.Use || !ChapterRole() || !CanPassKey() ||
            !(PosadkaWharf::Distance(.01*At.X,.01*At.Y)<=PosadkaWharf::Radius)) return false;
        Motel={};Motel.Number=84;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bPriceMissing=!StartStarlet();
        if (bPriceMissing) StopStarlet();
        else if (V.HasSound()) PriceSound();
        return true;
    }
    if (!ChapterRole() || (Back && !Conflict)) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Keys.Retry && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const bool Marked=V.Matched,Repeated=V.Repeated;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Keys.Use;
    if (Keys.Retry) {StopPriceSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,Keys.Pick,Keys.Use,Keys.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (!Marked && V.Matched) PriceClick();
    if (Accept && V.Progress()==O && O.Valid(B) && O.Heard && O.Pick && B.Record(O.Pick,true))
    {
        B.PortWitness=O.Matched;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    // Пишем контрольную точку до запуска следующей очереди звука.
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if ((V.Now!=Was || Keys.Retry || V.Repeated!=Repeated || V.WashCycle()!=Wash) && V.HasSound())
        PriceSound();
    return true;
}
