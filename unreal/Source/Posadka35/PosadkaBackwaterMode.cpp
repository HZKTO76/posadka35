#include "PosadkaMode.h"
#include "PosadkaCar.h"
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
    if (B.Page!=74 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || Key(EKeys::I) || Key(EKeys::F) ||
        Key(EKeys::G) || Key(EKeys::M) || Key(EKeys::PageDown) || Key(EKeys::F6))
    {
        if (!V.Active()) return false;
        StopStarlet();
        return true;
    }
    const bool Back=Key(EKeys::BackSpace),Tab=Key(EKeys::Tab),E=Key(EKeys::E),R=Key(EKeys::R);
    const auto Digit=[&](const FKey& K)
    {
        return Key(K) || (V.Now==X::Phase::Level && Driver->IsInputKeyDown(K));
    };
    const bool One=Digit(EKeys::One),Two=Digit(EKeys::Two),Three=Digit(EKeys::Three);
    const int N=int(One)+int(Two)+int(Three)>1 ? -1:One ? 1:Two ? 2:Three ? 3:0;
    const bool Act=E && !Tab && !R && !N;
    const bool Pass=Tab && !E && !R && !N;
    const bool Replay=R && !Tab && !E && !N;
    const bool Utyug=Story.Lead==PosadkaStory::Hero::Utyug;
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
        if (Back || !Act || !Utyug || !CanPassKey() ||
            !(X::Distance(.01*At.X,.01*At.Y)<=X::Radius)) return false;
        Motel={};Motel.Number=74;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bBackwaterMissing=!StartStarlet();
        if (bBackwaterMissing) StopStarlet();
        else if (V.HasSound()) BackwaterSound();
        return true;
    }
    if (Back || !Utyug) {StopStarlet();return true;}
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    const auto Was=V.Now;
    const bool Buckled=V.Braced;
    const bool Accept=V.Ready() && Act;
    if (Replay) {StopBackwaterSound();V.Begin(B,{});}
    else if (!Accept) V.Advance(Dt,R || Tab || E ? 0:N,Act,Pass);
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
    if ((V.Now!=Was || Replay) && V.HasSound()) BackwaterSound();
    if (V.Progress()!=O) {O=V.Progress();SaveChapters();}
    return true;
}
