// Сценарий посадки отделён от выбора деталей. Подтверждение одно для всех шести настроек.
#include "PosadkaMode.h"
#include "PosadkaRidePanel.h"
#include "PosadkaCar.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::RideInput(float Dt)
{
    using Act=PosadkaStance::Action;
    using FControls=PosadkaStance::Panel;
    auto& E=Suspension;
    auto& Menu=VehicleMenu();
    const auto Press=[this](const FKey& Key){ return Driver->WasInputKeyJustPressed(Key); };
    const auto Held=[this](const FKey& Key){ return Driver->IsInputKeyDown(Key); };
    if (RideTour.Running)
    {
        // Любая команда редактора возвращает управление в этом же кадре.
        for (const FKey& Key : {EKeys::LeftMouseButton,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,
                                EKeys::Q,EKeys::W,EKeys::E,EKeys::R,EKeys::Tab,EKeys::SpaceBar,EKeys::BackSpace,
                                EKeys::Enter,EKeys::MouseScrollUp,EKeys::MouseScrollDown})
            if (Press(Key)) { RideTour.Running=false; break; }
        if (RideTour.Running)
        {
            const int Plan=E.Plan();
            const bool Done=RideTour.Advance(E,Dt,[this](int Cue,double Strength)
            {
                if (Cue>=3) RoomTone.Suspension(Cue==4,Strength);
                else GarageAudio(Cue);
            });
            if (Plan!=E.Plan()) Rig.Look(E.View(Menu));
            if (Done)
            {
                E.Close(Menu,true);
                Rig.ShowCard(false);
                Rig.Look(ReturnView);
                SaveStatus=TEXT("«Север 35»    •    G    На дорогу    /    P    Посадка");
                SaveTimer=5;
            }
            return;
        }
    }
    const bool HeldMouse=Held(EKeys::LeftMouseButton);
    const bool Fine=Held(EKeys::LeftShift) || Held(EKeys::RightShift);
    int32 W=0, H=0;
    float X=0,Y=0;
    Driver->GetViewportSize(W,H);
    const float Unit=FMath::Min(W/1280.f,H/720.f);
    const bool Pointer=Unit>0 && Driver->GetMousePosition(X,Y);
    if (Pointer) { X/=Unit; Y/=Unit; }
    if (!HeldMouse)
    {
        E.Drag=-1;
        bComparingMouse=false;
        bOrbiting=false;
    }
    const auto Before=E.Visible(Menu);
    const int OldFocus=E.Focus, OldSteer=E.Steer, OldPlan=E.Plan();
    const FControls Panel{Unit>0 ? W/Unit : 1280.f,Unit>0 ? H/Unit : 720.f,X,Y,
                          Car->ArchGuideFor(Menu,Before)};
    const auto Over=Pointer ? Panel.Pick(Before,E.Focus,E.Steer,E.Comparing,Car->Ride.Clearance()) : PosadkaStance::Hit{};
    const bool Click=Pointer && Press(EKeys::LeftMouseButton);
    if (Click)
    {
        bComparingMouse=Over.Command==Act::Compare;
        bOrbiting=Over.Command==Act::None;
        LastPointer=FVector2D(X,Y);
    }
    if (Pointer && bOrbiting && HeldMouse)
    {
        const FVector2D Delta=FVector2D(X,Y)-LastPointer;
        Rig.Orbit(-Delta.X*.0058,-Delta.Y*.0046);
        LastPointer=FVector2D(X,Y);
    }
    E.Comparing=bComparingMouse || Held(EKeys::SpaceBar);
    const auto A=Click ? Over.Command : Act::None;
    const bool Apply=!E.Comparing && (A==Act::Apply || Press(EKeys::Enter));
    if (Apply || A==Act::Close || Press(EKeys::BackSpace))
    {
        if (Apply && Shop.Budget && E.Draft!=Menu.Ride)
        {
            Purchase(PosadkaShop::Job::Ride);
            return;
        }
        if (E.Close(Menu,Apply))
        {
            if (Selection)
            {
                FleetRide.Saved[Variant]=Menu.Ride;
                SaveFleetRide();
            }
            else SaveBuild();
        }
        bComparingMouse=bOrbiting=false;
        GarageAudio(Apply ? 2 : 1);
        if (Before.Value[0]!=Menu.Ride.Value[0]) RoomTone.Suspension(Before.Value[0]<Menu.Ride.Value[0],.6);
        Rig.ShowCard(false);
        Rig.Look(ReturnView);
        return;
    }
    const int Scroll=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    if (Scroll && Over.Command==Act::None && E.Drag<0) Rig.Orbit(0,0,Scroll>0 ? 1./1.08 : 1.08);
    if (E.Comparing)
    {
        E.Drag=-1;
        RideDirection=0;
    }
    else
    {
        const bool SwitchView=A==Act::View || Press(EKeys::Tab);
        if (SwitchView)
        {
            E.Follow=!E.Follow;
            E.Drag=-1;
        }
        if (A==Act::Slide || A==Act::Focus)
        {
            E.Focus=Over.Row;
            if (A==Act::Slide) E.Drag=Over.Row;
        }
        if (E.Drag>=0 && Pointer)
            E.Draft.Value[E.Drag]=FControls::ValueAt(E.Drag,X);
        if (A==Act::Steer) E.Steer=Over.Value;
        else if (Press(EKeys::Q)) E.Steer=-1;
        else if (Press(EKeys::W)) E.Steer=0;
        else if (Press(EKeys::E)) E.Steer=1;
        if ((A==Act::Align || Press(EKeys::F)) && Panel.Guide.Align(E.Draft))
        {
            E.Drag=-1;
            E.Steer=0;
            RideDirection=0;
            if (E.Focus<2) E.Focus=2;
            if (OldFocus==E.Focus && !OldSteer && !SwitchView) GarageAudio(1);
        }
        else if (A==Act::Reset || Press(EKeys::R))
        {
            E.Draft={};
            E.Steer=0;
            E.Drag=-1;
            E.Focus=0;
            GarageAudio(1);
        }
        else if (E.Drag<0)
        {
            if (Press(EKeys::Up)) E.Focus=(E.Focus+5)%6;
            if (Press(EKeys::Down)) E.Focus=(E.Focus+1)%6;
            int Delta=0;
            if (Scroll && Over.Row>=0) { E.Focus=Over.Row; Delta=Scroll; }
            const int Direction=int(Held(EKeys::Right))-int(Held(EKeys::Left));
            if (Direction!=RideDirection || OldFocus!=E.Focus)
            {
                RideDirection=Direction;
                RideDelay=.32f;
                if (Direction) Delta=Direction;
            }
            else if (Direction)
            {
                RideDelay-=Dt;
                if (RideDelay<=0) { Delta=Direction; RideDelay=.068f; }
            }
            if (Delta) E.Draft.Value[E.Focus]=FControls::Step(E.Draft,E.Focus,Delta,Fine);
        }
        if (SwitchView || OldFocus!=E.Focus || OldSteer!=E.Steer) GarageAudio(1);
        if (SwitchView || OldPlan!=E.Plan() ||
            (E.Follow && (Before.Value[2]!=E.Draft.Value[2] || Before.Value[3]!=E.Draft.Value[3])))
            Rig.Look(E.View(Menu));
    }
    const int HeightDiff=E.Visible(Menu).Value[0]-Before.Value[0];
    if (HeightDiff) RoomTone.Suspension(HeightDiff>0,FMath::Min(.77,.38+.013*FMath::Abs(HeightDiff)));
}

