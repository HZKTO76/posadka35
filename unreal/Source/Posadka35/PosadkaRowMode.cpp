#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickRow(float Dt)
{
    using PosadkaRow::Part;
    auto& B=Chapters.Book;
    auto& V=RowScene;
    auto& S=V.Scene;
    const bool Phone=B.Page==14;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const bool Leave=Press(EKeys::PageDown) || Press(EKeys::F6) || Press(EKeys::G) ||
        Press(EKeys::F) || Press(EKeys::M);
    const bool Valid=ChapterRole() && !Walker && !Pursuit.Stars && IsValid(Car) &&
        Variant==PosadkaLineup::Torp && Driver->GetPawn()==Car && !Car->TyreState().Overturned;
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Back=Press(EKeys::BackSpace),Retry=Press(EKeys::R),Action=Decision.Use;
    const bool Pass=Press(EKeys::Tab);
    const auto Fault=[this,&V]()
    {
        StopGate();
        V={};
        V.NoStage=true;
        return true;
    };
    if (V.Live())
    {
        if (Leave || !Valid || Back)
        {
            StopGate();
            V={};
            return true;
        }
        if (Retry && !Pass)
        {
            S.T=0.;
            S.Hit=false;
            RowSound(false);
        }
        const bool Echo=S.Advance(Dt,Action && !Retry && !Pass);
        if (!UpdateGate()) return Fault();
        if (Echo) RowSound(true);
        if (S.T>=12.)
        {
            StopGate();
            V.Now=Part::Review;
        }
        return true;
    }
    const auto D=ChapterDistance();
    if (Leave || !Valid || Back || Pass || !CanPassKey() || !(D>=0. && D<=45.))
    {
        if (V.Now==Part::Phone) StopRowSound();
        V={};
        return false;
    }
    if (V.Now==Part::Street)
    {
        if (!Action || Retry) return false;
        V.Now=Part::Menu;
        return true;
    }
    if (V.Now==Part::Phone && !Retry)
    {
        const double Before=S.T;
        const bool Done=V.Connect(Dt,Action);
        if (S.Hit && Before<6.7-1.e-6 && S.T>=6.7-1.e-6) RowSound(true);
        if (Done)
        {
            StopRowSound();
            V.Now=Part::Review;
        }
        return true;
    }
    if (V.Now==Part::Review && !Retry)
    {
        if (Action && B.Record(V.Outcome(Phone),true))
        {
            V={};
            SaveChapters();
        }
        return true;
    }
    int Pick=S.Pick;
    if (V.Now==Part::Menu)
    {
        Pick=Decision.Pick;
        if (!Pick || Pick>B.OptionsNow().Count() || Retry) return true;
    }
    V.Start(Phone,Pick,B.Choice[12]==2,Story.Lead==PosadkaStory::Hero::Utyug);
    if (Phone) RowSound(false);
    else if (!StartGate()) return Fault();
    return true;
}
