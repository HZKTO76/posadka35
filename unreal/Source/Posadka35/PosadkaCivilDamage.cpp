// Кузов машины потока получает собственную решётку только при первом ударе.
// Скрытие в гараже оставляет на месте и деформацию, и фазу движения балок.
#include "PosadkaCivilCar.h"
#include "PosadkaDebrisWorld.h"
#include "PosadkaPanelClock.h"
#include "PosadkaBodies.h"
#include "PosadkaDamageGpu.h"
#include "PosadkaPanels.h"

#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"

struct FPosadkaCivilDamage
{
    PosadkaSoft::Body Shell;
    PosadkaDamage::Field Grid;
    PosadkaPanels::Rack Rack;
    PosadkaDamage::Field PanelBuffer;
    PosadkaDamage::PanelCache State[PosadkaPanels::Rack::Count];
    unsigned LastSupport=0;
    PosadkaPanels::Frame Previous{};
    double Remainder=0.;
    bool Changed=false;
};

// В цельном кузове тормоза уже есть. После перехода на разрезанный
// кузов они следуют за ступицей, сохраняя поворот без качения шины.
bool APosadkaCivilCar::MountBrakes()
{
    for (int32 I=0;I<4;++I)
    {
        if (!BrakeMeshes[I]) continue; // У импортированных машин тормоза не вырезаны.
        auto* Part=NewObject<UStaticMeshComponent>(this);
        if (!Part) return false;
        Brakes[I]=Part;
        Part->SetupAttachment(GetRootComponent());
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetStaticMesh(BrakeMeshes[I]);
        Part->SetRelativeLocationAndRotation(Wheels[I]->GetRelativeLocation(),FQuat(FVector::UpVector,WheelAngle[I]));
        Part->RegisterComponent();
        if (!Part->IsRegistered()) return false;
    }
    return true;
}

void APosadkaCivilCar::Strike(const PosadkaSoft::Body& Source,const PosadkaSoft::Vec& Point,
                              const PosadkaSoft::Vec& Normal,double Speed,double Width,double Slip)
{
    if (Dents)
    {
        // При повторном контакте оставляем остаточную пластику именно этого кузова.
        if (!Dents->Shell.Hit(Point,Normal,Speed,Width,Slip)) return;
        Dents->Rack.Hit(PosadkaPanels::Profile(Variant,VehicleIndex),Point,Normal,Speed,Width,Slip);
        Dents->Grid.CopyScratches(Dents->Rack.Wear);
        return;
    }
    if (!DriveMesh || Radius<=0. || Speed<1.5 || Source.Rest().size()!=PosadkaDamage::Field::Count) return;
    auto Next=MakeShared<FPosadkaCivilDamage>();
    const FVector Start=GetActorLocation()*.01;
    Next->Previous={Start.X,Start.Y,Start.Z,FMath::DegreesToRadians(GetActorRotation().Yaw),0.,0.,
        PosadkaPanels::StaticScene(this,Pieces,true).Attitude(Body)};
    Next->Shell=Source;
    if (Variant!=VehicleIndex) PosadkaDamage::Bodies::FitShell(Next->Shell,Variant);
    else Next->Shell.Reset();
    Next->Shell.Hit(Point,Normal,Speed,Width,Slip);
    if (!Next->Shell.Active() || !Next->Grid.Init(Next->Shell.Rest()) ||
        !Next->Grid.Update(Next->Shell.Positions())) return;
    Next->Rack.Reset();
    Next->Rack.Hit(PosadkaPanels::Profile(Variant,VehicleIndex),Point,Normal,Speed,Width,Slip);
    Next->Grid.CopyScratches(Next->Rack.Wear);

    CrashField=PosadkaDamage::CreateTexture();
    if (!CrashField) return;
    // Подготавливаем все материалы до замены кузова. У каждой панели своя
    // группа MID — после отрыва на ней останется отдельное поле деформации.
    TArray<UMaterialInterface*> Paint[UE_ARRAY_COUNT(Pieces)+1];
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Paint));++I)
    {
        auto* Component=I ? Pieces[I-1] : Body;
        auto* Mesh=I ? Component->GetStaticMesh() : DriveMesh;
        for (const auto& Slot:Mesh->GetStaticMaterials())
        {
            auto* Instance=UMaterialInstanceDynamic::Create(Slot.MaterialInterface,Component);
            if (!Instance) { CrashField=nullptr; return; }
            Instance->SetTextureParameterValue(TEXT("CrashField"),CrashField);
            Instance->SetScalarParameterValue(TEXT("CrashEnabled"),(I==5 || I==6) ? 0.f : 1.f);
            Paint[I].Add(Instance);
        }
    }
    PosadkaDamage::Upload(CrashField,Next->Grid);
    Dents=MoveTemp(Next);
    for (int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
    {
        for (int32 J=0;J<Paint[I+1].Num();++J) Pieces[I]->SetMaterial(J,Paint[I+1][J]);
        Pieces[I]->SetVisibility(true);
    }
    // Перепривязываем фары только после установки их независимых MID.
    if (!SetPanels(DriveMesh,Paint[0]) || !MountBrakes()) ClearDamage();
}

