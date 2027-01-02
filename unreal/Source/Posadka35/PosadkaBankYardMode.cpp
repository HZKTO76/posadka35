#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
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
    const bool Back=Hit(EKeys::BackSpace),Journal=Hit(EKeys::I);
    const bool Leave=Hit(EKeys::M) || Hit(EKeys::F) || Hit(EKeys::F6) || Hit(EKeys::G) || Hit(EKeys::PageDown);
    const int Blocked=int(Back)+int(Journal)+int(Hit(EKeys::Enter))+int(Leave);
    const PosadkaChapters::EarlyChoice Controls(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Blocked!=0,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Controls.Conflict || Blocked>1;
    const bool Tab=Controls.Transfer,E=Controls.Use;
    const bool Safe=IsValid(Car) && !Walker && Variant==PosadkaLineup::Torp && !Pursuit.Stars &&
        !Car->TyreState().Overturned;
    const bool Park=Safe && CanPassKey();
    const auto Clear=[&](){V={};O={};StopBankYardSound();SaveChapters();};
    if (O.Active() && Back && !Conflict && Park){Clear();return true;}
    if (!Safe || (Leave && !Conflict) || Controls.Retry)
    {
        if (V.Speaking()) StopBankYardSound();
        V.Pause();
        return false;
    }
    // До старта не отдаём сочетание клавиш в TickDuo и общий сброс машины.
    // В пути пропускаем только команду, оставляя кадр проезда и часы реплики.
    if (Conflict && !O.Active()) return true;
    if (Tab && (!O.Active() || !ChapterRole()))
    {
        if (Park) PassKey();
        return true;
    }
    if (!ChapterRole()) {if (V.Speaking()) StopBankYardSound();V.Pause();return E || Conflict;}
    const auto P=Car->GetActorLocation();
    const Y::Point At{.01*P.X,.01*P.Y};
    const bool Junction=Y::Distance(At,Y::Road::Fork)<=Y::ForkRadius;
    const int Pick=Controls.Pick==3 ? 0:Controls.Pick;
    const auto Before=O.Step;
    const auto Voice=V.Playing;
    // Задержка вывода звука относится к реплике, дорога получает полный Dt.
    V.Tick(VoiceTail.Step(V.Time,Dt));
    if (!O.Active())
    {
        if (!Park || !E || !(Y::Distance(At,Y::Road::Start)<=Y::StopRadius)) return false;
        O.Step=Leg::Approach;
        V.Start(B);
    }
    else if (O.Step==Leg::Approach && Junction && Park)
    {
        O.Step=Leg::Choose;
        V.Respond(Event::Fork);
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
    return O.Active() && (Conflict || E || Back || Pick || (Tab && Park) || Journal);
}
