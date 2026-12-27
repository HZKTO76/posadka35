// Подтверждение заказа. Пока касса открыта, игра не обрабатывает команды гаража и выезда.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

bool APosadkaMode::BudgetMode()
{
    const TCHAR* Args=FCommandLine::Get();
    FString Token;
    while (FParse::Token(Args,Token,false))
    {
        if (!Token.StartsWith(TEXT("-Budget=")) && !Token.Equals(TEXT("-Budget"),ESearchCase::IgnoreCase)) continue;
        const FString Amount=Token.Mid(8);
        if (Shop.Budget || !PosadkaShop::ParseBudget(TCHAR_TO_UTF8(*Amount),Shop.Budget))
        {
            Error=TEXT("Укажите один бюджет от 1 до 9 999 999 ₽, например -Budget=50000");
            return false;
        }
        if (bBenchEnabled || bKharovsk)
        {
            Error=TEXT("Мастерская с бюджетом запускается отдельно от демонстрационных сборок");
            return false;
        }
        Shop.Wallet.Cash=Shop.Budget;
    }
    return true;
}

int APosadkaMode::OrderCost() const
{
    if (!Shop.Budget) return -1;
    if (Enamel.Active && !Enamel.Comparing) return Enamel.Cost();
    if (Stickers.Active && !Stickers.Comparing && Stickers.Draft.Layers!=Stickers.Installed)
        return PosadkaShop::Film().Cost;
    if (Performance.Active && !Performance.Comparing)
        return PosadkaShop::Motor(Shop.Wallet,Style.Performance,Performance.Draft,Performance.KitLevel).Cost;
    if (Style.Pending() && !Style.Listing && !Style.Comparing)
        return PosadkaShop::Style(Shop.Wallet,Style).Cost;
    return 0;
}

void APosadkaMode::Purchase(PosadkaShop::Job Work,bool Confirm)
{
    using namespace PosadkaShop;
    const int Before=Style.Ride.Value[0];
    const auto Outcome=Shop.Submit(Work,Confirm,Style,Stickers,Performance,Suspension,
        [this](const std::string& Bytes){ return WriteBuild(Bytes); },&Enamel);
    Enamel.Page().Drag=-1;
    bOrbiting=bSlidingOpacity=bComparingMouse=false;
    Stickers.Dragging=false;
    Performance.Drag=Suspension.Drag=-1;
    RideDirection=0;
    SaveTimer=0;
    if (Outcome==Result::Review || Outcome==Result::Declined)
    {
        float X=-1,Y=-1;
        Driver->GetMousePosition(X,Y);
        OrderPointer=FVector2D(X,Y);
        GarageAudio(1);
        return;
    }
    if (Outcome!=Result::Installed)
    {
        SaveStatus=Outcome==Result::DiskError ? TEXT("Не удалось записать заказ. Деньги не списаны") :
                                              TEXT("Заказ недоступен. Деньги не списаны");
        SaveTimer=5;
        GarageAudio(1);
        return;
    }
    if (Work==PosadkaShop::Job::Vinyl) UpdateStickers();
    if (Work==PosadkaShop::Job::Ride && Before!=Style.Ride.Value[0])
        RoomTone.Suspension(Before<Style.Ride.Value[0],.6);
    GarageAudio(2);
    if (WheelMode.Active()) ReturnView=WheelMode.Plan(Style);
    else if (Style.PinMode && PartCursor.Active()) ReturnView=PartCursor.ViewFor(Style);
    // Не уводим камеру от установленной детали раньше сигнала о завершении.
}

void APosadkaMode::OrderInput(float Dt)
{
    auto& D=Shop.Dialog;
    const auto Press=[this](const FKey& K){return Driver->WasInputKeyJustPressed(K);};
    if (D.Installing())
    {
        D.Tick(Dt);
        if (!D.Active())
        {
            Rig.ShowCard(false);
            Rig.Look(ReturnView);
        }
        return;
    }
    using Choice=PosadkaShop::Choice;
    Choice Picked=Choice::None;
    int32 W=0,H=0;
    float X=-1,Y=-1;
    Driver->GetViewportSize(W,H);
    const float Unit=FMath::Min(W/1280.f,H/720.f);
    if (Unit>0 && Driver->GetMousePosition(X,Y))
    {
        Picked=D.Pick(W/Unit,H/Unit,X/Unit,Y/Unit);
        const FVector2D Cursor(X,Y);
        if ((Cursor-OrderPointer).SizeSquared()>1.)
        {
            OrderPointer=Cursor;
            if (Picked!=Choice::None && (Picked==Choice::Yes)!=D.Yes) D.Move();
        }
    }
    if (Press(EKeys::Down) || Press(EKeys::Up) || Press(EKeys::Right) || Press(EKeys::Left) || Press(EKeys::Tab))
    {
        D.Move();
        GarageAudio(1);
    }
    const bool Click=Press(EKeys::LeftMouseButton);
    if (Press(EKeys::BackSpace) || Press(EKeys::Escape) || (Click && Picked==Choice::No) || (Press(EKeys::Enter) && !D.Yes))
    {
        Shop.Dismiss();
        GarageAudio(1);
    }
    else if ((Click && Picked==Choice::Yes) || (Press(EKeys::Enter) && D.Yes)) Purchase(Shop.Pending,true);
}
