// Ручное смешивание эмали. Цвет и покрытие идут в один заказ.
#include "PosadkaMode.h"
#include "PosadkaLacquerPanel.h"
#include "PosadkaCar.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

static int FactoryTint(int Variant)
{
    return Variant>=PosadkaLineup::Original ? PosadkaLineup::Cars[Variant].RGB :
        PosadkaLacquer::FleetPaint::Factory(Variant);
}

void APosadkaMode::SyncFleetPaint()
{
    if (!Selection || Parts.IsEmpty()) return;
    auto Next=Enamel.Active && !Enamel.Comparing ? Enamel.Pages[0].Draft : FleetPaint.Saved[PosadkaSamara::ProfileSlot(Variant,Selection)];
    if (Next.Tint<0) Next.Tint=PosadkaLineup::Cars[Variant].RGB;
    const bool Printed=StickerTexture && !Films.Visible(Stickers).empty();
    if (Next==AppliedBody && Printed==bAppliedStickers) return;
    // Каждый окрашиваемый модуль имеет собственный MID. У «Классики»
    // задний бампер целиком из чёрного пластика, каркас также не окрашивается.
    for (int32 K=0; K<=FleetPanels.Num(); ++K)
    {
        auto* Bodywork=K ? FleetPanels[K-1] : Parts[0];
        bool Found=false;
        for (int32 Slot=0;Slot<Bodywork->GetNumMaterials();++Slot)
        {
            auto* M=Bodywork->GetMaterial(Slot);
            if (!M || !M->GetMaterial() || M->GetMaterial()->GetFName()!=FName(TEXT("M_CrashPaint"))) continue;
            Found=true;
            // Сброс канала возвращает параметры родительского материала.
            // После прохода восстановим поле повреждений сброшенных экземпляров.
            auto* Paint=Cast<UMaterialInstanceDynamic>(M);
            if (Paint && ((Next.Tint<0 && AppliedBody.Tint>=0) ||
                          (Next.Surface[0]<0 && AppliedBody.Surface[0]>=0)))
            {
                Bodywork->SetMaterial(Slot,nullptr);
                Paint=nullptr;
            }
            if (Next.Empty() && !Printed)
            {
                if (Paint) Paint->SetScalarParameterValue(TEXT("StickerEnabled"),0.f);
                continue;
            }
            if (!Paint) Paint=Bodywork->CreateDynamicMaterialInstance(Slot);
            if (!Paint) { Error=TEXT("Не удалось создать эмаль кузова"); return; }
            // Координаты лежат в локальном пространстве кузова до деформации.
            // На моторе и стёклах этого материала нет.
            if (Printed) Paint->SetTextureParameterValue(TEXT("StickerAtlas"),StickerTexture);
            Paint->SetScalarParameterValue(TEXT("StickerEnabled"),Printed ? 1.f : 0.f);
            if (Next.Tint>=0)
            {
                const FColor RGB(uint8(Next.Tint>>16),uint8(Next.Tint>>8),uint8(Next.Tint));
                Paint->SetVectorParameterValue(TEXT("PaintColor"),FLinearColor::FromSRGBColor(RGB));
            }
            if (Next.Surface[0]>=0)
            {
                const auto Params=PosadkaLacquer::Parameters(Next.Surface);
                static const FName Keys[]={TEXT("Roughness"),TEXT("Metallic"),TEXT("ClearCoat"),
                    TEXT("ClearCoatRoughness"),TEXT("FlakeStrength")};
                for (int32 I=0;I<5;++I) Paint->SetScalarParameterValue(Keys[I],float(Params[I]));
                Paint->SetScalarParameterValue(TEXT("PearlStrength"),float(PosadkaLacquer::PearlStrength(Next.Surface)));
            }
        }
        if (!Found && PosadkaLineup::RequiresEnamel(Variant,K))
        {
            Error=FString::Printf(TEXT("Нет эмали на детали %d модели %s. Повторите Prepare.ps1."),K,*Model);
            return;
        }
    }
    if (Car->IsDamaged()) Car->BindDamage();
    AppliedBody=Next;
    bAppliedStickers=Printed;
}