void APosadkaCivilCar::RefreshDamage()
{
    auto& Grid=Dents->Grid;
    if (!Grid.Update(Dents->Shell.Positions())) { ClearDamage(); return; }
    Dents->Changed=true;

    for (int32 I=0;I<4;++I)
    {
        const auto& P=Rest[I];
        const auto Axle=PosadkaDamage::AtStrut(Grid,I,PosadkaDamage::StrutSite(I,{P.X,P.Y,P.Z}));
        Shift[I]=FVector(Axle.Shift.X,Axle.Shift.Y,Axle.Shift.Z);
        Toe[I]=Axle.Toe;
    }
    // Укорочение по самой выступающей точке каждого бампера. При локальной
    // вмятине у одной фары неповреждённый угол всё ещё задерживает машину.
    double Ends[2]{};
    for (int32 I=0;I<2;++I)
    {
        const double Side=I ? 1. : -1.;
        const double X=BoxCenter.X+Side*BoxHalf.X;
        double Delta=-70.;
        for (double Y : {-66.,-33.,0.,33.,66.})
            for (double Z : {36.,65.})
                Delta=FMath::Max(Delta,Side*Grid.At({X,Y,Z}).X);
        Ends[I]=X+Side*FMath::Min(Delta,6.);
    }
    const FVector Center(.5*(Ends[0]+Ends[1]),0.,BoxCenter.Z);
    const FVector Half(.5*(Ends[1]-Ends[0]),BoxHalf.Y,BoxHalf.Z);
    if (!Half.Equals(Obstacle->GetUnscaledBoxExtent(),.1)) Obstacle->SetBoxExtent(Half,false);
    if (!Center.Equals(Obstacle->GetRelativeLocation(),.1)) Obstacle->SetRelativeLocation(Center);
}

