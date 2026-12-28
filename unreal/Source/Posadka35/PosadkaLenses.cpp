// Свет на самих рассеивателях и отражение стоп-сигналов у заднего бампера.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaCabin.h"

#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
UMaterialInstanceDynamic* BindLens(UStaticMeshComponent* Part,int32 MaterialId)
{
    if (!Part || !Part->GetStaticMesh() || MaterialId<0) return nullptr;
    // Номер секции разный у штатной оптики и тюнинга. Ищем точную пару
    // из PosadkaBake, чтобы не зажечь рамки, номер или соседний пластик.
    const auto& Slots=Part->GetStaticMesh()->GetStaticMaterials();
    for (int32 I=0; I<Slots.Num(); ++I)
    {
        const FName Slot(*FString::Printf(TEXT("MI_%u_%d"),uint32(MaterialId),I));
        if (Slots[I].MaterialSlotName!=Slot) continue;
        // BindDamage мог уже передать этому экземпляру текстуру деформации.
        if (auto* Existing=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(I))) return Existing;
        return Part->CreateDynamicMaterialInstance(I);
    }
    return nullptr;
}
}

void APosadkaMode::UpdateLenses(bool bRebind)
{
    if (!Car) return;
    if (bRebind)
    {
        HeadLens=RightLens=TailLens=HatchLens=RackLens=FogLens=nullptr;
        if (Selection==0)
        {
            const auto& Config=Data->GetArrayField(TEXT("vehicles"))[0]->AsObject();
            const TSharedPtr<FJsonObject>* Optics=nullptr;
            const auto& Custom=Config->GetObjectField(TEXT("custom"));
            if (Custom->TryGetObjectField(TEXT("optics"),Optics))
            {
                int32 Id=0;
                if ((*Optics)->TryGetNumberField(TEXT("head"),Id))
                {
                    HeadLens=BindLens(Fitted.FindRef(TEXT("headlight")),Id);
                    RightLens=BindLens(Fitted.FindRef(TEXT("lampR")),Id);
                }
                if ((*Optics)->TryGetNumberField(TEXT("tail"),Id))
                    TailLens=BindLens(Fitted.FindRef(TEXT("taillight")),Id);
            }
        }
        else if (!Parts.IsEmpty() && FleetPanels.Num()==APosadkaCar::PanelMeshes)
        {
            HeadLens=BindLens(FleetPanels[4],3);
            RightLens=BindLens(FleetPanels[5],3);
            TailLens=BindLens(Parts[0],4);
            if (Variant==PosadkaLineup::Lanos || PosadkaLineup::Samara2(Variant) ||
                Variant==PosadkaLineup::Twelve || Variant==PosadkaLineup::Eleven)
                HatchLens=BindLens(FleetPanels[13],4);
            if (Variant==PosadkaNiva::Model) RackLens=BindLens(Parts[0],3);
            if (FleetWheels.Menu.SamaraBody()) FogLens=BindLens(FleetPanels[1],3);
        }
        // Широкие короткие пучки расходятся к краям дороги. Компоненты
        // остаются на кузове и повторно используются после смены панели.
        if (FogLens && FogBeams.IsEmpty())
        {
            for (const int32 Side:{-1,1})
            {
                auto* Beam=NewObject<USpotLightComponent>(Car);
                Beam->SetupAttachment(Car->Body);
                Beam->SetMobility(EComponentMobility::Movable);
                Beam->SetRelativeRotation(FRotator(-4.,Side*12.,0.));
                Beam->SetIntensityUnits(ELightUnits::Lumens);
                Beam->SetIntensity(420.f);
                Beam->SetOuterConeAngle(36.f);
                Beam->SetInnerConeAngle(16.f);
                Beam->SetAttenuationRadius(1860.f);
                Beam->SetSourceRadius(3.6f);
                Beam->SetCastShadows(false);
                Beam->SetVisibility(false);
                Beam->RegisterComponent();
                FogBeams.Add(Beam);
            }
        }
        // Компоненты общие для всех машин. Возвращаем и координаты, и
        // цвет при выходе из примерки или снятии жёлтых стёкол на 2103.
        if (FogLens)
        {
            const int32 BumperStyle=FleetWheels.Menu.Visible().at("fbumper");
            const auto Center=PosadkaSamara::FogPosition(Variant,BumperStyle);
            const auto RGB=PosadkaSamara::FogColor(Variant,BumperStyle);
            for (int32 K=0;K<FogBeams.Num();++K)
            {
                FogBeams[K]->SetRelativeLocation(FVector(Center.X,K ? Center.Y : -Center.Y,Center.Z));
                FogBeams[K]->SetLightColor(FLinearColor(RGB[0],RGB[1],RGB[2]));
            }
        }
        // Лампы багажника разделяют один дальний пучок. При снятии комплекта
        // компонент гасим и повторно используем при следующей установке.
        if (RackLens && !RackBeam)
        {
            RackBeam=NewObject<USpotLightComponent>(Car);
            RackBeam->SetupAttachment(Car->Body);
            RackBeam->SetMobility(EComponentMobility::Movable);
            RackBeam->SetRelativeLocationAndRotation(FVector(35,0,178.4),FRotator(-4.1,0,0));
            RackBeam->SetIntensityUnits(ELightUnits::Lumens);
            RackBeam->SetIntensity(2850.f);
            RackBeam->SetLightColor(FLinearColor(1.f,.88f,.71f));
            RackBeam->SetOuterConeAngle(19.f);
            RackBeam->SetInnerConeAngle(8.f);
            RackBeam->SetAttenuationRadius(9800.f);
            RackBeam->SetSourceRadius(7.f);
            RackBeam->SetCastShadows(true);
            RackBeam->SetVisibility(false);
            RackBeam->RegisterComponent();
        }
        if (TailLens && BrakeReflections.IsEmpty())
        {
            for (int32 Side : {-1,1})
            {
                auto* Beam=NewObject<USpotLightComponent>(Car);
                Beam->SetupAttachment(Car->Body);
                Beam->SetMobility(EComponentMobility::Movable);
                Beam->SetRelativeRotation(FRotator(-36,180.-Side*4.,0));
                Beam->SetIntensityUnits(ELightUnits::Lumens);
                Beam->SetIntensity(9.f);
                Beam->SetLightColor(FLinearColor(1.f,.018f,.013f));
                Beam->SetOuterConeAngle(31.f);
                Beam->SetInnerConeAngle(13.f);
                Beam->SetSourceRadius(8.5f);
                Beam->SetAttenuationRadius(240.f);
                Beam->SetCastShadows(false);
                Beam->SetVisibility(false);
                Beam->RegisterComponent();
                BrakeReflections.Add(Beam);
            }
        }
        const auto& Layout=PosadkaLineup::Layout(Variant);
        for (int32 I=0; I<Headlights.Num(); ++I)
        {
            // У блок-фары своя жёсткая поза даже при целых креплениях.
            // Наследуем её в тот же такт, когда SyncPanels двигает стекло.
            // После замены оптики возвращаем исходную местную ось пучка.
            auto* Beam=Headlights[I];
            USceneComponent* Mount=Car->Skin[3+I] ? Car->Skin[3+I] : Car->Body;
            if (Beam->GetAttachParent()!=Mount &&
                !Beam->AttachToComponent(Mount,FAttachmentTransformRules::SnapToTargetIncludingScale))
            {
                if (Error.IsEmpty()) Error=TEXT("Не удалось закрепить источник ближнего света");
                return;
            }
            Beam->SetRelativeLocationAndRotation(
                FVector(Layout.Light.X,I ? Layout.Light.Y : -Layout.Light.Y,Layout.Light.Z),
                FRotator(-3.1,I ? 4. : -4.,0.));
        }
        for (int32 I=0; I<BrakeReflections.Num(); ++I)
            BrakeReflections[I]->SetRelativeLocation(FVector(Layout.Tail.X,I ? Layout.Tail.Y : -Layout.Tail.Y,Layout.Tail.Z));
    }

    const bool Road=!bGarage;
    const bool On=Road && !Headlights.IsEmpty() && Headlights[0]->IsVisible();
    const bool Stop=Road && Car->IsFootBraking();
    const bool Left=Car->LampIntact(0), Right=Car->LampIntact(1);
    const bool Bumper=(!Selection || FogLens) && Car->BumperLightsIntact();
    const bool Hatch=HatchLens && Car->HatchLightIntact();
    const int32 Next=(On ? 1 : 0) | (Stop ? 2 : 0) | (Left?0:4) | (Right?0:8) | (Bumper?16:0) | (Hatch?32:0);
    if (!bRebind && LensMask==Next) return;
    LensMask=Next;
    // Emission умножается на линейный цвет вершин. Стопы работают и днём
    // при выключенном ближнем свете, ручник на лампы не влияет.
    static const FName Emission(TEXT("Emission"));
    if (HeadLens) HeadLens->SetScalarParameterValue(Emission,On && Left ? 840.f : 0.f);
    if (RackLens) RackLens->SetScalarParameterValue(Emission,On ? 930.f : 0.f);
    if (RackBeam) RackBeam->SetVisibility(On && RackLens);
    if (RightLens) RightLens->SetScalarParameterValue(Emission,On && Right ? 840.f : 0.f);
    // В некоторых бамперах есть дополнительные лампы MI_3. У них свой
    // экземпляр материала, отдельный от фар и от их креплений.
    const bool FogOn=PosadkaSamara::FogEnabled(On,FogLens!=nullptr,Bumper);
    if (FogLens) FogLens->SetScalarParameterValue(Emission,FogOn ? 240.f : 0.f);
    for (auto* Beam:FogBeams) Beam->SetVisibility(FogOn);
    if (!Selection)
        if (auto* Auxiliary=BindLens(Fitted.FindRef(TEXT("fbumper")),3))
            Auxiliary->SetScalarParameterValue(Emission,On && Bumper ? 840.f : 0.f);
    // Признак включения света хранится независимо от целостности ламп.
    for(int32 I=0;I<Headlights.Num();++I) Headlights[I]->SetIntensity(Car->LampIntact(I) ? 1150.f:0.f);
    // Верхний стоп пятой двери питается отдельно от габаритов.
    if (HatchLens) HatchLens->SetScalarParameterValue(Emission,Hatch && Stop ? 285.f : 0.f);
    if (TailLens) TailLens->SetScalarParameterValue(Emission,Stop ? 285.f : On ? 64.f : 0.f);
    for (auto* Beam : BrakeReflections) Beam->SetVisibility(Stop && TailLens);
}
