#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

bool APosadkaMode::TickEscape(float Dt)
{
    namespace X=PosadkaEscape;
    using X::Event;
    auto& O=EscapeOrder;
    auto& V=EscapeRun;
    auto& B=Chapters.Book;
    const auto Hit=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const bool Back=Hit(EKeys::BackSpace),Map=Hit(EKeys::M),Journal=Hit(EKeys::I);
    const int Other=int(Back)+int(Map)+int(Journal)+int(Hit(EKeys::Enter))+int(Hit(EKeys::G))+
        int(Hit(EKeys::F))+int(Hit(EKeys::F6))+int(Hit(EKeys::PageDown));
    const PosadkaChapters::EarlyChoice Keys(Hit(EKeys::One),Hit(EKeys::Two),Hit(EKeys::Three),
        Hit(EKeys::E),Hit(EKeys::R),Other!=0,{.Tab=Hit(EKeys::Tab)});
    const bool Conflict=Keys.Conflict || Other>1;
    const bool Tab=Keys.Transfer,Act=Keys.Use;
    const bool IsUtug=Story.Lead==PosadkaStory::Hero::Utyug;
    const auto Silence=[&](){if (V.Speaking()) StopEscapeSound();V.Silence();};
    if (Conflict && (!O.Active() || V.Pending(O))) return true;
    if (Keys.Retry || (!Conflict && Hit(EKeys::PageDown)))
    {
        Silence();V={};
        return false; // GoToStart сбрасывает ДПС. Не считать это отрывом.
    }
    if ((!Conflict && Map) || !IsValid(Car) || Walker || Variant!=PosadkaLineup::Torp || Car->TyreState().Overturned)
    {
        Silence();
        V.Arrived=false;
        return Conflict;
    }
    const auto P=Car->GetActorLocation();
    const X::Point At{P.X*.01,P.Y*.01};
    const bool Park=AtRestForKey();
    const auto End=[&](){Silence();V={};O={};SaveChapters();};
    if (O.Active() && !Conflict && Back && Park && !Pursuit.Stars) {End();return true;}
    const bool Block=Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6);
    if (O.Active() && IsUtug!=O.Swapped)
    {
        Silence();
        if (Tab && CanPassKey()) PassKey();
        return Conflict || Tab || Block;
    }
    if (!O.Active() || V.Pending(O))
    {
        if (Tab || Journal || Block) return O.Active();
        if (!Act || !Park || Pursuit.Stars || IsUtug!=O.Swapped ||
            !(X::Road::Distance(At,O.Anchor())<=X::StopRadius)) return false;
        const int Heat=O.Active() ? O.Stars:3;
        const auto Bank=X::Road::Start;
        if (!Pursuit.StartBank(Heat,B.GuardStatement(),Bank.X,Bank.Y)) return true;
        if (!O.Active()) O={1,Heat,false};
        V.Start(O,B);
        if (V.Speaking()) EscapeSound(V.Playing);
        SaveChapters();
        return true;
    }
    const auto Before=V.Playing;
    const auto PreviousTime=V.Time;
    const bool WasWanted=O.Stars>0;
    const int OldRoute=O.Route;
    const bool OldDriver=O.Swapped;
    const int OldHeat=O.Stars;
    V.Live=true;
    O.Stars=Pursuit.Stars;
    // Резерв звукового выхода относится только к голосу. Наблюдения ДПС,
    // выбор пути и передача руля обрабатываются и в этот момент.
    V.Tick(VoiceTail.Step(V.Time,Dt),O,B);
    V.Observe(O,At,Pursuit.InSight,Pursuit.Lost,Park);
    const int Pick=Keys.Pick==3 ? 0:Keys.Pick;
    if (!O.Swapped)
    {
        if (!Tab && Pick && Pick!=O.Route)
        {
            O.Route=Pick;
            V.Suggest(Pick==1 ? Event::Yard:Event::Bypass);
        }
        const int Yard=X::AtYard(At);
        if (Tab && Yard)
        {
            if (!X::Hidden(O.Stars,Pursuit.InSight,Pursuit.Lost)) V.Suggest(Event::Seen);
            else if (!Park) V.Suggest(Event::Slow);
            else if (SwapStoppedDriver())
            {
                O.Route=Yard;O.Swapped=true;V.Introduced=true;
                V.Direction=Event::None;
                V.Handoff=true;
            }
        }
    }
    if (O.Swapped && WasWanted && !O.Stars) V.Report=Event::Clear;
    V.Dispatch();
    if (O.Swapped)
    {
        if (!Park || O.Stars || !(X::Road::Distance(At,X::Road::Finish)<=X::StopRadius))
            V.Arrived=false;
        else if (!V.Speaking())
        {
            if (!V.Arrived) {V.Arrived=true;V.Speak(Event::Arrive);}
            else if (Before==Event::None && Act && !Tab && B.Record(1,true))
            {
                B.ExchangeYard=static_cast<unsigned char>(O.Route);
                End();return true;
            }
        }
    }
    if (O.Stars!=OldHeat || O.Swapped!=OldDriver || O.Route!=OldRoute) SaveChapters();
    if (Before!=V.Playing || V.Time<PreviousTime)
    {
        StopEscapeSound();
        if (V.Speaking()) EscapeSound(V.Playing);
    }
    // При обычном движении не останавливать Tick мира, трафик и ДПС.
    return Conflict || Tab || Journal || Block;
}