// -PosadkaSmoke. Та же примерка, что после C, без обращения к профилю владельца.
bool APosadkaMode::CheckFleetPaint()
{
    if (!Selection || Parts.Num()!=6 || FleetPanels.Num()!=APosadkaCar::PanelMeshes) return false;
    const auto CheckSample=[this](bool Expected)
    {
        for (int32 K=0; K<=FleetPanels.Num(); ++K)
        {
            auto* Part=K ? FleetPanels[K-1] : Parts[0];
            bool Found=false;
            for (int32 I=0; I<Part->GetNumMaterials(); ++I)
            {
                auto* M=Part->GetMaterial(I);
                if (!M || !M->GetMaterial() || M->GetMaterial()->GetFName()!=FName(TEXT("M_CrashPaint"))) continue;
                Found=true;
                auto* D=Cast<UMaterialInstanceDynamic>(M);
                const bool Sample=D && D->K2_GetVectorParameterValue(TEXT("PaintColor")).Equals(
                    FLinearColor::FromSRGBColor(FColor(160,20,50)),.001f) &&
                    FMath::IsNearlyEqual(D->K2_GetScalarParameterValue(TEXT("PearlStrength")),1.f);
                if (Sample!=Expected) return false;
            }
            if (!Found && PosadkaLineup::RequiresEnamel(Variant,K)) return false;
        }
        return Error.IsEmpty();
    };
    auto& Installed=FleetPaint.Saved[PosadkaSamara::ProfileSlot(Variant,Selection)];
    const auto Previous=Installed;
    auto& Menu=FleetWheels.Menu;
    auto PreviousMenu=Menu;
    Menu.Close();
    Menu.Factory(Menu.Installed);
    Menu.WheelLacquer={};
    Installed={};
    const auto CheckRims=[this](bool Painted)
    {
        for (int32 K=0; K<4; ++K)
        {
            auto* Rim=Fitted.FindRef(FString(TEXT("rims"))+FString::FromInt(K));
            if (!Parts[K+2] || Parts[K+2]->IsVisible()==Painted) return false;
            // У M150 и 21214 штамповка остаётся отдельным мешем и при сравнении
            // с заводом. На остальных машинах диск уже входит в штатное колесо.
            if (!Painted && !PosadkaLineup::SplitRims(Variant)) { if (Rim) return false; continue; }
            if (!Rim || !Rim->IsVisible() || Rim->GetAttachParent()!=Car->Wheels[K]) return false;
            if (!Painted) continue;
            const bool Front=K<2;
            const FName Target(Front ? TEXT("M_RimFace") : TEXT("M_RimLip"));
            const FColor Tone=Front ? FColor(181,87,41) : FColor(201,204,210);
            bool Found=false;
            for (int32 I=0; I<Rim->GetNumMaterials(); ++I)
            {
                auto* M=Rim->GetMaterial(I);
                if (!M || !M->GetMaterial() || M->GetMaterial()->GetFName()!=Target) continue;
                auto* D=Cast<UMaterialInstanceDynamic>(M);
                if (!D || !D->K2_GetVectorParameterValue(TEXT("RimColor")).Equals(
                    FLinearColor::FromSRGBColor(Tone),.001f) ||
                    !FMath::IsNearlyEqual(D->K2_GetScalarParameterValue(TEXT("Metallic")),Front ? .75f : 1.f))
                    return false;
                Found=true;
            }
            if (!Found) return false;
        }
        return Error.IsEmpty();
    };
    const int RGB=FactoryTint(Variant);
    Enamel.OpenFleet(Menu,Installed,RGB);
    Enamel.Page().Sample(8);
    Enamel.Page().Coat(2);
    Enamel.Select(1);
    Enamel.Page().Sample(15);
    Enamel.Page().Coat(1);
    Enamel.Select(4);
    Enamel.Page().Sample(2);
    Enamel.Page().Coat(5);
    SyncStyle();
    bool Passed=CheckSample(true) && CheckRims(true);
    Enamel.Compare(true);
    SyncStyle();
    Passed=Passed && CheckSample(false) && CheckRims(false);
    Enamel.Compare(false);
    Passed=Passed && Enamel.ApplyFleet(Menu,Installed,RGB);
    Enamel.Close();
    SyncStyle();
    Passed=Passed && CheckSample(true) && CheckRims(true) && Car->TestDamage() && CheckSample(true);
    Installed={};
    Menu.WheelLacquer={};
    SyncStyle();
    Passed=Passed && CheckSample(false) && CheckRims(false);
    Installed=Previous;
    Menu=std::move(PreviousMenu);
    SyncStyle();
    return Passed && Error.IsEmpty();
}

