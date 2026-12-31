#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickBankYard(float Dt)
{
    namespace Y=PosadkaBankYard;
    using Y::Leg,Y::Event;
    auto& B=Chapters.Book;
    auto& O=YardOrder;
    auto& V=BankYard;
    const auto Hit=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Hit(EKeys::BackSpace),Tab=Hit(EKeys::Tab),E=Hit(EKeys::E);
    const bool Safe=IsValid(Car) && !Walker && Variant==PosadkaLineup::Torp && !Pursuit.Stars &&
        !Car->TyreState().Overturned;
    const bool Park=Safe && CanPassKey();
    const auto Clear=[&](){V={};O={};StopBankYardSound();SaveChapters();};
    if (O.Active() && Back && Park){Clear();return true;}
    if (!Safe || Hit(EKeys::M) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::G) ||
        Hit(EKeys::R) || Hit(EKeys::PageDown))
    {
        if (V.Speaking()) StopBankYardSound();
        V.Pause();
        return false;
    }
    // Запрещённая передача руля на ходу не должна пропустить кадр проезда.
    if (Tab && (!O.Active() || !ChapterRole()))
    {
        if (Park) PassKey();
        return true;
    }
    if (!ChapterRole()) {if (V.Speaking()) StopBankYardSound();V.Pause();return E;}
    const auto P=Car->GetActorLocation();
    const Y::Point At{.01*P.X,.01*P.Y};
    const bool Junction=Y::Distance(At,Y::Road::Fork)<=Y::ForkRadius;
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    const auto Before=O.Step;
    const auto Voice=V.Playing;
    V.Tick(Dt);
    if (!O.Active())
    {
        if (Hit(EKeys::I) || !Park || !E || !(Y::Distance(At,Y::Road::Start)<=Y::StopRadius)) return false;
        O.Step=Leg::Approach;
        V.Start(B);
    }
    else if (O.Step==Leg::Approach && Junction && Park)
    {
        O.Step=Leg::Choose;
        V.Say(Event::Fork);
    }
    else if ((O.Travelling() || O.Step==Leg::Choose) && Junction && Park && Pick &&
        (O.Step==Leg::Choose || O.Lift()!=(Pick==1)))
        V.Choose(O,Pick);
    else if (O.Travelling())
    {
        const auto F=Car->GetActorForwardVector();
        const bool Contact=Car->bGrounded && Car->ContactPatch[0] && Car->ContactPatch[1] &&
            Car->ContactPatch[2] && Car->ContactPatch[3];
        V.Drive(O,B,{At,F.X,F.Y,Car->GetVelocity().Size()*.036,Car->Ride.Clearance(),Contact},Dt);
    }
    else if (O.Result())
    {
        if (!Park || !(Y::Distance(At,Y::Road::Finish)<=Y::StopRadius)) V.Arrived=false;
        else if (!V.Arrived && !V.Speaking()) {V.Arrived=true;V.Say(Event::Arrive);}
        else if (V.Arrived && !V.Speaking() && E && B.Record(O.Result(),true))
        {
            Clear();return true;
        }
    }
    if (O.Step!=Before) SaveChapters();
    if (Voice!=V.Playing)
    {
        StopBankYardSound();
        if (V.Speaking()) BankYardSound(V.Playing);
    }
    // Обычный кадр езды должен дойти до обновления дорог и трафика.
    return O.Active() && (E || Back || Pick || (Tab && Park) || Hit(EKeys::I));
}
