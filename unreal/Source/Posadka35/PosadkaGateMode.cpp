#include "PosadkaMode.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

// The map leaves the vehicle in motion. Follow the bus and the cargo,
// but never forward a map key to dialogue, repairs or delivery.
void APosadkaMode::TickChapterMap(float Dt)
{
    if (!IsValid(Car) || Chapters.Open) return;
    if (Chapters.Book.Page==7)
    {
        Gate.Menu=PosadkaGate::Desk::Closed;
        UpdateBusApproach(Dt,ChapterDistance());
    }
    else if (Chapters.Book.Page==3 && Freight.Moving() && !Walker && !Pursuit.Stars &&
             Driver->GetPawn()==Car && Variant==PosadkaLineup::Torp &&
             !Car->TyreState().Overturned && ChapterRole())
    {
        // Keep the dialogue at the last audible line under the map.
        if (Freight.Update(Chapters.Book,0.,ChapterDistance(),false,false)) SaveChapters();
    }
}

void APosadkaMode::UpdateBusApproach(float Dt,double Distance)
{
    if (Chapters.Book.Page!=7 || !IsValid(Car)) return;
    const auto P=Car->GetActorLocation();
    const auto Facing=Car->GetActorForwardVector();
    Gate.Aim(.01*P.X,.01*P.Y,Facing.X,Facing.Y);
    if (Gate.Ride(Dt,Distance,.01*P.X,.01*P.Y)) SaveChapters();
}

bool APosadkaMode::TickGate(float Dt)
{
    using PosadkaGate::Desk;
    auto& Book=Chapters.Book;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const PosadkaChapters::EarlyChoice Decision(Press(EKeys::One),Press(EKeys::Two),
        Press(EKeys::Three),Press(EKeys::E));
    const bool Back=Press(EKeys::BackSpace),Pass=Press(EKeys::Tab),Restart=Press(EKeys::R);
    const bool Leave=Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::F) ||
        Press(EKeys::G) || Press(EKeys::M);
    const bool Author=Story.Lead==PosadkaStory::Hero::Tsarev;
    const bool Valid=Author && !Walker && !Pursuit.Stars && Variant==PosadkaLineup::Torp &&
        IsValid(Car) && Driver->GetPawn()==Car && !Car->TyreState().Overturned;
    auto& Shot=Gate.Scene;
    if (Shot.Open)
    {
        if (!Valid || Back || Leave)
        {
            StopGate();
            return true;
        }
        if (Restart)
        {
            Shot.T=0.;
            Shot.Hit=false;
            GateSound();
        }
        const bool Before=Shot.Hit;
        const bool Done=Shot.Advance(Dt,Decision.Use);
        if (!UpdateGate())
        {
            Gate.NoStage=true;
            StopGate();
            return true;
        }
        if (!Before && Shot.Hit) GateReply();
        if (Done)
        {
            Gate.Handoff=Shot.Hit ? 3:2;
            StopGate();
            SaveChapters();
        }
        return true;
    }
    const double Distance=ChapterDistance();
    UpdateBusApproach(Dt,Distance);
    const bool Safe=Valid && !Leave && !Restart && CanPassKey();
    const bool Near=Safe && Distance>=0. && Distance<=45.;
    if (Gate.Handoff)
    {
        if (Back)
        {
            Gate={};
            SaveChapters();
            return true;
        }
        if (Pass && Author)
        {
            // Сначала проверяем запись на копии. Ошибка сетки оставляет
            // за рулём Царёва и сохраняет возможность повторить передачу.
            auto Next=Book;
            if (Safe && Next.Record(Gate.Handoff,true) && PassKey())
            {
                Book=Next;
                Gate={};
                SaveChapters();
            }
            return true;
        }
        return false;
    }
    if (Back || Pass || !Near)
    {
        Gate.Menu=Desk::Closed;
        return Pass && Author;
    }
    const int Pick=Decision.Pick;
    if (Gate.Menu==Desk::Closed)
    {
        if (!Decision.Use) return false;
        if (Book.Page==6) Gate.Menu=Desk::Pay;
        else if (Book.Page==7) Gate.Menu=Desk::Ticket;
        else
        {
            Shot={true,Book.Choice[7]==2,Book.Choice[4]==2,false,0.};
            Gate.NoStage=!StartGate();
            if (Gate.NoStage) StopGate();
        }
        return true;
    }
    if (!Pick) return true;
    int Choice=Pick;
    if (Gate.Menu==Desk::Check)
    {
        if (Pick==3) return true;
        if (Pick!=(Book.First(3) ? 2:1))
        {
            Gate.Menu=Desk::Disputed;
            return true;
        }
        Choice=3;
    }
    else if (Gate.Menu==Desk::Ticket)
    {
        if (Pick==3 && !Gate.Boarding()) return true;
    }
    else if (Pick==3)
    {
        if (Book.Extra(5)) Gate.Menu=Desk::Check;
        return true;
    }
    if (Book.Record(Choice,true))
    {
        Gate={};
        SaveChapters();
    }
    return true;
}
