#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickCinema(float Dt)
{
    using P=PosadkaCinema::Phase;
    auto& V=Motel.Cinema;
    auto& B=Chapters.Book;
    auto& O=CinemaOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter),Restart=Key(EKeys::R);
    const bool Use=Key(EKeys::E),Swap=Key(EKeys::Tab);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int Exit=int(Key(EKeys::F))+int(Key(EKeys::G))+int(Key(EKeys::M))+
        int(Key(EKeys::F6))+int(Key(EKeys::PageDown))+int(Key(EKeys::I));
    const int Other=Exit+int(Back)+int(Enter);
    const PosadkaChapters::EarlyChoice Keys(One,Two,Three,Use,Restart,Other!=0,{.Tab=Swap});
    const bool Conflict=Keys.Conflict || Other>1;

    if (B.Page!=64 || Walker || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Pursuit.Stars || Car->TyreState().Overturned || (Exit && !Conflict))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    if (Conflict && !V.Active()) return true;
    const bool Utug=Story.Lead==PosadkaStory::Hero::Utyug;
    if (!V.Active())
    {
        if (Keys.Retry || !CanPassKey()) return false;
        if (Keys.Transfer) {PassKey();return true;}
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        const auto At=Car->GetActorLocation();
        if (!Keys.Use || !(PosadkaCinema::Distance(.01*At.X,.01*At.Y)<=PosadkaCinema::Radius))
            return false;
        Motel={};Motel.Number=64;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O,Utug);
        bCinemaMissing=!StartStarlet();
        if (bCinemaMissing) StopStarlet();
        else if (V.Audible()) CinemaSound();
        return true;
    }
    if (Back && !Conflict) {StopStarlet();return true;}
    const auto Was=V.Now;
    const bool Heard=V.Hit;
    const bool Accept=V.Ready() && Keys.Use;
    if (Keys.Retry)
    {
        StopCinemaSound();
        V.Begin(B,{},Utug);
    }
    // В попытке E с цифрой или Tab даёт промах. Конфликт с системной
    // клавишей не тратит попытку, часы записи продолжают идти.
    else if (Was==P::Play && !Other && !Restart)
        V.Advance(Dt,int(One)+int(Two)+int(Three),Use,Swap);
    else if (!Accept) V.Advance(Dt,Keys.Pick,Keys.Use,Keys.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(1,true))
    {
        B.CinemaCopy=O.Pick;
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O && (V.Progress().Active() || O.Active()))
    {
        O=V.Progress();SaveChapters();
    }
    // Одна непрерывная прокрутка. Звуковая очередь меняется ровно на срезе,
    // не на границе реплики мэра и не при каждом обновлении кадра.
    if (V.Now!=Was || Keys.Retry || (V.Now==P::Play && V.Hit!=Heard))
    {
        if (V.Audible() || V.Now==P::Play) CinemaSound();
        else StopCinemaSound();
    }
    return true;
}
