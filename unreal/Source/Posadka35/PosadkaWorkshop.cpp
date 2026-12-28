// Клавиатура и мышь управляют одной карточкой. Захват для вращения начинается только вне кнопки.
#include "PosadkaMode.h"
#include "PosadkaCard.h"
#include "PosadkaFleetFilm.h"
#include "PosadkaCar.h"
#include "PosadkaBench.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::WorkshopInput(float Dt)
{
    if (Stickers.Active) { StickerInput(); return; }
    auto& Menu=VehicleMenu();
    using Act = PosadkaStyle::Action;
    const auto Press = [this](const FKey& Key) { return Driver->WasInputKeyJustPressed(Key); };
    if (BodyTour.Running)
    {
        for (const FKey& Key : {EKeys::LeftMouseButton,EKeys::Up,EKeys::Down,EKeys::Left,EKeys::Right,
             EKeys::Q,EKeys::W,EKeys::E,EKeys::T,EKeys::I,EKeys::H,EKeys::L,EKeys::M,EKeys::R,EKeys::P,EKeys::V,
             EKeys::X,EKeys::C,EKeys::F6,EKeys::SpaceBar,EKeys::Tab,EKeys::Enter,EKeys::BackSpace,
             EKeys::MouseScrollUp,EKeys::MouseScrollDown})
            if (Press(Key)) { BodyTour.Running=false; break; }
    }
    const auto Cue=BodyTour.Advance(Dt);
    int32 W = 0, H = 0;
    float X = 0, Y = 0;
    Driver->GetViewportSize(W,H);
    const float Unit = FMath::Min(W/1280.f,H/720.f);
    const bool Pointer = Driver->GetMousePosition(X,Y) && Unit > 0;
    const bool Down = Driver->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool WheelUp = Press(EKeys::MouseScrollUp);
    const bool WheelDown = Press(EKeys::MouseScrollDown);
    const bool Moved=Pointer && (FVector2D(X,Y)-PinPointer).SizeSquared()>1;
    if (Moved) PinPointer=FVector2D(X,Y);
    const bool OtherSide=FMath::Sin(Rig.Pose().Yaw)>1e-6;
    if (!Down) bOrbiting = bComparingMouse = bSlidingOpacity = false;
    const auto PointerCard=[&]
    {
        return PosadkaStyle::Card{W/Unit,H/Unit,X/Unit,Y/Unit,Car->NeedsRepair(),bBenchEnabled,
                                  PartCursor.Active(),-1,Variant,CanPaintBody(),Reveal.Part};
    };
    PosadkaStyle::Hit Hit;
    if (Pointer && Press(EKeys::LeftMouseButton))
    {
        Hit=PointerCard().Pick(Menu);
        if (Hit.Command==Act::None && !Menu.Editing && Menu.PinMode)
        {
            const int I=PosadkaPins::Pick(Marks,X/Unit,Y/Unit);
            if (I>=0)
            {
                const auto& M=Marks[I];
                if (WheelMode.Active()) WheelMode.Over(Menu,M);
                else PartCursor.At(Menu,M,OtherSide);
                Hit={Act::Open,M.Section};
                if (M.Axle>=0) Menu.Target=M.Axle==0 ? PosadkaStyle::Axle::Front : PosadkaStyle::Axle::Rear;
            }
        }
        bComparingMouse = Hit.Command == Act::Compare;
        bSlidingOpacity = Hit.Command == Act::Strength;
        const bool OverMenu=Menu.Gallery() && !Menu.Listing ? Y/Unit>H/Unit-190 : Menu.Editing && !Menu.Magnified && X/Unit<472;
        bOrbiting = Hit.Command == Act::None && !OverMenu;
        LastPointer = FVector2D(X,Y);
    }
    if (Pointer && Down && bOrbiting)
    {
        const FVector2D Delta = FVector2D(X,Y) - LastPointer;
        LastPointer = FVector2D(X,Y);
        if (!Menu.Editing && !Delta.IsNearlyZero()) { WheelMode.Reset(); PartCursor.Release(); }
        Rig.Orbit(-Delta.X*.0058,-Delta.Y*.0046);
    }
    if (Pointer && Down && bSlidingOpacity && Menu.Gallery() && !Menu.Listing && !Menu.Comparing)
    {
        const int Value=PosadkaStyle::Card::StrengthAt(X/Unit);
        if (Value!=Menu.Draft.at("wrapOpacity")) Hit={Act::Strength,Value};
    }
    Act A = Hit.Command==Act::None ? Cue.Action : Hit.Command;
    if (WheelUp || WheelDown)
    {
        if (Menu.Listing) A = WheelUp ? Act::PrevSlot : Act::NextSlot;
        else if (Menu.Editing && !Menu.Magnified && Pointer &&
                 (Menu.Gallery() ? Y/Unit>H/Unit-190 : (X/Unit<472 || PointerCard().OverQuickParts(Menu) || PointerCard().OverRims(Menu))))
            A=WheelUp ? Act::PrevOption : Act::NextOption;
        else
        {
            if (!Menu.Editing) { WheelMode.Reset(); PartCursor.Release(); }
            Rig.Orbit(0,0,WheelUp ? 1./1.08 : 1.08);
        }
    }
    if (A == Act::Leave) { Workshop(); return; }
    if (!Menu.Editing)
    {
        if (Press(EKeys::Q)) A=Act::PreviousCar;
        else if (Press(EKeys::E)) A=Act::NextCar;
    }
    if (A == Act::NextCar || A == Act::PreviousCar)
    {
        WheelMode.Reset();
        PartCursor.Release();
        GarageAudio(1);
        Menu.PinMode=false;
        if (BenchDelay>0) SaveTimer=0;
        BenchDelay=0;
        SelectCar(Variant + (A == Act::NextCar ? 1 : -1));
        Rig.Home();
        return;
    }
    if (!Menu.Editing && bBenchEnabled && (A==Act::CrashTest || Press(EKeys::F6)))
    {
        WheelMode.Reset();
        PartCursor.Release();
        Car->Repair();
        BenchIndex=(BenchIndex+1)%int32(std::size(PosadkaDamage::Bench));
        const auto& Trial=PosadkaDamage::Bench[BenchIndex];
        Menu.PinMode=false;
        Rig.Look(Trial.Camera);
        BenchDelay=.30f;
        SaveStatus=FString(TEXT("СТЕНД    /    "))+UTF8_TO_TCHAR(Trial.Name);
        SaveTimer=5.f;
        GarageAudio(1);
        return;
    }
    if (!Menu.Editing && (Car->NeedsRepair() || BenchDelay>0) && (A==Act::Repair || Press(EKeys::R)))
    {
        BenchDelay=SaveTimer=0;
        Car->Repair();
        GarageAudio(2);
        return;
    }
    if (!Menu.Editing && (!Selection || CanPaintBody()) && (A==Act::OpenPaint || Press(EKeys::C)))
    {
        OpenEnamel();
        return;
    }
    if (!Menu.Editing && (!Selection || CanPaintBody()) && (A==Act::OpenRide || Press(EKeys::P)))
    {
        WheelMode.Reset();
        PartCursor.Release();
        BenchDelay=0;
        Menu.PinMode=false;
        ReturnView=Rig.Pose();
        Suspension.Open(Menu,Variant);
        RideDirection=0;
        Rig.ShowCard(true,Suspension.PanelShift);
        Rig.Look(Suspension.View(Menu));
        bOrbiting=bComparingMouse=bSlidingOpacity=false;
        GarageAudio(1);
        return;
    }
    if (Press(EKeys::W) && !Menu.Editing) A=Act::OpenWheels;
    if (A==Act::OpenWheels && Menu.PinMode && PartCursor.Axle>=0)
        Menu.Target=PartCursor.Axle==0 ? PosadkaStyle::Axle::Front : PosadkaStyle::Axle::Rear;
    if (Selection)
    {
        if (!CanPaintBody()) return;
        if (Menu.Editing && Menu.Current().Wheel() && !Menu.Listing && (Press(EKeys::Delete) || A==Act::StockWheels))
        {
            if (!Menu.Comparing && !Driver->IsInputKeyDown(EKeys::SpaceBar))
            {
                FleetWheels.PreviewStock();
                SyncWheels();
                GarageAudio(1);
            }
            return;
        }
    }
    else
    {
        if (!Menu.Editing && (A==Act::OpenPerformance || Press(EKeys::M)))
        {
            WheelMode.Reset();
            OpenPerformance();
            return;
        }
        if (Press(EKeys::V) && !Menu.Editing) A = Act::OpenWrap;
    }
    if (!Menu.Editing && (A==Act::OpenStickers || Press(EKeys::X)))
    {
        ReturnView=WheelMode.Active() ? WheelMode.Plan(Menu) :
            Menu.PinMode && PartCursor.Active() ? PartCursor.ViewFor(Menu) : Rig.Pose();
        Stickers.Open(true);
        Rig.ShowCard(false);
        Rig.Look(PosadkaFleetFilm::View(Stickers.Face,Variant));
        bOrbiting=bComparingMouse=bSlidingOpacity=false;
        GarageAudio(1);
        return;
    }
    if (!Menu.Editing)
    {
        // На колесе «Назад» поднимается на один уровень, H всегда уходит на общий план.
        const bool Back=A==Act::Close || Press(EKeys::BackSpace);
        if (WheelMode.Active() && Back)
        {
            WheelMode.Back(Menu);
            Rig.Look(WheelMode.Active() ? WheelMode.Plan(Menu) : PartCursor.ViewFor(Menu));
            GarageAudio(1);
            return;
        }
        if (Press(EKeys::H) || (Menu.PinMode && Back)) A=Act::TogglePins;
        if (A == Act::TogglePins)
        {
            Menu.Do(A);
            WheelMode.Reset();
            PartCursor.Release();
            bOrbiting=false;
            const auto First=Menu.HasBodyKit() ? PosadkaRail::Kit : Selection ? PosadkaRail::FrontRim : PosadkaRail::Hood;
            if (Menu.PinMode && PartCursor.Focus(Menu,First,OtherSide))
                Rig.Look(PartCursor.ViewFor(Menu));
            else Rig.Home();
            GarageAudio(1);
            return;
        }
        if (!Selection && !Shop.Budget && Press(EKeys::T))
        {
            GarageAudio(2);
            Menu.TogglePreset();
            WheelMode.Reset();
            PartCursor.Release();
            Menu.PinMode=false;
            SaveBuild();
            SyncStyle();
            Rig.Home();
            return;
        }
    }
    if (Menu.Editing)
    {
        if (Menu.QuickParts())
        {
            const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
            for (int32 N=0;N<int32(Menu.Current().Options.size());++N)
                if (Press(Keys[N])) { A=Act::PickOption; Hit.Row=N; break; }
        }
        if (Press(EKeys::BackSpace)) A = Menu.Listing ? Act::List : Act::Close;
        else if (Press(EKeys::I) && Menu.Detail().Dist>0 && !Menu.Comparing) A=Act::Magnify;
        else if (Menu.HasBodyKit() && !Menu.Current().Wheel() && !Menu.Listing && Press(EKeys::Delete))
        {
            A=Act::PickOption;
            Hit.Row=0;
        }
        else if (Press(EKeys::L)) A = Act::List;
        else if (Menu.Gallery() && !Menu.Listing && Press(EKeys::B)) A = Act::Zones;
        else if ((Menu.Gallery() || Menu.SamaraKit()) && !Menu.Listing && Press(EKeys::Tab)) A = Act::NextView;
        else if (Menu.Gallery() && !Menu.Listing && (Press(EKeys::Subtract) || Press(EKeys::Hyphen))) A = Act::Fainter;
        else if (Menu.Gallery() && !Menu.Listing && (Press(EKeys::Add) || Press(EKeys::Equals))) A = Act::Stronger;
        else if (!Menu.Listing && Menu.Current().Wheel() && Press(EKeys::Tab)) A = Act::NextAxle;
        else if (Press(EKeys::Up)) A = Act::PrevSlot;
        else if (Press(EKeys::Down)) A = Act::NextSlot;
        else if (Press(EKeys::Left)) A = Act::PrevOption;
        else if (Press(EKeys::Right)) A = Act::NextOption;
        else if (Press(EKeys::Enter)) A = Act::Apply;
    }
    else
    {
        if ((!Selection || Menu.PinMode || Menu.HasBodyKit()) && Press(EKeys::Enter))
        {
            A=Act::Open;
            if (!Menu.PinMode && Menu.HasBodyKit()) Hit.Row=Menu.BodyKitSection();
        }
        if (Menu.PinMode && A==Act::None && !Down && !WheelUp && !WheelDown)
        {
            const int Arrow=Press(EKeys::Left) ? 0 : Press(EKeys::Right) ? 1 :
                Press(EKeys::Up) ? 2 : Press(EKeys::Down) ? 3 : Cue.Arrow;
            // Неподвижная мышь не меняет выбор, пока под ней движется машина.
            const int Over=!BodyTour.Running && Moved && !Rig.Flying() ? PosadkaPins::Pick(Marks,X/Unit,Y/Unit) : -1;
            if (WheelMode.Active())
            {
                if (Arrow>=0 ? WheelMode.Arrow(Menu,Arrow,Marks) : Over>=0 && WheelMode.Over(Menu,Marks[Over]))
                    GarageAudio(1);
            }
            else if (Arrow>=0 ? PartCursor.Step(Menu,Arrow,OtherSide) : Over>=0 && PartCursor.At(Menu,Marks[Over],OtherSide))
            {
                Rig.Look(PartCursor.ViewFor(Menu));
                GarageAudio(1);
            }
        }
        if (Menu.PinMode && A==Act::Open)
        {
            // При ручном вращении метка снята. Не открываем прошлую категорию.
            if (!PartCursor.Active()) return;
            Hit.Row=PartCursor.Section;
            if (PartCursor.Axle>=0)
            {
                Menu.Target=PartCursor.Axle==0 ? PosadkaStyle::Axle::Front : PosadkaStyle::Axle::Rear;
                using Command=PosadkaRail::WheelPath::Command;
                const auto Next=WheelMode.Active() ? WheelMode.Confirm(Menu) :
                    WheelMode.Enter(Menu,PartCursor) ? Command::Move : Command::Catalog;
                if (Next==Command::Move)
                {
                    Rig.Look(WheelMode.Plan(Menu));
                    GarageAudio(1);
                    return;
                }
                if (Next==Command::Paint) { OpenEnamel(WheelMode.Zone()); return; }
                if (WheelMode.Active()) Hit.Row=WheelMode.Pointer.Section;
            }
        }
    }
    if (!Menu.Editing && A != Act::Open && A != Act::OpenWheels && A != Act::OpenWrap) return;
    const bool Compare = bComparingMouse || Driver->IsInputKeyDown(EKeys::SpaceBar);
    if (A == Act::None && Compare == Menu.Comparing) return;
    const bool Accepted=A==Act::Apply && Menu.Pending() && !Compare && !Menu.Comparing && !Menu.Listing;
    if (Accepted && Shop.Budget)
    {
        Purchase(PosadkaShop::Job::Body);
        return;
    }
    if (Accepted) GarageAudio(2);
    else if (A != Act::None && A != Act::Compare && A != Act::Strength) GarageAudio(1);
    if (!Menu.Editing)
    {
        const bool Focused=Menu.PinMode && PartCursor.Active();
        ReturnView=WheelMode.Active() ? WheelMode.Plan(Menu) : Focused ? PartCursor.ViewFor(Menu) : Rig.Pose();
        bMirrorCard=Focused ? PartCursor.Flip : OtherSide;
    }
    const auto Previous = Menu.Visible();
    const auto PreviousMix=Menu.VisibleMix();
    const auto PreviousWheels=Menu.VisibleWheels();
    const auto OldView = Menu.View();
    const bool WasMagnified=Menu.Magnified;
    const bool FromBumper=!Menu.Editing && Menu.PinMode && PartCursor.Index==PosadkaRail::Bumper &&
        !Rig.Flying() && A==Act::Open;
    if (A==Act::Apply && Compare) return;
    Menu.Do(A, Hit.Row);
    if (Accepted)
    {
        if (Selection) { FleetWheels.Commit(); SaveFleet(false,true); }
        else SaveBuild();
    }
    Menu.Comparing = Menu.Editing && Compare;
    if (Menu.Visible()!=Previous || Menu.VisibleMix()!=PreviousMix || Menu.VisibleWheels()!=PreviousWheels) SyncStyle();
    if (!Menu.Editing)
    {
        Rig.ShowCard(false);
        if (WheelMode.Active()) ReturnView=WheelMode.Plan(Menu);
        else if (Menu.PinMode && PartCursor.Active()) ReturnView=PartCursor.ViewFor(Menu);
        Rig.Look(ReturnView);
        return;
    }
    const bool Cycle = A == Act::PrevOption || A == Act::NextOption || A == Act::PickOption;
    const bool Axle = A==Act::All || A==Act::Front || A==Act::Rear || A==Act::NextAxle;
    if (Axle) WheelMode.FollowAxle(Menu,PartCursor,bMirrorCard);
    const bool Inspect=A==Act::Magnify || A==Act::Inspect || A==Act::NextView || A==Act::Zones;
    if (!Cycle && !Axle && !Inspect && A!=Act::Open && A!=Act::OpenWheels && A!=Act::OpenWrap &&
        A!=Act::PrevSlot && A!=Act::NextSlot && A!=Act::List && A!=Act::Apply) return;
    Rig.ShowCard(!Menu.Magnified && (!Menu.Gallery() || Menu.Listing),
                 (WheelMode.Active() || Menu.Current().Id=="rims") && Menu.Current().Wheel() ? WheelMode.CardShift : .12,FromBumper);
    if ((!WasMagnified && (A==Act::List || A==Act::Apply)) || (Cycle && Menu.Gallery())) return;
    auto View = Menu.View();
    // При одинаковом ракурсе сохраняем ручной поворот и зум.
    if (Cycle && View.Yaw == OldView.Yaw && View.Pitch == OldView.Pitch && View.Dist == OldView.Dist &&
        (View.T - OldView.T).Length() < 1e-7) return;
    if (Cycle && Menu.Current().Id == "exhaust") View.Duration = 0;
    if (bMirrorCard && !Menu.Gallery() && Menu.Current().Id!="kit" && !(Menu.Current().Id=="exhaust" && Menu.Index==6))
        View.Yaw=-View.Yaw;
    Rig.Look(View);
}
