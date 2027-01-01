// Каркас и смятые листы обновляются по последнему подшагу игрового кадра.
// Целые панели используют общую текстуру, оптика движется на своих опорах.
#include "PosadkaCar.h"
#include "PosadkaTyreSeat.h"
#include "PosadkaDamageGpu.h"
#include "PosadkaBench.h"

#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/Float16.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHITypes.h"
#include "TextureResource.h"

namespace
{
using FCrashGrid=PosadkaDamage::Field;
struct FCrashUpload
{
    FUpdateTextureRegion2D Area{0,0,0,0,FCrashGrid::Width,FCrashGrid::Rows};
    TArray<FFloat16> Pixels;
};
}

bool APosadkaCar::LoadBody()
{
    TArray<uint8> Bytes;
    for (int32 I=0;I<PosadkaDamage::Bodies::Size;++I)
    {
        const FString File=FString(UTF8_TO_TCHAR(PosadkaDamage::Bodies::File(I)))+TEXT(".soft");
        const FString Name=FPaths::ProjectContentDir() / TEXT("PosadkaData/runtime") / File;
        if (!FFileHelper::LoadFileToArray(Bytes,*Name) ||
            !Bodies.Load(I,{Bytes.GetData(),std::size_t(Bytes.Num())})) return false;
    }
    CrashField=PosadkaDamage::CreateTexture();
    return CrashField!=nullptr;
}

UTexture2D* PosadkaDamage::CreateTexture()
{
    auto* CrashField=UTexture2D::CreateTransient(FCrashGrid::Width,FCrashGrid::Rows,PF_FloatRGBA);
    if (!CrashField) return nullptr;
    CrashField->SRGB=false;
    CrashField->NeverStream=true;
    CrashField->AddressX=TA_Clamp;
    CrashField->AddressY=TA_Clamp;
    CrashField->Filter=TF_Bilinear;
    CrashField->UpdateResource();
    return CrashField;
}

void APosadkaCar::SetMount(int32 I,const FVector& Local)
{
    Rest[I]=Local;
    // На стенде до первого физического шага стойки ещё не опрошены.
    Arches.Wheel[I].Width=Variant ? 8.925*PosadkaLineup::WheelWidthScale(Variant) : 10.2;
    FitTyre(I);
    const FQuat Turn=HubAngle(I);
    const FVector Centre=WheelBase(I)+Shift[I]+FVector(0,0,Travel[I]);
    Wheels[I]->SetRelativeLocationAndRotation(Centre,Turn*FQuat(FVector::RightVector,Spin[I]));
    Hubs[I]->SetRelativeLocationAndRotation(Centre,Turn);
}

void APosadkaCar::AlignMounts(bool bIntermediate)
{
    PosadkaDamage::Wheelhouse::Probes Probe;
    auto& Sites=Probe.Site;
    auto& Moves=Probe.Move;
    for (int32 I=0;I<4;++I)
    {
        const auto P=WheelBase(I);
        Probe.Set(I,{P.X,P.Y,P.Z},100.*Drive.Spec.WheelRadius);
        const auto S=Sites[I];
        const auto Strut=Ride.Body({S.X,S.Y,S.Z},true);
        Sites[I]={Strut.X,Strut.Y,Strut.Z};
        for (int K=I+4;K<16;K+=4)
        {
            const auto Q=Ride.Body({Sites[K].X,Sites[K].Y,Sites[K].Z},true);
            Sites[K]={Q.X,Q.Y,Q.Z};
        }
    }
    if (bIntermediate)
    {
        Bodies.Grid.CopyScratches(Bodies.Panels().Wear);
        if (!Bodies.Grid.SampleStruts(Bodies.Shell().Positions(),Sites,Moves)) return;
    }
    else if (IsDamaged()) Probe.Read(Bodies.Grid);
    for (int32 I=0;I<4;++I)
    {
        const auto Damage=PosadkaDamage::FromStrut(I,Moves[I]);
        const auto D=Damage.Shift;
        const double PreviousZ=Shift[I].Z;
        Shift[I]=FVector(D.X,D.Y,D.Z);
        // Обновление поля после физического шага не отрывает шину от опоры.
        Travel[I]=FMath::Clamp(Travel[I]+PreviousZ-Shift[I].Z,-100.*Drive.Rebound(),100.*Drive.Compression());
        Toe[I]=Damage.Toe;
        auto& W=Arches.Wheel[I];
        W.Gap.Measure(Probe,I,D);
        W.ShiftZ=D.Z;
        W.Side=.01*WheelBase(I).Y;
        W.Width=Variant ? 8.925*PosadkaLineup::WheelWidthScale(Variant) : 10.2;
        W.Toe=Toe[I];
        if (!bIntermediate && (bParked || !bInitialized))
        {
            // Возвращение в уже смятый кузов не является повторным ударом.
            double At=0.;
            W.LastPinch=W.Gap.Pinch(100.*Drive.Spec.WheelRadius,W.Width,W.Toe+Ride.Angle(I),
                                    Travel[I]+W.ShiftZ,At);
        }
        if (bIntermediate) continue;
        const double Side=I%2 ? 1 : -1;
        const double Edge=VehicleIndex ? PosadkaLineup::Layout(Variant).Extent.Y : 84.;
        const double Arch=VehicleIndex ? Rest[I].Z*2.+2. : 58.;
        const auto Lip=IsDamaged() ? Bodies.Grid.At({Sites[I].X,Edge*Side,Arch}) : PosadkaDamage::Point{};
        ClearanceMap.Bent[I]={Shift[I].X-Lip.X,Shift[I].Y-Lip.Y,-Lip.Z,Toe[I]};
    }
    Drive.FrontToe=.5*(Toe[0]+Toe[1]);
    Drive.RearToe=.5*(Toe[2]+Toe[3]);
}

