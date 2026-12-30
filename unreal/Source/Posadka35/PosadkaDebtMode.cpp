#include "PosadkaMode.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickDebt(float Dt)
{
    using PosadkaDebt::Phase;
    auto& Book=Chapters.Book;
    if (!Debt.Active() && (Chapters.Open || (Book.Page!=1 && Book.Page!=2))) return false;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const bool Exit=Press(EKeys::Tab) || Press(EKeys::F) || Press(EKeys::G) || Press(EKeys::M) ||
        Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::I);
    const double Metres=ChapterDistance();
    if (Exit || Walker || !CanPassKey() || Variant!=PosadkaLineup::Torp || !ChapterRole() ||
        !(Metres>=0. && Metres<=45.) || (Debt.Active() && !Debt.At(Book.Page)))
    {
        if (Debt.Active()) CloseDebt();
        return false;
    }
    const bool Back=Press(EKeys::BackSpace),bPressed=Press(EKeys::E);
    if (!Debt.Active())
    {
        if (!bPressed || Back || Press(EKeys::R)) return false;
        Debt.Begin(Book);
        return true;
    }
    if (Back)
    {
        if (Debt.Now==Phase::Offer) CloseDebt();
        else
        {
            CloseDebt();
            Debt.Begin(Book);
        }
        return true;
    }
    const int Pick=Press(EKeys::One) ? 1:Press(EKeys::Two) ? 2:Press(EKeys::Three) ? 3:0;
    if (Debt.Now==Phase::Offer ? Pick==3:Press(EKeys::R))
    {
        Debt.Replay();
        PlayDebt();
        return true;
    }
    int Choice=0;
    switch (Debt.Now)
    {
    case Phase::Offer: Choice=Pick; break;
    case Phase::Listen: Debt.Listen(Dt,bPressed); break;
    case Phase::Check: Debt.Check(Pick); break;
    case Phase::Ready: if (bPressed) Choice=3; break;
    default: break;
    }
    if (Choice && Book.Record(Choice,true))
    {
        const int Cuts=Choice==3 && !Debt.Kiosk ? Debt.Marks:0;
        CloseDebt();
        SaveChapters();
        if (Cuts) PlayIdent(Cuts);
        // Оставить дорогу открытой до вокзала. Дальше пока идёт читка.
        if (Book.Page==3) Chapters.Open=true;
    }
    return true;
}