// Проверка в -PosadkaSmoke не сохраняет профиль. Положение тормоза и диска
// должно совпадать и при вывороте, и после отмены примерки.
bool APosadkaMode::CheckFleetRide()
{
    auto& Menu=VehicleMenu();
    if (!Selection || !Car || !Car->IsParked() || Suspension.Active) return false;
    const auto Before=Menu.Ride;
    const auto BodyPose=Car->Body->GetRelativeTransform();
    const auto Stock=Car->Wheels[1]->GetRelativeTransform();
    Suspension.Open(Menu,Variant);
    Suspension.Draft.Value={91,0,3,4,6,8};
    Suspension.Steer=1;
    Car->PreviewRide(Menu,Suspension,0.,true);
    const auto& Motion=Car->Ride;
    const auto& FittedWheel=Car->Wheels[1]->GetRelativeTransform();
    const bool Lowered=Motion.Drop>0 && Motion.Drop<=Motion.Limit+.001 &&
        Motion.Left>0. && Motion.Right>Motion.Left && !FittedWheel.Equals(Stock,.001) &&
        FittedWheel.Equals(Car->Hubs[1]->GetRelativeTransform(),.001);
    Suspension.Comparing=true;
    Suspension.Steer=0;
    Car->PreviewRide(Menu,Suspension,0.,true);
    Suspension.Close(Menu,false);
    return Lowered && Menu.Ride==Before && Motion.Applied==Before &&
        Stock.Equals(Car->Wheels[1]->GetRelativeTransform(),.001) &&
        BodyPose.Equals(Car->Body->GetRelativeTransform(),.001);
}