void APosadkaCar::BindDamage(UStaticMeshComponent* Only)
{
    // Навесные детали стоят дочерними компонентами своих панелей. При отрыве
    // они должны получить застывшую деформацию, как и сама панель.
    TArray<USceneComponent*> Targets;
    if (Only)
    {
        Only->GetChildrenComponents(false,Targets);
        Targets.Add(Only);
    }
    else Body->GetChildrenComponents(true,Targets);
    for (USceneComponent* Part : Targets)
    {
        auto* Mesh=Cast<UStaticMeshComponent>(Part);
        if (!Mesh || !Mesh->GetStaticMesh()) continue;
        bool Deform=false;
        for (int32 I=0;I<Mesh->GetNumMaterials();++I)
        {
            auto* M=Mesh->GetMaterial(I);
            if (!M || !M->GetMaterial() || !M->GetMaterial()->GetName().StartsWith(TEXT("M_Crash"))) continue;
            Deform=true;
            auto* D=Cast<UMaterialInstanceDynamic>(M);
            if (!D && IsDamaged()) D=Mesh->CreateDynamicMaterialInstance(I);
            if (!D) continue;
            UTexture2D* Texture=CrashField;
            bool Enabled=IsDamaged();
            for (int32 K=0;K<PosadkaPanels::Rack::Count;++K)
            {
                if(Mesh!=Skin[K] && Mesh->GetAttachParent()!=Skin[K]) continue;
                if(PanelField[K]) Texture=PanelField[K];
                if (K==3 || K==4) Enabled=false;
            }
            if (Texture) D->SetTextureParameterValue(TEXT("CrashField"),Texture);
            D->SetScalarParameterValue(TEXT("CrashEnabled"),Enabled ? 1.f : 0.f);
        }
        if (Deform)
        {
            const double Radius=FMath::Max(1.,double(Mesh->GetStaticMesh()->GetBounds().SphereRadius));
            Mesh->SetBoundsScale(IsDamaged() ? float(1+140./Radius) : 1.f);
        }
    }
}

void APosadkaCar::Panels(const TArray<UStaticMeshComponent*>& Pieces)
{
    static_assert(UE_ARRAY_COUNT(Skin)==PosadkaPanels::Rack::Count);
    static_assert(UE_ARRAY_COUNT(PanelField)==PosadkaPanels::Rack::Count);
    const bool Mounted=Pieces.Num()==PanelMeshes;
    check(Mounted || Pieces.IsEmpty());
    if (!Mounted)
    {
        if (BrakeLever) BrakeLever->DestroyComponent();
        BrakeLever=nullptr;
        for (auto*& Head:MirrorHead)
        {
            if (Head) Head->DestroyComponent();
            Head=nullptr;
        }
    }
    EngineFrame=Mounted ? Pieces[3] : nullptr;
    for (int32 I=0;I<PosadkaPanels::Rack::Count;++I)
    {
        Skin[I]=Mounted ? Pieces[I<3 ? I : I+1] : nullptr;
        if (!Mounted)
        {
            PanelField[I]=nullptr;
            PanelState[I]={};
        }
    }
    SyncPanels();
}