void APosadkaCivilCar::StepPanels(double Dt)
{
    const FVector At=GetActorLocation()*.01;
    const double Yaw=FMath::DegreesToRadians(GetActorRotation().Yaw);
    const PosadkaPanels::StaticScene Streets(this,Pieces,true);
    const PosadkaPanels::Frame Road{At.X,At.Y,At.Z,Yaw,WorldVelocity.X*.01,WorldVelocity.Y*.01,
        Streets.Attitude(Body),WorldVelocity.Z*.01,AngularSpeed};
    auto& Rack=Dents->Rack;
    const bool Changed=PosadkaPanels::Advance(Dents->Remainder,Dt,Dents->Shell,Rack,Dents->Previous,Road,Streets);
    Dents->Previous=Road;
    if (Changed)
    {
        RefreshDamage();
        if (!Dents) return;
    }
    // Поле основы зависит от позы бампера и после сна каркаса.
    if (Dents->Changed || Dents->LastSupport!=Rack.SupportRevision())
    {
        PosadkaDamage::Upload(CrashField,Rack.Foundation(Dents->Grid,Dents->PanelBuffer));
        Dents->LastSupport=Rack.SupportRevision();
    }
    PosadkaDamage::RenderClips(this,ClipMesh,ClipRevision,&Rack);
    PosadkaDamage::RenderSparks(this,SparkMesh,&Rack);

    // В полёте Rack выдаёт позу только относительно курса. Убираем крен и
    // наклон кузова, включая кадры покоя, пока искорёженная машина скользит.
    const FQuat Level=Body->GetComponentQuat().Inverse()*FQuat(FVector::UpVector,Yaw);
    const auto Axis=[](const PosadkaSoft::Vec& V) { return FVector(V.Z,-V.X,V.Y); };
    static_assert(UE_ARRAY_COUNT(PanelFields)==PosadkaPanels::Rack::Count);
    static_assert(UE_ARRAY_COUNT(Pieces)==PosadkaPanels::Rack::Count+1);
    for (int32 I=0;I<PosadkaPanels::Rack::Count;++I)
    {
        auto* Part=Pieces[I<3 ? I : I+1]; // моторный отсек неподвижен
        const auto Pose=Rack.Get(I,Road);
        if (Dents->State[I].Sync(I,Rack,Dents->Grid,Dents->PanelBuffer,Dents->Changed,PanelFields[I]))
            for (int32 J=0;J<Part->GetNumMaterials();++J)
                if (auto* MID=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(J)))
                    MID->SetTextureParameterValue(TEXT("CrashField"),PanelFields[I]);
        if (Pose.Mode==0 && I!=3 && I!=4) continue;
        if (Pose.Mode>=2 && (I==3 || I==4))
        {
            const int32 Side=I-3;
            if (!LostLight[Side])
            {
                LostLight[Side]=true;
                Beams[Side]->SetVisibility(false);
                HeadLens[Side]->SetScalarParameterValue(TEXT("Emission"),0.f);
            }
        }
        const FQuat Parent=Pose.Mode>=2 ? Level : FQuat::Identity;
        const FQuat Turn=FRotationMatrix::MakeFromXZ(Axis(Pose.Forward),Axis(Pose.Up)).ToQuat();
        const FVector Offset=Parent.RotateVector(Axis(Pose.Origin)*100.);
        Part->SetRelativeLocationAndRotation(Offset,Parent*Turn);
        if ((I==3 || I==4) && Pose.Mode<2)
        {
            const int32 Side=I-3;
            const FQuat Aim=FRotator(-3.1,Side ? 4. : -4.,0.).Quaternion();
            Beams[Side]->SetRelativeLocationAndRotation(Offset+Turn.RotateVector(LampBase[Side]),Turn*Aim);
        }
    }
    Dents->Changed=false;
}

void APosadkaCivilCar::ClearDamage()
{
    if (!Dents) return;
    Dents.Reset();
    PosadkaDamage::RenderClips(this,ClipMesh,ClipRevision,nullptr);
    PosadkaDamage::RenderSparks(this,SparkMesh,nullptr);
    for (bool& Lost:LostLight) Lost=false;
    SetPanels(TrafficMesh,TrafficPaint);
    for (auto& Field:PanelFields) Field=nullptr;
    for (auto* Part:Pieces)
    {
        Part->SetVisibility(false);
        Part->SetRelativeLocationAndRotation(FVector::ZeroVector,FQuat::Identity);
        for (int32 J=0;J<Part->GetNumMaterials();++J) Part->SetMaterial(J,nullptr);
    }
    CrashField=nullptr;
    Obstacle->SetRelativeLocation(BoxCenter);
    Obstacle->SetBoxExtent(BoxHalf,false);
    for (int32 I=0;I<2;++I)
        Beams[I]->SetRelativeLocationAndRotation(LampBase[I],FRotator(-3.1,I ? 4. : -4.,0.));
    for (int32 I=0;I<4;++I)
    {
        if (Brakes[I]) Brakes[I]->DestroyComponent();
        Brakes[I]=nullptr;
        Shift[I]=FVector::ZeroVector;
        Toe[I]=0.;
        SetWheel(I,Rest[I],0.,0.);
    }
}

