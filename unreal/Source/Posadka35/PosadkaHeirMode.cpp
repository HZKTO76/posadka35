#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaWalker.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickHeir(float Dt)
{
    using namespace PosadkaHeir;
    auto& V=Motel.Heir;
    auto& B=Chapters.Book;
    auto& O=HeirOrder;
    const auto Key=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Back=Key(EKeys::BackSpace),Enter=Key(EKeys::Enter),Restart=Key(EKeys::R);
    const bool Use=Key(EKeys::E),Swap=Key(EKeys::Tab);
    const bool One=Key(EKeys::One),Two=Key(EKeys::Two),Three=Key(EKeys::Three);
    const int Exit=int(Key(EKeys::F))+int(Key(EKeys::G))+int(Key(EKeys::M))+
        int(Key(EKeys::F6))+int(Key(EKeys::PageDown))+int(Key(EKeys::I));
    const int Other=Exit+int(Back)+int(Enter);
    const PosadkaChapters::EarlyChoice Keys(One,Two,Three,Use,Restart,Other!=0,{.Tab=Swap});
    const bool Conflict=Keys.Conflict || Other>1;

    if (Walker || !ChapterRole() || Pursuit.Stars || !IsValid(Car) || Variant!=PosadkaLineup::Torp ||
        Car->TyreState().Overturned || Keys.Transfer || (Exit && !Conflict))
        HeirBump.Left=0.;
    else
    {
        const auto Pos=Car->GetActorLocation();
        HeirBump.Step(Dt,.01*Pos.X,.01*Pos.Y,.01*Car->GetVelocity().X);
    }
    if (B.Page!=65 || !IsValid(Car) || Pursuit.Stars || Car->TyreState().Overturned ||
        Variant!=PosadkaLineup::Torp || (Exit && !Conflict) || (V.Active() && (!IsValid(Walker) || !ChapterRole())))
    {
        if (!V.Active()) return false;
        StopStarlet();return true;
    }
    if (Conflict && !V.Active()) return true;
    if (!Walker && !V.Active())
    {
        if (Keys.Retry || !CanPassKey()) return false;
        if (Keys.Transfer) {PassKey();return true;}
        if (Back && O.Active()) {O={};SaveChapters();return true;}
        return false;
    }
    if (Back && !Conflict && V.Active()) {StopStarlet();return true;}
    if (!V.Active())
    {
        if (!Keys.Use || !IsValid(Walker) || !ChapterRole() || !CanEnterStarlet()) return false;
        const auto At=Car->GetActorLocation(),FootAt=Walker->GetActorLocation();
        if (!(PosadkaHeir::Distance(.01*At.X,.01*At.Y)<=Radius && AtBank(.01*FootAt.X,.01*FootAt.Y)))
            return false;
        Motel={};Motel.Number=65;Motel.Now=PosadkaStarlet::Step::Bed;
        V.Begin(B,O);
        bHeirMissing=!StartStarlet();
        if (bHeirMissing) StopStarlet();
        else if (V.Audible()) HeirSound();
        return true;
    }
    const auto Was=V.Now;
    const bool Rewound=V.Hit;
    const bool Accept=V.Ready() && Keys.Use;
    if (Keys.Retry)
    {
        StopHeirSound();
        V.Begin(B,{});
    }
    // В попытке E с цифрой или Tab даёт промах. Конфликт с системной
    // клавишей не тратит попытку, часы записи продолжают идти.
    else if (Was==Phase::Play && !Other && !Restart)
        V.Advance(Dt,int(One)+int(Two)+int(Three),Use,Swap);
    else if (!Accept) V.Advance(Dt,Keys.Pick,Keys.Use,Keys.Transfer);
    Motel.T=V.T;Motel.Clock=V.Clock;
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Accept && V.Progress()==O && O.Valid(B) && O.Pick && B.Record(O.Pick,true))
    {
        StopStarlet();O={};SaveChapters();return true;
    }
    if (V.Progress()!=O && (V.Progress().Active() || O.Active()))
    {
        O=V.Progress();SaveChapters();
    }
    if (V.Now!=Was || Keys.Retry || (V.Now==Phase::Play && V.Hit!=Rewound))
    {
        if (V.Audible() || V.Now==Phase::Play) HeirSound();
        else StopHeirSound();
    }
    return true;
}