bool PosadkaDamage::PanelCache::Sync(int I,const PosadkaPanels::Rack& Rack,const Field& Shared,
                                     Field& Buffer,bool Changed,UTexture2D*& Texture)
{
    if (Frozen) return false;
    const auto* Data=Rack.Frozen(I);
    const bool Snapshot=Data!=nullptr;
    if (!Snapshot)
    {
        if (!Rack.HasLive(I)) return false;
        if (Texture && !Changed && Revision==Rack.LiveRevision(I)) return false;
        if (!Rack.BuildLive(I,Shared,Buffer)) return false;
        Data=&Buffer;
    }
    const bool Create=!Texture;
    if (Create) Texture=CreateTexture();
    if (!Texture) return false;
    // Upload копирует texels до возврата. Следующий лист может сразу
    // перезаписать Buffer, не ожидая потока рендера.
    Upload(Texture,*Data);
    Revision=Rack.LiveRevision(I);
    Frozen=Snapshot;
    return Create;
}

void APosadkaCar::SyncPanels()
{
    if (!EngineFrame) return;
    auto& Rack=Bodies.Panels();
    // Движение облицовки меняет только подкладку на основе. Общая решётка
    // и поля остальных листов из-за этого заново не выгружаются.
    if (IsDamaged() && !bFrameChanged && Bodies.SupportMoved())
        PosadkaDamage::Upload(CrashField,Bodies.CommitFoundation(PanelBuffer));
    const FVector At=GetActorLocation()*.01;
    const double Heading=FMath::DegreesToRadians(GetActorRotation().Yaw);
    const PosadkaPanels::Frame Here{At.X,At.Y,At.Z,Heading,Drive.Vx,Drive.Vy};
    const FQuat Level(FVector::UpVector,Heading);
    const auto Axis=[](PosadkaSoft::Vec V){return FVector(V.Z,-V.X,V.Y);};
    // «Сарай» при осмотре двигателя использует выбранные агрегаты из тюнинга.
    EngineFrame->SetVisibility(VehicleIndex!=0 || (Skin[0] && IsDamaged()));
    for (int32 I=0;I<PosadkaPanels::Rack::Count;++I)
    {
        auto* Part=Skin[I];
        if (!Part) continue;
        const auto P=Rack.Get(I,Here);
        if (IsDamaged() && PanelState[I].Sync(I,Rack,Bodies.Grid,PanelBuffer,bFrameChanged,PanelField[I]))
            BindDamage(Part);
        if (!P.Mode && (I!=3 && I!=4)) continue;
        if (!P.Mode && !IsDamaged()) continue;
        const FQuat Spin=FRotationMatrix::MakeFromXZ(Axis(P.Forward),Axis(P.Up)).ToQuat();
        const FVector Offset=Axis(P.Origin)*100.;
        if (P.Mode>=2)
            Part->SetWorldLocationAndRotation(GetActorLocation()+Level.RotateVector(Offset),Level*Spin);
        else Part->SetRelativeLocationAndRotation(Offset,Spin);
    }
    if (Variant==PosadkaNiva::Model) SyncMirrors();
    bFrameChanged=false;
}

