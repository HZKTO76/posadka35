#include "PosadkaMode.h"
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
    const bool Tab=Hit(EKeys::Tab),Act=Hit(EKeys::E),Back=Hit(EKeys::BackSpace);
    const bool IsUtug=Story.Lead==PosadkaStory::Hero::Utyug;
    const auto Silence=[&](){if (V.Speaking()) StopEscapeSound();V.Speak(Event::None);};
    // M+Tab не должен провалиться в TickDuo при ожидании возобновления.
    if (O.Active() && Hit(EKeys::M) && (Tab || Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6))) return true;
    if (Hit(EKeys::R) || Hit(EKeys::PageDown))
    {
        Silence();V={};
        return false; // GoToStart сбрасывает ДПС. Не считать это отрывом.
    }
    if (Hit(EKeys::M) || !IsValid(Car) || Walker || Variant!=PosadkaLineup::Torp || Car->TyreState().Overturned)
    {
        Silence();
        V.Arrived=false;
        return false;
    }
    const auto P=Car->GetActorLocation();
    const X::Point At{P.X*.01,P.Y*.01};
    const bool Park=AtRestForKey();
    const auto End=[&](){Silence();V={};O={};SaveChapters();};
    if (O.Active() && Back && Park && !Pursuit.Stars) {End();return true;}
    if (Hit(EKeys::G) || Hit(EKeys::F) || Hit(EKeys::F6)) return O.Active();
    if (O.Active() && IsUtug!=O.Swapped)
    {
        Silence();
        if (Tab && CanPassKey()) PassKey();
        return Tab;
    }
    if (!O.Active() || V.Pending(O))
    {
        if (Tab || Hit(EKeys::I)) return O.Active();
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
    V.Tick(V.Playing==Event::Keys ? VoiceTail.Step(V.Time,Dt):Dt,O,B);
    V.Observe(O,At,Pursuit.InSight,Pursuit.Lost);
    const int Pick=Hit(EKeys::One) ? 1:Hit(EKeys::Two) ? 2:0;
    if (!O.Swapped)
    {
        if (!Tab && Pick && Pick!=O.Route)
        {
            O.Route=Pick;
            if (!V.Speaking()) V.Speak(Pick==1 ? Event::Yard:Event::Bypass);
        }
        const int Yard=X::AtYard(At);
        if (Tab && Yard)
        {
            if (!X::Hidden(O.Stars,Pursuit.InSight,Pursuit.Lost))
            {
                if (!V.Speaking() || V.Playing==Event::Near) V.Speak(Event::Seen);
            }
            else if (!Park)
            {
                if (!V.Speaking() || V.Playing==Event::Near) V.Speak(Event::Slow);
            }
            else if (SwapStoppedDriver())
            {
                O.Route=Yard;O.Swapped=true;V.Introduced=true;
                V.Speak(Event::Switch);
            }
        }
    }
    else
    {
        if (WasWanted && !O.Stars) V.Speak(Event::Clear);
        if (!Park || O.Stars || !(X::Road::Distance(At,X::Road::Finish)<=X::StopRadius))
        {
            V.Arrived=false;
            if (V.Playing==Event::Arrive || (O.Stars && V.Playing==Event::Clear)) V.Speak(Event::None);
        }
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
    return Tab || Hit(EKeys::I);
}