void APosadkaMode::OpenEnamel(int32 InitialZone)
{
    if (!Error.IsEmpty()) return;
    if (Selection)
    {
        if (!CanPaintBody()) return;
        Enamel.OpenFleet(FleetWheels.Menu,FleetPaint.Saved[PosadkaSamara::ProfileSlot(Variant,Selection)],FactoryTint(Variant));
    }
    else Enamel.Open(Style);
    if (!Enamel.Active) { Error=TEXT("Не удалось открыть редактор эмали"); return; }
    Enamel.Select(InitialZone);
    const auto& Menu=VehicleMenu();
    ReturnView=WheelMode.Active() ? WheelMode.Plan(Menu) :
        Menu.PinMode && PartCursor.Active() ? PartCursor.ViewFor(Menu) : Rig.Pose();
    BenchDelay=SaveTimer=0;
    bOrbiting=bComparingMouse=bSlidingOpacity=false;
    EnamelDirection=0;
    Rig.ShowCard(true,InitialZone ? WheelMode.CardShift : .12);
    Rig.Look(WheelMode.PaintPlan(Menu,InitialZone));
    GarageAudio(1);
}

void APosadkaMode::EnamelInput(float Dt)
{
    using Act=PosadkaLacquer::Action;
    auto& E=Enamel.Page();
    const auto Press=[this](const FKey& Key){ return Driver->WasInputKeyJustPressed(Key); };
    const auto Held=[this](const FKey& Key){ return Driver->IsInputKeyDown(Key); };
    int32 W=0,H=0;
    float X=-1,Y=-1;
    Driver->GetViewportSize(W,H);
    const float Unit=FMath::Min(W/1280.f,H/720.f);
    const bool Pointer=Unit>0 && Driver->GetMousePosition(X,Y);
    if (Pointer) { X/=Unit; Y/=Unit; }
    const PosadkaLacquer::Panel Panel{Unit>0 ? W/Unit : 1280.f,Unit>0 ? H/Unit : 720.f,X,Y,Reveal.Paint,
                                      WheelMode.Active() && Enamel.Zone!=0};
    const auto Over=Pointer ? Panel.Pick(Enamel) : PosadkaLacquer::Hit{};
    const bool Down=Held(EKeys::LeftMouseButton);
    if (!Down) { E.Drag=-1; Enamel.DragColor=false; bOrbiting=bComparingMouse=false; }
    const bool Click=Pointer && Press(EKeys::LeftMouseButton);
    const auto A=Click ? Over.Act : Act::None;
    if (Click)
    {
        bComparingMouse=A==Act::Compare;
        bOrbiting=!Panel.InPanel(Enamel);
        LastPointer=FVector2D(X,Y);
    }
    if (Pointer && bOrbiting && Down)
    {
        const FVector2D Delta=FVector2D(X,Y)-LastPointer;
        LastPointer=FVector2D(X,Y);
        Rig.Orbit(-Delta.X*.0058,-Delta.Y*.0046);
    }
    const bool Compare=bComparingMouse || Held(EKeys::SpaceBar);
    const bool Apply=A==Act::Apply || Press(EKeys::Enter);
    if (A==Act::Close || Press(EKeys::BackSpace) || (Apply && !Compare && !E.Comparing))
    {
        const bool Commit=Apply && A!=Act::Close && !Press(EKeys::BackSpace) && Enamel.Pending();
        bOrbiting=bComparingMouse=false;
        if (Commit && Selection)
        {
            auto& Installed=FleetPaint.Saved[PosadkaSamara::ProfileSlot(Variant,Selection)];
            const auto PrevBody=Installed;
            const auto PrevRims=FleetWheels.Menu.WheelLacquer;
            if (!Enamel.ApplyFleet(FleetWheels.Menu,Installed,FactoryTint(Variant)))
            {
                SaveStatus=TEXT("Комплектация изменилась. Откройте малярную заново");
                SaveTimer=4.f;
                return;
            }
            const bool RimsChanged=PrevRims!=FleetWheels.Menu.WheelLacquer;
            if (RimsChanged) FleetWheels.Commit();
            SaveFleet(PrevBody!=Installed,RimsChanged);
        }
        else if (Commit)
        {
            if (Shop.Budget) { Purchase(PosadkaShop::Job::Enamel); return; }
            Enamel.Apply(Style);
            SaveBuild();
        }
        Enamel.Close(Commit);
        SyncStyle();
        Rig.ShowCard(false);
        Rig.Look(ReturnView);
        GarageAudio(Commit ? 2 : 1);
        return;
    }
    if (E.Comparing!=Compare)
    {
        Enamel.Compare(Compare);
        E.Drag=-1;
        EnamelDirection=0;
        SyncStyle();
    }
    if (Compare) return;
    if (!Enamel.BodyOnly && (A==Act::Zone || Press(EKeys::Q) || Press(EKeys::E)))
    {
        const int TargetZone=A==Act::Zone ? Over.Index : (Enamel.Zone+(Press(EKeys::E)?1:4))%5;
        if (TargetZone!=Enamel.Zone)
        {
            Enamel.Select(TargetZone);
            EnamelDirection=0;
            bOrbiting=false;
            Rig.ShowCard(true,WheelMode.Active() && Enamel.Zone ? WheelMode.CardShift : .12);
            Rig.Look(WheelMode.PaintPlan(VehicleMenu(),Enamel.Zone));
            GarageAudio(1);
        }
        return;
    }
    if (Enamel.Zone && (A==Act::CopyBody || A==Act::CopyAxle || Press(EKeys::B) || Press(EKeys::Z)))
    {
        if (A==Act::CopyBody || Press(EKeys::B)) Enamel.CopyBody();
        else Enamel.CopyAxle();
        SyncStyle();
        GarageAudio(1);
        return;
    }
    const auto Before=E.Draft;
    const int Old=E.Focus;
    const bool WasPalette=E.Palette;
    const int Wheel=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    if (Wheel && (!Pointer || !Panel.InPanel(Enamel))) Rig.Orbit(0,0,Wheel>0 ? 1./1.08 : 1.08);
    if (A==Act::SpectrumTab || Press(EKeys::F))
    {
        Enamel.ToggleSpectrum();
        EnamelDirection=0;
    }
    else if (A==Act::Toggle || Press(EKeys::Tab))
    {
        E.Palette=Enamel.SpectrumOpen || !E.Palette;
        if (Enamel.SpectrumOpen) Enamel.ToggleSpectrum();
        E.Focus=0;
        if (E.Palette)
            for (int I=0;I<E.ColorCount();++I)
                if (E.RGB()==E.Swatch(I).RGB) E.Focus=I;
        E.Drag=-1;
        EnamelDirection=0;
    }
    else if (A==Act::Reset || Press(EKeys::Delete)) { Enamel.DragColor=false; E.Reset(); }
    else if (Enamel.SpectrumOpen)
    {
        if (Click) Enamel.DragColor=A==Act::Chip;
        if (Enamel.DragColor && Pointer && Over.Act==Act::Chip) Enamel.Choose(Over.Index);
        else if (A==Act::Recall) Enamel.Recall(Over.Index);
        else
        {
            const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,
                EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
            for (int32 I=0;I<8;++I) if (Press(Numbers[I])) Enamel.Recall(I);
            const int DX=int(Press(EKeys::Right))-int(Press(EKeys::Left));
            const int DY=int(Press(EKeys::Down))-int(Press(EKeys::Up));
            if (DX || DY) Enamel.StepColor(DX,DX ? 0 : DY);
        }
    }
    else if (A==Act::Color) E.Sample(Over.Index);
    else if (A==Act::Coating) E.Coat(Over.Index);
    else if (A==Act::Nudge)
    {
        E.Focus=Over.Index;
        const int Step=Held(EKeys::LeftShift) || Held(EKeys::RightShift) ? 5 : 1;
        E.Set(E.Focus,E.Value[E.Focus]+Over.Value*Step);
        EnamelDirection=0;
    }
    else if (E.Palette)
    {
        const int DX=int(Press(EKeys::Right))-int(Press(EKeys::Left));
        const int DY=int(Press(EKeys::Down))-int(Press(EKeys::Up));
        if (DX || DY) E.Step(DX,DX ? 0 : DY);
    }
    else
    {
        if (A==Act::Slider) E.Focus=E.Drag=Over.Index;
        if (E.Drag>=0 && Pointer) E.Set(E.Drag,Panel.Read(E.Drag));
        else if (Wheel && Over.Act==Act::Slider)
        {
            E.Focus=Over.Index;
            E.Set(E.Focus,E.Value[E.Focus]+Wheel);
        }
        else
        {
            if (Press(EKeys::Up)) E.Focus=(E.Focus+5)%6;
            if (Press(EKeys::Down)) E.Focus=(E.Focus+1)%6;
            const int DX=int(Held(EKeys::Right))-int(Held(EKeys::Left));
            if (!DX) EnamelDirection=0;
            else
            {
                const bool Start=EnamelDirection!=DX || Old!=E.Focus;
                EnamelDelay-=Dt;
                if (Start || EnamelDelay<=0)
                {
                    EnamelDirection=DX;
                    EnamelDelay=Start ? .28f : .045f;
                    const int Step=Held(EKeys::LeftShift) || Held(EKeys::RightShift) ? 5 : 1;
                    E.Set(E.Focus,E.Value[E.Focus]+DX*Step);
                }
            }
        }
    }
    if (E.Draft!=Before) SyncStyle();
    if (Click || Press(EKeys::F) || Old!=E.Focus || WasPalette!=E.Palette ||
        (E.Draft!=Before && E.Drag<0 && !Enamel.DragColor && !EnamelDirection))
        GarageAudio(1);
}

