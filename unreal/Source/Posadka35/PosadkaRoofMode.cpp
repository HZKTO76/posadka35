#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickRoof(float Dt)
{
    auto& B=Chapters.Book;
    auto& V=Motel.Roof;
    auto& O=RoofOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=86 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return B.Page==86 && Key(EKeys::Tab) && (Key(EKeys::M) ||
            Key(EKeys::I) || Key(EKeys::G) || Key(EKeys::E) || Key(EKeys::BackSpace) ||
            Key(EKeys::One) || Key(EKeys::Two) || Key(EKeys::Three));
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Back && !Tab && !R && !N;
    const bool Pass=Tab && !Back && !E && !R && !N;
    const bool Replay=R && !Back && !Tab && !E && !N;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Pass && CanPassKey() && PassKey() && O.Active())
            {
                O.Partner=Story.Lead==PosadkaStory::Hero::Utyug;
                SaveChapters();
            }
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (Back || !Act || !ChapterRole() || !CanPassKey() ||
            !(PosadkaGrace::Distance(.01*At.X,.01*At.Y)<=PosadkaGrace::Radius)) return false;
        Motel={};Motel.Number=86;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O,Story.Lead==PosadkaStory::Hero::Utyug);
        bRoofMissing=!StartStarlet();
        if (bRoofMissing) StopStarlet();
        else
        {
            if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
            RoofSound();
        }
        return true;
    }
    if (Back && !Tab && !E && !R && !N) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const bool Stopped=V.Hit>=0.,Repeated=V.Repeated,Retried=V.Retried;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Act;
    if (Replay) {StopRoofSound();V.Begin(B,{},V.Partner);}
    else if (!Accept)
    {
        const bool Mixed=(Back || R || Tab || E) && N;
        V.Advance(Dt,Mixed ? -1:N,Act,Pass);
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (!Stopped && V.Hit>=0. && V.Matched) RoofClick();
    if (Accept && V.Progress()==O && O.Valid(B) && O.Heard && O.Pick && B.Record(O.Pick,true))
    {
        B.RoofSignal=O.Matched;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    // Пишем контрольную точку до запуска следующей очереди звука.
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if ((V.Now!=Was || Replay || V.Repeated!=Repeated || V.Retried!=Retried || V.WashCycle()!=Wash) && V.HasSound())
        RoofSound();
    return true;
}
