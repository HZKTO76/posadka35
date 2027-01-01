// Путь к кабинету Гоши между двумя решениями развязки. Варианты
// из журнала по-прежнему работают без постановки и прежним способом.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "PosadkaPardonGuide.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickSummit(float Dt)
{
    using P=PosadkaSummit::Phase;
    auto& V=Motel.Summit;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Key(EKeys::BackSpace),Read=Key(EKeys::I),Replay=Key(EKeys::R);
    const bool Hit=Key(EKeys::E),Tab=Key(EKeys::Tab),Code=Key(EKeys::Three);
    const bool Left=Key(EKeys::One) || (V.Now==P::Hold && Driver->IsInputKeyDown(EKeys::One));
    const bool Right=Key(EKeys::Two) || (V.Now==P::Hold && Driver->IsInputKeyDown(EKeys::Two));
    const bool Alone=int(Hit)+int(Tab)+int(Back)+int(Read)+int(Replay)+int(Left)+int(Right)+
        int(Code)+int(Key(EKeys::Enter))==1;
    const bool Friend=Story.Lead==PosadkaStory::Hero::Utyug;
    const bool Other=Key(EKeys::M) || Key(EKeys::G) || Key(EKeys::F) || Key(EKeys::F6) || Key(EKeys::PageDown);
    if (!V.Active() && Tab && (!Alone || Other)) return true;
    if (Chapters.Book.Page!=93 || Chapters.Open || Walker || Variant!=PosadkaLineup::Torp ||
        !IsValid(Car) || !IsValid(Car->Pilot) || Car->TyreState().Overturned || Pursuit.Stars ||
        Other)
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    if (!V.Active())
    {
        const auto At=Car->GetActorLocation();
        if (Motel.Active() || !Hit || !Alone || !CanPassKey() || !Car->Pilot->HasRole(Friend) ||
            !(PosadkaPardon::Distance(.01*At.X,.01*At.Y)<=PosadkaPardon::Radius)) return false;
        Motel={};Motel.Number=93;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(Chapters.Book);
        if (Friend) V.Arrive();
        bSummitMissing=!StartStarlet();
        if (bSummitMissing) StopStarlet();
        else SummitSound();
        return true;
    }
    if (Friend!=V.WantsFriend() || (Alone && (Read || (Back && V.Now!=P::Confirm))))
    {
        StopStarlet();
        if (Alone && Read) Chapters.Open=true;
        return true;
    }
    if (!std::isfinite(Dt) || Dt<=0.f) return true;
    bool Audio=false;
    if (Alone && (Replay || (Tab && (V.Now==P::Relay || V.SwitchBack()))))
    {
        // Нельзя передать управление, пока не подтверждено владение камерой.
        if (!UpdateStarlet()) {StopStarlet();return true;}
        // CanPassKey требует камеру автомобиля. Во время сцены она уже у двери.
        const bool ToFriend=Replay ? V.LastScene():V.Now==P::Relay;
        const double Speed=Car->GetVelocity().Size()*.036;
        if (!Driver->HasAuthority() || !IsValid(Car->Pilot) || !Car->Pilot->HasRole(Friend) ||
            !Car->bGrounded || !(Speed<1.) ||
            (Friend!=ToFriend && !Story.Transfer(Speed,true,true,[this,ToFriend](){return Car->Pilot->SetPartner(ToFriend);})))
        {
            V.Blocked=true;
            return true;
        }
        if (Replay && V.LastScene()) V.Arrive();
        else if (Replay) V.Begin(Chapters.Book);
        else if (V.SwitchBack()) {V.Pass=false;V.Blocked=false;V.Cut(P::Select);}
        else V.Handover(true);
        Audio=true;
    }
    else if (V.LastScene() && Alone && V.Decide(Left ? 1:Right ? 2:Code ? 3:0,Key(EKeys::Enter),Back))
        Audio=true;
    else
    {
        const int Axis=Alone ? int(Right)-int(Left):0;
        Audio=V.Advance(VoiceTail.Step(V.T,Dt),Axis,Alone && Hit,Alone && Code);
    }
    // За входом меняется сама комната. Роль, камера и водитель сохраняются.
    if (V.Now==P::End && !V.EnterOffice()) {StopStarlet();return true;}
    if (V.Now==P::Done && !V.Arrive()) {StopStarlet();return true;}
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (V.Now==P::LastFrame)
    {
        const int Number=V.Pick;
        const bool Recorded=V.AtBog() && V.Feed;
        const bool Shared=V.AtStay() && V.ShareRun;
        const bool Copied=V.AtTape() && V.CopyTape;
        StopStarlet();Chapters.Open=true;
        if (Chapters.Book.Record(Number,false))
        {
            Chapters.Book.BoxFeed=Recorded;
            Chapters.Book.SharedRun=Shared;
            Chapters.Book.TapeCopy=Copied;
            SaveChapters();
        }
        return true;
    }
    if (Audio) SummitSound();
    return true;
}