// -PosadkaSmoke. На каждом кузове проверяем примерку, снятие плёнки
// при сравнении и восстановление после смены детали без дублирования атласа.
bool APosadkaMode::CheckFleetFilms()
{
    if (!Selection || !Stickers.Installed.empty() || !Error.IsEmpty()) return false;
    const auto Printed=[this](bool Expected)
    {
        if (bAppliedStickers!=Expected || !Error.IsEmpty()) return false;
        for (int32 K=0;K<=FleetPanels.Num();++K)
        {
            auto* Piece=K ? FleetPanels[K-1] : Parts[0];
            for (int32 J=0;J<Piece->GetNumMaterials();++J)
            {
                auto* M=Piece->GetMaterial(J);
                if (!M || !M->GetMaterial() || M->GetMaterial()->GetFName()!=FName(TEXT("M_CrashPaint"))) continue;
                auto* D=Cast<UMaterialInstanceDynamic>(M);
                const bool On=D && D->K2_GetScalarParameterValue(TEXT("StickerEnabled"))>.5f;
                if (On!=Expected || (On && D->K2_GetTextureParameterValue(TEXT("StickerAtlas"))!=StickerTexture))
                    return false;
            }
        }
        return true;
    };
    Stickers.Open();
    Stickers.Add(5);
    UpdateStickers();
    if (!StickerTexture || !Printed(true)) return false;
    auto* Atlas=StickerTexture;
    Stickers.Comparing=true;
    UpdateStickers();
    if (!Printed(false)) return false;
    Stickers.Comparing=false;
    UpdateStickers();
    if (!Printed(true)) return false;
    if (FleetWheels.Menu.HasBodyKit())
    {
        auto& Menu=FleetWheels.Menu;
        Menu.Focus(Menu.BodyKitSection());
        Menu.Pick(Menu.SamaraBody() ? 2 : Menu.CompactBody ? 4 : 1);
        SyncStyle();
        if (!Printed(true)) return false;
        Menu.Close();
        SyncStyle();
        if (!Printed(true)) return false;
    }
    Stickers.Close(false);
    UpdateStickers();
    return Printed(false) && StickerTexture==Atlas;
}