void APosadkaCar::Crash(const FVector& Contact,const FVector& Normal,double Speed,double Radius,double Slip,double HalfHeight,PosadkaDamage::StrikeAxes Axes,const FVector* SweepOrigin)
{
    // Входные координаты принадлежат кузову. На крене и при клевке
    // кузов и ступица повёрнуты по-разному. Переходим к шасси, затем
    // к плоскости конкретного колеса до вращения материала покрышки.
    const auto& Pose=Body->GetRelativeTransform();
    FVector Site=Pose.TransformPosition(Contact*100.);
    FQuat BodyToChassis=Pose.GetRotation();
    FVector Inward=BodyToChassis.RotateVector(Normal);
    if (HalfHeight>0.) Axes.DefaultTangent({Normal.X,Normal.Y,Normal.Z});
    if (Drive.Tyres.Angle!=0.)
    {
        FQuat Tip;
        FVector PivotShift;
        ChassisMount(Tip,PivotShift);
        Site=Tip.UnrotateVector(Site-PivotShift);
        Inward=Tip.UnrotateVector(Inward);
        BodyToChassis=Tip.Inverse()*BodyToChassis;
    }
    for (int32 I=0;I<4;++I)
    {
        const auto Base=WheelBase(I);
        const auto H=Base+Shift[I]+FVector(0.,0.,Travel[I]);
        const double Turn=bParked ? Ride.Angle(I) : (I<2 ? Drive.WheelAngle(Base.Y*.01) : 0.);
        const FQuat Hub=FQuat(FVector::UpVector,Toe[I]+Turn)*FQuat(FVector::ForwardVector,Ride.Camber(I));
        const auto At=Hub.UnrotateVector(Site-H)*.01;
        const auto N=Hub.UnrotateVector(Inward);
        PosadkaDamage::StrikeSupport Floor;
        PosadkaDamage::StrikeAxes Patch;
        if (HalfHeight>0.)
        {
            const auto ToHub=[&](PosadkaDamage::Point Axis)
            {
                const auto V=Hub.UnrotateVector(BodyToChassis.RotateVector(FVector(Axis.X,Axis.Y,Axis.Z)));
                return PosadkaDamage::Point{V.X,V.Y,V.Z};
            };
            Patch={ToHub(Axes.Across),ToHub(Axes.Rise)};
            // Плоскость получена на этом шаге шасси. Актор ещё не перемещён,
            // поэтому измеряем высоту именно в точке остановки sweep.
            if (SweepOrigin && !bParked && ContactPatch[I] && RimFloor[I].Z>.60 &&
                Drive.Tyres.Angle==0. && Drive.Tyres.Collapse(I)>0.)
            {
                const auto Level=RoadRotation().Quaternion();
                const auto Up=(Level*Hub).UnrotateVector(RimFloor[I]);
                const auto Centre=*SweepOrigin+Level.RotateVector(H);
                Floor={{Up.X,Up.Y,Up.Z},.01*RimFloor[I].PlaneDot(Centre)};
            }
        }
        PosadkaDamage::Wheelhouse::StrikeAt(Drive,I,{},{At.X,At.Y,At.Z},{N.X,N.Y,N.Z},
            Arches.Wheel[I].Width*.01,Speed,Radius,Spin[I],0.,HalfHeight,Patch,Floor);
    }
    if (!CrashField) return;
    if (!Bodies.Shell().Hit({-Contact.Y,Contact.Z,Contact.X},{-Normal.Y,Normal.Z,Normal.X},Speed,Radius,Slip,HalfHeight)) return;
    Bodies.Panels().Hit(PosadkaPanels::Profile(Variant,VehicleIndex),{-Contact.Y,Contact.Z,Contact.X},{-Normal.Y,Normal.Z,Normal.X},Speed,Radius,Slip,HalfHeight);
    ImpactAudio.Hit(Speed,Radius);
}

void APosadkaCar::UpdateDamage()
{
    const bool bFirst=!IsDamaged();
    if (!Bodies.Refresh()) { Repair(); return; }
    UploadDamage();
    if (bFirst) BindDamage();
    AlignMounts();
}

void APosadkaCar::UploadDamage()
{
    PosadkaDamage::Upload(CrashField,Bodies.CommitFoundation(PanelBuffer));
    bFrameChanged=true;
}

void PosadkaDamage::Upload(UTexture2D* Texture,const Field& Grid)
{
    auto Copy=MakeShared<FCrashUpload,ESPMode::ThreadSafe>();
    Copy->Pixels.SetNumUninitialized(int32(Grid.Texels.size()*4));
    FFloat16* Dest=Copy->Pixels.GetData();
    for (const auto& P : Grid.Texels)
    {
        *Dest++=FFloat16(P.X);
        *Dest++=FFloat16(P.Y);
        *Dest++=FFloat16(P.Z);
        *Dest++=FFloat16(P.A);
    }
    // Буфер освобождается в потоке рендера после чтения, не в игровом Tick.
    Texture->UpdateTextureRegions(0,1,&Copy->Area,FCrashGrid::Width*8,8,
        reinterpret_cast<uint8*>(Copy->Pixels.GetData()),[Copy](uint8*,const FUpdateTextureRegion2D*){ (void)Copy; });
}

void APosadkaCar::BenchImpact(int32 Index)
{
    if (!bParked || Index<0 || Index>=int32(std::size(PosadkaDamage::Bench))) return;
    const auto& Test=PosadkaDamage::Bench[Index];
    const auto Local=[](PosadkaDamage::Point V){return FVector(V.Z,-V.X,V.Y);};
    Accumulator=0.;
    bSlowImpact=true;
    Crash(Local(Test.Centre),Local(Test.Normal),Test.Speed,Test.Radius,Test.Slip);
}

