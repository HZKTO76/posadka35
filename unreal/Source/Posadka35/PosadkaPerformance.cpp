// «Мотор и ходовая». Кнопки и клавиши используют одну примерку и одно подтверждение.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaPerfPanel.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::OpenPerformance()
{
    if (Selection) return;
    if (!Error.IsEmpty()) return;
    BenchDelay=SaveTimer=0;
    Style.PinMode=false;
    bOrbiting=bComparingMouse=bSlidingOpacity=false;
    RideDirection=0;
    ReturnView=Rig.Pose();
    Performance.Open(Style);
    SyncStyle();
    if (!Error.IsEmpty()) return;
    Dyno.Load(Style,Car->Ride.Drop);
    Rig.ShowCard(true);
    Rig.Look(Performance.View());
    GarageAudio(1);
}

void APosadkaMode::InspectEngine(float Dt)
{
    if (auto* EngineBase=Fitted.FindRef(TEXT("motorBay")))
    {
        auto* Lid=Fitted.FindRef(TEXT("hood"));
        const bool Separate=Lid && Style.Visible().at("hood")!=6;
        if (!Separate)
        {
            // У варианта без капота основа двигателя уже занимает слот hood.
            Hood={};
        }
        else
        {
            Hood.Move(Performance.OpenHood(),Dt);
            const FVector Pivot(Hood.PivotX,0,Hood.PivotZ);
            const auto Angle=FRotator(Hood.Angle(),0,0).Quaternion();
            Lid->SetRelativeLocationAndRotation(Pivot-Angle.RotateVector(Pivot),Angle);
            EngineBase->SetVisibility(Hood.Progress>0.);
        }
        if (!Separate || (!Performance.Active && Hood.Progress<=0.))
        {
            Fitted.Remove(TEXT("motorBay"));
            EngineBase->DestroyComponent();
        }
    }
    SyncEngineParts();
}

