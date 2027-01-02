#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickHalt(float Dt)
{
    namespace X=PosadkaHalt;
    auto& B=Chapters.Book;
    auto& V=Motel.Halt;
    auto& O=HaltOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=79 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (V.Speaker.Active()) StopHaltSound();
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Back && !Tab && !R && !N;
    const bool Pass=Tab && !Back && !E && !R && !N;
    const bool Replay=R && !Back && !Tab && !E && !N;
    const bool Utyug=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (V.Speaker.Active())
        {
            if (!O.Called || V.Speaker.Partner!=Utyug) StopHaltSound();
            else V.Speaker.Step(Dt,CanPassKey());
        }
        if (Tab)
        {
            if (Pass && CanPassKey())
            {
                if (PassKey() && V.Speaker.Active()) StopHaltSound();
                if (O.Active()) {O.Partner=Story.Lead==PosadkaStory::Hero::Utyug;SaveChapters();}
            }
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            if (V.Speaker.Active()) StopHaltSound();
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        const double D=X::Distance(.01*At.X,.01*At.Y);
        // Врач успеет до последнего выдоха, только если позвонить с дороги.
        if (N==3 && !Back && !R && !E && !O.Active() && B.RailMark && D>=X::CallDistance && CanPassKey())
        {
            O={true,false,false,3,Utyug};
            SaveChapters();
            V.Speaker.Start(Utyug);
            HaltSound();
            return true;
        }
        if (Back || !Act || !CanPassKey() || !(D<=X::Radius)) return false;
        if (V.Speaker.Active()) StopHaltSound();
        Motel={};Motel.Number=79;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);V.Partner=Utyug;
        bHaltMissing=!StartStarlet();
        if (bHaltMissing) StopStarlet();
        else if (V.HasSound()) HaltSound();
        return true;
    }
    if (Utyug!=V.Partner || (Back && !Tab && !E && !R && !N)) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Replay && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const bool Walking=V.WalkQueue();
    const bool Repeated=V.Repeated;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Act;
    if (Replay)
    {
        StopHaltSound();
        V.Begin(B,O.Called ? X::Order{true,false,false,3,Utyug}:X::Order{});
        V.Partner=Utyug;
    }
    else if (!Accept)
    {
        const bool Mixed=(Back || R || Tab || E) && N;
        V.Advance(Dt,Mixed ? -1:N,Act,Pass);
    }
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Done && O.Pick && B.Record(O.Pick,true))
    {
        B.SteadyLift=O.Caught;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    // Пишем контрольную точку до запуска следующей очереди звука.
    if ((V.Progress().Active() || O.Active()) && V.Progress()!=O) {O=V.Progress().Active() ? V.Progress():X::Order{};SaveChapters();}
    if (Walking && V.Now==X::Phase::Listen) return true;
    if ((V.Now!=Was || Replay || V.Repeated!=Repeated || V.WashCycle()!=Wash) && V.HasSound())
        HaltSound();
    return true;
}