void APosadkaCar::Repair()
{
    ClearTread();
    if (Drive.Tyres.Overturned) Body->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator::ZeroRotator);
    const auto Before=Drive.Tyres;
    Drive.Tyres.Restore();
    TyreSets[Variant]=Drive.Tyres;
    for (int32 I=0;I<PosadkaPanels::Rack::Count;++I)
    {
        if (Skin[I] && (I==3 || I==4 || Bodies.Panels().Broken(I))) Skin[I]->SetRelativeTransform(FTransform::Identity);
        PanelField[I]=nullptr;
        PanelState[I]={};
    }
    Bodies.Repair();
    if (Variant==PosadkaNiva::Model) MirrorRig={};
    ContactSlide.Clear();
    SlideLiftCM=0.;
    Arches={};
    SyncPanels();
    DrawSparks();
    bSlowImpact=false;
    ImpactContacts={};
    ImpactAudio.Reset();
    TyreAudio.Reset(Drive.Tyres);
    AlignMounts();
    const double Up=RoadRotation().Quaternion().GetUpVector().Z;
    for (int32 I=0;I<4;++I)
    {
        double Drop=SupportDrop[I];
        if (Drop<0. && Before.Bare(I))
            Drop=(WheelBase(I).Z-PosadkaTyres::MetalHeight(Before,Variant,I,Ride.Camber(I)))/FMath::Max(.1,Up);
        Travel[I]=PosadkaTyres::RepairedTravel(Drive,Before,I,Travel[I],
            bParked || !bInitialized,ContactPatch[I],Up,Drop);
        SupportDrop[I]=-1.;
        SetMount(I,Rest[I]);
    }
    BindDamage();
    SyncWheelLinks();
}

bool APosadkaCar::TestDamage()
{
    if (!CrashField || CrashField->GetSizeX()!=32 || CrashField->GetSizeY()!=1024 || CrashField->SRGB) return false;
    // Проверяем реальные источники после удара и возврат к штатной оси
    // кузова после ремонта, в том числе после замены оптики в гараже.
    const auto CheckBeams=[this](bool Repaired)
    {
        const auto& Layout=PosadkaLineup::Layout(Variant);
        for (int32 I=0;I<2;++I)
        {
            const auto* Lamp=Skin[3+I];
            if (!Lamp) return false;
            const auto& Frame=Repaired ? Body->GetComponentTransform() : Lamp->GetComponentTransform();
            const FVector Local(Layout.Light.X,I ? Layout.Light.Y : -Layout.Light.Y,Layout.Light.Z);
            const FVector Aim=FRotator(-3.1,I ? 4. : -4.,0.).Vector();
            int32 Found=0;
            for (const USceneComponent* Child:Lamp->GetAttachChildren())
                if (const auto* Beam=Cast<USpotLightComponent>(Child))
                {
                    if (!Beam->GetComponentLocation().Equals(Frame.TransformPosition(Local),.01) ||
                        !Beam->GetForwardVector().Equals(Frame.TransformVectorNoScale(Aim),1.e-4)) return false;
                    ++Found;
                }
            if (Found!=1) return false;
        }
        return true;
    };
    Crash(FVector(2.15,.58,.45),FVector(-1,0,0),19,.19);
    for (int32 StepIndex=0;StepIndex<12;++StepIndex)
    {
        Bodies.Shell().Step(.01);
        Bodies.Panels().Step(.01,Bodies.Shell(),{});
    }
    UpdateDamage();
    SyncPanels();
    int32 Checked=0;
    bool Ok=IsDamaged() && Bodies.Grid.At({204,58,50}).X<-7 && CheckBeams(false);
    for (USceneComponent* Part : Body->GetAttachChildren())
    {
        auto* Mesh=Cast<UStaticMeshComponent>(Part);
        if (!Mesh) continue;
        UTexture2D* Expected=CrashField;
        for (int32 K=0;K<PosadkaPanels::Rack::Count;++K)
        {
            if (Mesh!=Skin[K]) continue;
            if (Bodies.Panels().HasLive(K) || Bodies.Panels().Frozen(K))
            {
                Expected=PanelField[K];
                Ok &= Expected && Expected!=CrashField;
            }
        }
        const bool Rigid=Mesh==Skin[3] || Mesh==Skin[4];
        for (int32 I=0;I<Mesh->GetNumMaterials();++I)
        {
            auto* M=Cast<UMaterialInstanceDynamic>(Mesh->GetMaterial(I));
            Ok &= M && M->K2_GetTextureParameterValue(TEXT("CrashField"))==Expected &&
                       (M->K2_GetScalarParameterValue(TEXT("CrashEnabled"))>.5f)==!Rigid;
            ++Checked;
        }
    }
    Repair();
    for (int32 I=0;I<PosadkaPanels::Rack::Count;++I)
        Ok &= !PanelField[I] && !PanelState[I].Frozen && !Bodies.Panels().HasLive(I);
    return Ok && Checked>0 && !IsDamaged() && !Bodies.Shell().Active() && Shift[1].IsNearlyZero() && CheckBeams(true);
}