// Только -PosadkaSmoke. Запускаем удар после загрузки настоящих мешей и MID.
bool APosadkaCivilCar::TestDamage(const PosadkaSoft::Body& Source,TSet<UTexture2D*>& Fields)
{
    const auto Stock=[this]()
    {
        if (IsDamaged() || CrashField || Body->GetStaticMesh()!=TrafficMesh ||
            Body->GetNumMaterials()!=TrafficPaint.Num() || !HeadLens[0] || !TailLens ||
            HeadLens[0]!=HeadLens[1] || LostLight[0] || LostLight[1]) return false;
        for (auto* Field:PanelFields) if (Field) return false;
        for (auto* Part:Brakes) if (Part) return false;
        for (const auto* Part:Pieces)
        {
            if (!Part->GetStaticMesh() || Part->IsVisible() ||
                !Part->GetRelativeTransform().Equals(FTransform::Identity,.001)) return false;
            for (int32 J=0;J<Part->GetNumMaterials();++J)
                if (Part->GetMaterial(J)!=Part->GetStaticMesh()->GetMaterial(J)) return false;
        }
        for (int32 I=0;I<TrafficPaint.Num();++I)
            if (Body->GetMaterial(I)!=TrafficPaint[I]) return false;
        return true;
    };
    if (!Stock() || !DriveMesh || DriveMesh==TrafficMesh) return false;
    auto* OriginalHead=HeadLens[0];
    auto* OriginalTail=TailLens;
    const int32 Previous=LensMask;
    SetWheel(1,Rest[1]+FVector(0,0,2.),.27,2.4);
    Strike(Source,{-.58,.45,2.15},{0,0,-1},19.,.19);
    if (!Dents) return false;
    StepPanels(.1);
    const bool Impact=[&]()
    {
        if (!Dents || !CrashField || Fields.Contains(CrashField) ||
            CrashField->GetSizeX()!=PosadkaDamage::Field::Width || CrashField->GetSizeY()!=PosadkaDamage::Field::Rows ||
            CrashField->SRGB || Body->GetStaticMesh()!=DriveMesh || Dents->Grid.At({204,58,50}).X>=-7. ||
            Shift[1].X>=-1. || (!LostLight[1] && Beams[1]->GetRelativeLocation().Equals(LampBase[1],1.)) ||
            HeadLens[0]==HeadLens[1] || HeadLens[0]==OriginalHead || HeadLens[1]==OriginalHead || TailLens==OriginalTail) return false;
        Fields.Add(CrashField);
        for (int32 I=0;I<4;++I)
        {
            const auto* Part=Brakes[I];
            if (!BrakeMeshes[I])
            {
                if (Part) return false;
                continue;
            }
            if (!Part || Part->GetStaticMesh()!=BrakeMeshes[I] || !Part->IsRegistered() ||
                Part->GetAttachParent()!=GetRootComponent() ||
                !Part->GetRelativeLocation().Equals(Wheels[I]->GetRelativeLocation(),.01) ||
                !Part->GetRelativeTransform().GetRotation().Equals(FQuat(FVector::UpVector,I==1 ? .27 : WheelAngle[I]),.001))
                return false;
            const FVector Hub=Rest[I]+Shift[I]+FVector(0,0,-3.);
            const double Angle=(I<2 ? -.24 : 0.)+Toe[I];
            SetWheel(I,Hub,Angle,1.7);
            if (!Part->GetRelativeLocation().Equals(Hub,.01) ||
                !Part->GetRelativeTransform().GetRotation().Equals(FQuat(FVector::UpVector,Angle),.001)) return false;
        }
        const auto& Slots=DriveMesh->GetStaticMaterials();
        if (Body->GetNumMaterials()!=Slots.Num()) return false;
        bool Rear=false;
        for (int32 I=0;I<Slots.Num();++I)
        {
            auto* M=Cast<UMaterialInstanceDynamic>(Body->GetMaterial(I));
            if (!M || M->GetOuter()!=Body || M->K2_GetTextureParameterValue(TEXT("CrashField"))!=CrashField ||
                M->K2_GetScalarParameterValue(TEXT("CrashEnabled"))<.5f) return false;
            if (M==HeadLens[0] || M==HeadLens[1]) return false;
            if (M==TailLens) Rear=Slots[I].MaterialSlotName==FName(*FString::Printf(TEXT("MI_4_%d"),I));
        }
        if (!Rear) return false;
        const auto Optics=[this]()
        {
            Lights(true,true);
            if (TailLens->K2_GetScalarParameterValue(TEXT("Emission"))<=0.f) return false;
            for (int32 I=0;I<2;++I)
            {
                const bool Lost=Dents->Rack.Get(I+3,{}).Mode>=2;
                const auto* Lamp=Pieces[I+4];
                auto* Lens=HeadLens[I];
                if (LostLight[I]!=Lost || !Lens || Lens->GetOuter()!=Lamp ||
                    (Lens->K2_GetScalarParameterValue(TEXT("Emission"))>0.f)==Lost ||
                    Beams[I]->IsVisible()!=(!Lost && BeamPower>0.f)) return false;
                const auto& LampSlots=Lamp->GetStaticMesh()->GetStaticMaterials();
                bool Found=false;
                for (int32 J=0;J<LampSlots.Num();++J)
                    if (Lamp->GetMaterial(J)==Lens)
                        Found=LampSlots[J].MaterialSlotName==FName(*FString::Printf(TEXT("MI_3_%d"),J));
                if (!Found) return false;
            }
            return true;
        };
        if (!Optics()) return false;
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
        {
            const auto* Part=Pieces[I];
            const bool Rigid=I==4 || I==5;
            const int32 K=I<3 ? I : I-1;
            const bool Own=I!=3 && (Dents->Rack.HasLive(K) || Dents->Rack.Frozen(K));
            auto* Expected=Own ? PanelFields[K] : CrashField;
            if (!Expected || (Own && Expected==CrashField)) return false;
            if (!Part->IsVisible() || Part->GetNumMaterials()==0) return false;
            for (int32 J=0;J<Part->GetNumMaterials();++J)
            {
                auto* M=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(J));
                if (!M || M->GetOuter()!=Part || M->K2_GetTextureParameterValue(TEXT("CrashField"))!=Expected ||
                    (M->K2_GetScalarParameterValue(TEXT("CrashEnabled"))>.5f)==Rigid) return false;
            }
        }
        // Повторный широкий удар вырывает фары, капот и передний бампер.
        // У оторванных панелей, кроме жёстких фар, свои поля деформации.
        Strike(Source,{0,.45,2.15},{0,0,-1},33.,1.2);
        for (int32 K=0;K<3;++K)
        {
            StepPanels(.1);
            if (!Dents) return false;
        }
        if (!PanelFields[0] || !PanelFields[1] || PanelFields[2] || PanelFields[3] ||
            PanelFields[4] || !LostLight[0] || !LostLight[1] || !Optics()) return false;
        for (int32 I=0;I<int32(UE_ARRAY_COUNT(Pieces));++I)
        {
            const int32 K=I<3 ? I : I-1;
            auto* Texture=I==3 ? nullptr : PanelFields[K];
            const bool Frozen=I!=3 && Dents->Rack.Frozen(K);
            if (I!=3 && (Frozen || Dents->Rack.HasLive(K))!=bool(Texture)) return false;
            if (I!=3 && Dents->State[K].Frozen!=Frozen) return false;
            if (Texture)
            {
                if (Fields.Contains(Texture) || (Frozen && Pieces[I]->GetRelativeTransform().Equals(FTransform::Identity,.001)))
                    return false;
                Fields.Add(Texture);
            }
            else Texture=CrashField;
            for (int32 J=0;J<Pieces[I]->GetNumMaterials();++J)
            {
                auto* M=Cast<UMaterialInstanceDynamic>(Pieces[I]->GetMaterial(J));
                if (!M || M->K2_GetTextureParameterValue(TEXT("CrashField"))!=Texture ||
                    (M->K2_GetScalarParameterValue(TEXT("CrashEnabled"))>.5f)==(I==4 || I==5)) return false;
            }
        }
        Lights(false,false);
        if (TailLens->K2_GetScalarParameterValue(TEXT("Emission"))!=0.f) return false;
        return Optics();
    }();
    if (Previous>=0) Lights((Previous&1)!=0,(Previous&2)!=0);
    ClearDamage();
    if (!Impact || !Stock() || HeadLens[0]!=OriginalHead || TailLens!=OriginalTail ||
        !Obstacle->GetRelativeLocation().Equals(BoxCenter,.01) ||
        !Obstacle->GetUnscaledBoxExtent().Equals(BoxHalf,.01)) return false;
    for (int32 I=0;I<4;++I)
        if (!Shift[I].IsNearlyZero() || Toe[I]!=0. || !Wheels[I]->GetRelativeLocation().Equals(Rest[I],.01))
            return false;
    for (int32 I=0;I<2;++I)
        if (!Beams[I]->GetRelativeLocation().Equals(LampBase[I],.01)) return false;
    return true;
}