void APosadkaMode::PerformanceInput(float Dt)
{
    using Act=PosadkaPerf::Action;
    using FControls=PosadkaPerf::Panel;
    auto& E=Performance;
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    const auto Held=[this](const FKey& Key){return Driver->IsInputKeyDown(Key);};
    const auto Previous=E.Draft;
    const int PriorTab=E.Tab,PriorRow=E.Focus;
    const bool PriorComparison=E.Comparing;
    const auto PriorPlan=E.Plan();
    const int PriorVariant=E.Variant();
    const auto Finish=[&](bool Apply)
    {
        if (Apply && Shop.Budget && E.Draft!=Style.Performance)
        {
            Purchase(PosadkaShop::Job::Motor);
            return;
        }
        if (E.Close(Style,Apply)) SaveBuild();
        bOrbiting=bComparingMouse=false;
        RideDirection=0;
        GarageAudio(Apply ? 2 : 1);
        Rig.ShowCard(false);
        Rig.Look(ReturnView);
    };
    if (MotorTour.Running)
    {
        for (const FKey& Key : {EKeys::LeftMouseButton,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,
                                EKeys::Tab,EKeys::C,EKeys::R,EKeys::SpaceBar,EKeys::BackSpace,
                                EKeys::Enter,EKeys::MouseScrollUp,EKeys::MouseScrollDown})
            if (Press(Key)) { MotorTour.Running=false; break; }
    }
    if (MotorTour.Running)
    {
        if (MotorTour.Advance(E,Dt))
        {
            Finish(true);
            SaveStatus=TEXT("«Север 35»    •    G    На дорогу    /    M    Мотор и ходовая");
            SaveTimer=5.f;
            return;
        }
        if (E.Tab!=PriorTab) E.First=0;
    }
    else
    {
        int32 W=0,H=0;
        Driver->GetViewportSize(W,H);
        const float Unit=FMath::Min(W/1280.f,H/720.f);
        float X=0,Y=0;
        const bool Pointer=Unit>0 && Driver->GetMousePosition(X,Y);
        if (Pointer) { X/=Unit; Y/=Unit; }
        const FControls Panel{Unit>0 ? W/Unit : 1280.f,Unit>0 ? H/Unit : 720.f,X,Y};
        const auto Over=Pointer ? Panel.Pick(E.Visible(Style),E.Tab,E.Focus,E.First,E.Comparing) : PosadkaPerf::Hit{};
        const bool Click=Pointer && Press(EKeys::LeftMouseButton);
        const auto A=Click ? Over.Command : Act::None;
        if (!Held(EKeys::LeftMouseButton))
        {
            E.Drag=-1;
            bOrbiting=bComparingMouse=false;
        }
        if (Click)
        {
            bComparingMouse=A==Act::Compare;
            bOrbiting=A==Act::None;
            LastPointer=FVector2D(X,Y);
        }
        if (Pointer && bOrbiting)
        {
            const FVector2D Delta=FVector2D(X,Y)-LastPointer;
            Rig.Orbit(-Delta.X*.0058,-Delta.Y*.0046);
            LastPointer=FVector2D(X,Y);
        }
        E.Comparing=bComparingMouse || Held(EKeys::SpaceBar);
        const bool Apply=!E.Comparing && (A==Act::Apply || Press(EKeys::Enter));
        if (Apply || A==Act::Close || Press(EKeys::BackSpace)) { Finish(Apply); return; }
        const int Scroll=int(Press(EKeys::MouseScrollDown))-int(Press(EKeys::MouseScrollUp));
        if (Scroll && (!Pointer || Over.Command==Act::None) && E.Drag<0)
            Rig.Orbit(0,0,Scroll<0 ? 1./1.08 : 1.08);
        if (E.Comparing)
        {
            E.Drag=-1;
            RideDirection=0;
        }
        else
        {
            if (A==Act::Tab || Press(EKeys::Tab)) E.SetTab(A==Act::Tab ? Over.Value : 1-E.Tab);
            if (A==Act::Reset || Press(EKeys::R)) { E.Draft={}; E.KitLevel=0; E.Drag=-1; }
            if (A==Act::Kit || Press(EKeys::C))
            {
                const int Level=A==Act::Kit ? Over.Value : FControls::NextKit(E.Draft);
                E.KitLevel=Shop.Budget ? Level : 0;
                E.Draft.Level.fill(Level);
                if (E.KitLevel)
                    for (std::size_t I=0;I<E.Draft.Level.size();++I)
                        E.Draft.Level[I]=std::max(E.Draft.Level[I],Style.Performance.Level[I]);
                E.Drag=-1;
            }
            if (A==Act::Focus || A==Act::Level || A==Act::Slide)
            {
                E.Focus=Over.Row;
                if (A==Act::Level) E.Change(Over.Value);
                if (A==Act::Slide) E.Drag=E.Focus;
            }
            if (E.Drag>=0 && Pointer) E.Change(FControls::ValueAt(X));
            if (E.Drag<0)
            {
                if (Pointer && Panel.InList() && Scroll)
                {
                    E.Focus=std::clamp(E.Focus+Scroll,0,E.Count()-1);
                    E.First=std::clamp(E.First+Scroll,0,E.Count()-FControls::Rows);
                }
                const int Move=int(Press(EKeys::Down))-int(Press(EKeys::Up));
                E.Focus=(E.Focus+Move+E.Count())%E.Count();
                const int Direction=int(Held(EKeys::Right))-int(Held(EKeys::Left));
                if (Direction!=RideDirection || PriorTab!=E.Tab || E.Focus!=PriorRow)
                {
                    RideDirection=Direction;
                    RideDelay=.33f;
                    if (Direction) E.Step(Direction);
                }
                else if (Direction)
                {
                    RideDelay-=Dt;
                    if (RideDelay<=0.f) { E.Step(Direction); RideDelay=E.Tab ? .07f : .16f; }
                }
            }
        }
    }
    E.First=FControls::FirstFor(E.Tab,E.Focus,E.First);
    if (E.Plan()!=PriorPlan) Rig.Look(E.View());
    else if (E.Variant()!=PriorVariant) Rig.Look(E.View(true));
    if (E.Focus!=PriorRow || E.Tab!=PriorTab || PriorComparison!=E.Comparing ||
        (Previous!=E.Draft && E.Drag<0)) GarageAudio(1);
    Dyno.Refresh(Style,E.Draft);
}
