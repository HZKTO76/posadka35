#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaEarlyChoice.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickStarlet(float Dt)
{
    namespace S=PosadkaStarlet;
    using S::Step;
    using S::Foley::Event;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),Press(EKeys::Three),
        Press(EKeys::E),Press(EKeys::R),Press(EKeys::Enter),
        Motel.Now==Step::Compare ? PosadkaChapters::CounterKeys{Press(EKeys::A),Press(EKeys::D)}:
            PosadkaChapters::CounterKeys{});
    const bool Act=Decision.Use;
    auto& Book=Chapters.Book;
    const bool Cancel=Press(EKeys::BackSpace) || Press(EKeys::I) || Press(EKeys::F) || Press(EKeys::F6) ||
        Press(EKeys::G) || Press(EKeys::PageDown) || Press(EKeys::M) || Press(EKeys::Tab);
    if (Cancel || !IsValid(Car) || !ChapterRole() || Variant!=PosadkaLineup::Torp || Pursuit.Stars ||
        Car->TyreState().Overturned || !S::Page(Book.Page) || (Motel.Active() && Motel.Number!=Book.Page))
    {
        if (!Motel.Active()) return false;
        StopStarlet();
        return true;
    }
    if (!Motel.Active())
    {
        if (Decision.EntryConflict) return CanEnterStarlet();
        if (!Act || !CanEnterStarlet()) return false;
        Motel.Begin(Book);
        if (!StartStarlet()) StopStarlet();
        return true;
    }
    if (Decision.Retry)
    {
        StopStarletSound();
        Motel.Begin(Book);
        if (!UpdateStarlet()) StopStarlet();
        return true;
    }
    const auto Was=Motel.Now;
    const bool Commit=Motel.Ready() && Act;
    const int Pick=Decision.Pick;
    Motel.Advance(Dt,{Pick,Act,Driver->IsInputKeyDown(EKeys::E),Decision.Shift});
    if (!UpdateStarlet()) {StopStarlet();return true;}
    if (Commit)
    {
        const int Result=Motel.Choice;
        StopStarlet();
        if (Book.Record(Result,true)) SaveChapters();
        return true;
    }
    if (Was==Motel.Now) return true;
    switch (Motel.Now)
    {
    case Step::Wrap: StarletSound(Event::Bandage);break;
    case Step::Wire: StarletSound(Event::Repair);break;
    case Step::Key: StarletSound(Motel.Helped ? Event::Key:Event::Bell);break;
    case Step::Bed: StarletSound(Event::Knock);break;
    case Step::Guard: StarletSound(Event::Answer);break;
    case Step::Unzip: StarletSound(Event::Zip);break;
    case Step::Study: StarletSound(Motel.Item==1 ? Event::Bronze:Event::Disk);break;
    case Step::Word: StarletSound(Motel.Choice==3 ? Event::Record:Event::Hush);break;
    default: break;
    }
    return true;
}
