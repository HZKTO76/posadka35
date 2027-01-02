#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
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
    const bool Back=Key(EKeys::BackSpace);
    const int Exit=int(Key(EKeys::I))+int(Key(EKeys::F))+int(Key(EKeys::G))+
        int(Key(EKeys::M))+int(Key(EKeys::PageDown))+int(Key(EKeys::F6));
    const int Other=Exit+int(Back)+int(Key(EKeys::Enter));
    const PosadkaChapters::EarlyChoice Keys(Key(EKeys::One),Key(EKeys::Two),Key(EKeys::Three),
        Key(EKeys::E),Key(EKeys::R),Other!=0,{.Tab=Key(EKeys::Tab)});
    const bool Conflict=Keys.Conflict || Other>1;
    if (B.Page!=79 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || (Exit && !Conflict))
    {
        if (V.Speaker.Active()) StopHaltSound();
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Utyug=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (V.Speaker.Active())
        {
            if (!O.Called || V.Speaker.Partner!=Utyug) StopHaltSound();
            else V.Speaker.Step(Dt,CanPassKey());
        }
        if (Conflict) return true;
        if (Keys.Transfer)
        {
            if (CanPassKey())
            {
                if (PassKey() && V.Speaker.Active()) StopHaltSound();
                if (O.Active()) {O.Partner=Story.Lead==PosadkaStory::Hero::Utyug;SaveChapters();}
            }
            return true;
        }
        if (Back && O.Active() && ChapterRole() && CanPassKey())
        {
            if (V.Speaker.Active()) StopHaltSound();
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        const double D=X::Distance(.01*At.X,.01*At.Y);
        // Врач успеет до последнего выдоха, только если позвонить с дороги.
        if (Keys.Pick==3 && !O.Active() && B.RailMark && D>=X::CallDistance && CanPassKey())
        {
            O={true,false,false,3,Utyug};
            SaveChapters();
            V.Speaker.Start(Utyug);
            HaltSound();
            return true;
        }
        if (!Keys.Use || !CanPassKey() || !(D<=X::Radius)) return false;
        if (V.Speaker.Active()) StopHaltSound();
        Motel={};Motel.Number=79;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);V.Partner=Utyug;
        bHaltMissing=!StartStarlet();
        if (bHaltMissing) StopStarlet();
        else if (V.HasSound()) HaltSound();
        return true;
    }
    if (Utyug!=V.Partner || (Back && !Conflict)) {StopStarlet();return true;}
    // Защитная пауза в конце очереди приостанавливает часы, но не явный повтор.
    if (!Keys.Retry && (!std::isfinite(Dt) || Dt<=0.f)) return true;
    const auto Was=V.Now;
    const bool Walking=V.WalkQueue();
    const bool Repeated=V.Repeated;
    const int Wash=V.WashCycle();
    const bool Accept=V.Ready() && Keys.Use;
    if (Keys.Retry)
    {
        StopHaltSound();
        V.Begin(B,O.Called ? X::Order{true,false,false,3,Utyug}:X::Order{});
        V.Partner=Utyug;
    }
    else if (!Accept) V.Advance(Dt,Keys.Pick,Keys.Use,Keys.Transfer);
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
    if ((V.Now!=Was || Keys.Retry || V.Repeated!=Repeated || V.WashCycle()!=Wash) && V.HasSound())
        HaltSound();
    return true;
}
