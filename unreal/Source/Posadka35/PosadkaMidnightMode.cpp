#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickMidnight(float Dt)
{
    namespace X=PosadkaMidnight;
    using P=X::Phase;
    auto& B=Chapters.Book;
    auto& V=Motel.Midnight;
    auto& O=MidnightOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (B.Page!=70 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const int Count=int(Key(EKeys::One))+int(Key(EKeys::Two))+int(Key(EKeys::Three));
    const int N=Count>1 ? -1:Key(EKeys::One) ? 1:Key(EKeys::Two) ? 2:Key(EKeys::Three) ? 3:0;
    const bool Act=E && !Tab && !R && !N;
    const bool Pass=Tab && !E && !R && !N;
    const bool Replay=R && !Tab && !E && !N;
    const bool Tsarev=Story.Lead==PosadkaStory::Hero::Tsarev;
    if (!V.Active())
    {
        if (Tab)
        {
            if (Pass && !Back && CanPassKey()) PassKey();
            return true;
        }
        if (Back && !E && !N && !R && O.Active() && CanPassKey())
        {
            O={};SaveChapters();return true;
        }
        const auto At=Car->GetActorLocation();
        if (Back || !Act || Tsarev!=O.Tsarev || !CanPassKey() ||
            !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=70;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bMidnightMissing=!StartStarlet();
        if (bMidnightMissing) StopStarlet();
        else if (V.Parts() || V.Now==P::Count) MidnightSound();
        return true;
    }
    if (Back || Tsarev!=V.Tsarev) {StopStarlet();return true;}
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    const bool Change=(Pass && V.Now==P::Switch) || (Replay && Tsarev);
    // На сцене камера у стола. Проверяем её до передачи пилота и не двигаем самих актёров.
    if (Change)
    {
        if (!UpdateStarlet()) {StopStarlet();return true;}
        const double Speed=Car->GetVelocity().Size()*.036;
        if (!Driver->HasAuthority() || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(!Tsarev) ||
            !Car->bGrounded || !(Speed<1.) ||
            !Story.Transfer(Speed,true,true,[this,Tsarev](){return Car->Pilot->SetPartner(Tsarev);}))
        {
            bMidnightMissing=true;
            return true;
        }
        bMidnightMissing=false;
    }
    const auto Was=V.Now;
    const bool Accept=V.Ready() && Act;
    if (Replay) {StopMidnightSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,R || Tab || E ? 0:N,Act,Pass);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Sent && B.Record(O.Pick,true))
    {
        B.ShowNotice=O.Sent==3 ? 2:1;
        StopStarlet();O={};SaveChapters();
        return true;
    }
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    if (V.Now!=Was || Replay)
    {
        if (V.Parts() || V.Now==P::Count) MidnightSound();
        else StopMidnightSound();
    }
    return true;
}
