#include "PosadkaKros.h"
#include "PosadkaCar.h"
#include "PosadkaCarry.h"
#include "PosadkaCarryStep.h"
#include "PosadkaCarryCamera.h"
#include "PosadkaGait.h"
#include "PosadkaKasperBlink.h"
#include "PosadkaKasperSeat.h"
#include "PosadkaKasperTongue.h"
#include "PosadkaOral.h"
#include "PosadkaRigStreams.h"
#include "PosadkaUtug.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
FVector KrosVector(PosadkaRig::Vec P) { return FVector(P.X,P.Y,P.Z); }

void KrosCamera(UCameraComponent* Lens,float Time)
{
    const auto Shot=PosadkaCarry::WalkingCamera(Time);
    const FVector Eye=KrosVector(Shot.Eye);
    Lens->SetRelativeLocationAndRotation(Eye,(KrosVector(Shot.Aim)-Eye).Rotation());
    Lens->SetFieldOfView(Shot.HorizontalFov());
}

// Опора в плоскости сцены. Высота поднятой ноги не должна позволить
// принять ступеньку за продолжение проезжей части.
bool KrosFooting(UWorld* World,const FTransform& Stage,const FVector& Normal,
                 const FCollisionQueryParams& Query)
{
    constexpr int Samples=54;
    const FCollisionObjectQueryParams Ground(ECC_WorldStatic);
    PosadkaRig::Vec Last[2]{};
    for (int I=0;I<=Samples;++I)
    {
        const auto Motion=PosadkaCarry::At(PosadkaCarry::WalkEnd*I/Samples);
        for (int Side=0;Side<2;++Side)
        {
            const auto Ankle=Motion.Ankles[Side];
            const auto Delta=Ankle+Last[Side]*(-1.f);
            if (I && I<Samples && Delta.X*Delta.X+Delta.Y*Delta.Y<16.f) continue;
            Last[Side]=Ankle;
            // Обе подошвы развёрнуты наружу на 13°. Проверяем пятку,
            // края опоры перед носком и сам носок в сантиметрах.
            constexpr double C=.974370065;
            const double S=Side ? .224951054 : -.224951054;
            auto Supported=[&](double X,double Y)
            {
                const FVector P=Stage.TransformPosition(FVector(Ankle.X+C*X-S*Y,Ankle.Y+S*X+C*Y,0.));
                FHitResult Hit;
                return World->LineTraceSingleByObjectType(Hit,P+Normal*12.,P-Normal*12.,Ground,Query) &&
                    !Hit.bStartPenetrating && FVector::DotProduct(Hit.ImpactNormal,Normal)>.995 &&
                    FMath::Abs(FVector::DotProduct(Hit.ImpactPoint-P,Normal))<=.6;
            };
            if (!Supported(-5.,0.) || !Supported(11.,-4.) ||
                !Supported(11.,4.) || !Supported(18.,0.)) return false;
        }
    }
    return true;
}

struct FKrosPortrait
{
    PosadkaRig::Model Model;
    float Bones[27*12]{};
    PosadkaRig::Streams Face,Lashes,Eyes,Suit;
    float Closed=0;
    bool bSettled=false;
    PosadkaCarry::Acting::Smile Smile;

    bool Step(UProceduralMeshComponent* Mesh,float Time,bool bCreate)
    {
        auto& Body=Model.Parts[PosadkaRig::Body];
        const auto Motion=PosadkaCarry::At(FMath::Min(Time,PosadkaCarry::WalkEnd));
        // Всегда исходим из исходного ключа. Фазы шага не накапливают
        // ошибки в костях и не меняют опоры рук или положение глаз.
        float Moving[27*12];
        FMemory::Memcpy(Moving,Bones,sizeof(Moving));
        if (!Motion.Apply(Moving)) return false;
        const auto Rotation=FRotationMatrix::MakeFromXZ(KrosVector(Motion.World({1,0,0},false)),
                                                       KrosVector(Motion.World({0,0,1},false)));
        Mesh->SetRelativeLocationAndRotation(KrosVector(Motion.World({0,0,0},true)),Rotation.ToQuat());
        Suit.Send(Mesh,PosadkaRig::Body,Body,Moving,0,bCreate);
        // Воспоминание можно переиграть с начала. При остановке сохраняем
        // исходные данные, пропуская повторную выгрузку неподвижного костюма.
        bSettled=Time>=PosadkaCarry::WalkEnd;
        return true;
    }

    bool Show(UProceduralMeshComponent* Mesh,bool bUtug,float Time,bool bCreate)
    {
        using namespace PosadkaRig;
        // Поворот глаз Утюга зависит от уже рассчитанной матрицы головы.
        // У Каспера вся посадка переносится компонентом, взгляд остаётся локальным.
        float Previous[24];
        FMemory::Memcpy(Previous,Bones+25*12,sizeof(Previous));
        Model.Gaze(Bones,Time,2,!bUtug);
        if (!bUtug && !PosadkaCarry::Look(Model,Bones)) return false;
        const auto Cue=PosadkaCarry::Acting::At(Time,bUtug);
        PosadkaCarry::Acting::Glance(Model,Bones,bUtug,Cue.Glance);
        auto& Parts=Model.Parts;
        if (bUtug && (bCreate || !bSettled || Time<PosadkaCarry::WalkEnd) && !Step(Mesh,Time,bCreate))
            return false;
        if (bCreate || FMemory::Memcmp(Previous,Bones+25*12,sizeof(Previous)))
            Eyes.Send(Mesh,PosadkaRig::Eyes,Parts[PosadkaRig::Eyes],Bones,0,bCreate);
        const float BlinkAmount=Cue.Lids(bUtug ? PosadkaRig::Blink(Time) : PosadkaKasper::Blink(Time));
        const bool bLids=bCreate || BlinkAmount!=Closed;
        Closed=BlinkAmount;
        const bool bSmile=Smile.Apply(Parts[PosadkaRig::Face],Cue.Smile);
        if (bLids || bSmile)
            Face.Send(Mesh,PosadkaRig::Face,Parts[PosadkaRig::Face],bUtug ? Bones : nullptr,Closed,bCreate);
        if (bLids)
            Lashes.Send(Mesh,PosadkaRig::Lashes,Parts[PosadkaRig::Lashes],bUtug ? Bones : nullptr,Closed,bCreate);
        if (bCreate)
        {
            Streams Fixed;
            if (!bUtug)
            {
                Fixed.Send(Mesh,Body,Parts[Body],nullptr,0,true);
                Model.Parts[Body]={};
            }
            for (const auto LayerIndex:{Hair,Teeth})
                Fixed.Send(Mesh,LayerIndex,Parts[LayerIndex],bUtug ? Bones : nullptr,0,true);
            for (const auto LayerIndex:{Hair,Teeth,Glasses}) Model.Parts[LayerIndex]={};
        }
        return true;
    }

    bool Prepare(UProceduralMeshComponent* Mesh,bool bUtug)
    {
        TArray<uint8> Bytes;
        auto Read=[&](const TCHAR* Name)
        {
            const auto Path=FPaths::ProjectContentDir()/TEXT("PosadkaData/runtime")/Name;
            if (FFileHelper::LoadFileToArray(Bytes,*Path)) return true;
            UE_LOG(LogTemp,Warning,TEXT("Kros: отсутствует %s"),*Path);
            return false;
        };
        if (!Read(bUtug ? TEXT("utug.rig") : TEXT("kasper_melange.rig")) ||
            !Model.Load(Bytes.GetData(),Bytes.Num())) return false;
        if (bUtug)
        {
            PosadkaGait::Library Clips;
            if (!PosadkaUtug::IsWitness(Model) || !Read(TEXT("hero.gait")) ||
                !Clips.Load(Bytes.GetData(),Bytes.Num()) || !PosadkaCarry::Pose(Clips,Bones)) return false;
            PosadkaCarry::LockSoles(Model.Parts[PosadkaRig::Body],Bones);
            PosadkaCarry::FitSuit(Model.Parts[PosadkaRig::Body]);
        }
        else if (!Read(TEXT("kasper_carry.pose")) ||
                 !PosadkaKasper::Seat::Apply(Model,Bytes.GetData(),Bytes.Num(),
                                              PosadkaKasper::Seat::Kind::Carry)) return false;

        if (bUtug) PosadkaOral::Fit(Model,true);
        else PosadkaKasper::FitTongue(Model);
        PosadkaCarry::Acting::BindFace(Model.Parts[PosadkaRig::Face],bUtug,Smile);
        const TCHAR* Names[]={TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Eye"),TEXT("Hair"),TEXT("Detail")};
        static_assert(UE_ARRAY_COUNT(Names)==PosadkaRig::Glasses);
        for (int32 I=0;I<PosadkaRig::Glasses;++I)
        {
            const TCHAR* Folder=bUtug ? TEXT("Utug") : I==PosadkaRig::Body ? TEXT("Kasper/Melange") : TEXT("Kasper");
            const auto Path=FString::Printf(TEXT("/Game/Posadka/%s/M_%s.M_%s"),Folder,Names[I],Names[I]);
            auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path);
            if (!Material)
            {
                UE_LOG(LogTemp,Warning,TEXT("Kros: отсутствует %s"),*Path);
                return false;
            }
            Mesh->SetMaterial(I,Material);
        }
        return Show(Mesh,bUtug,bUtug ? 0.f : PosadkaCarry::Acting::FriendOffset,true) && Mesh->GetNumSections()==PosadkaRig::Glasses;
    }
};
}

struct FPosadkaKrosCast
{
    FKrosPortrait Witness,Friend;
};

APosadkaKros::APosadkaKros()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Stage")));
    Utug=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Utug"));
    Kasper=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Kasper"));
    // Центр сетки Утюга задаёт общую систему пары. Каспер наследует
    // движение целиком, сохраняя относительную посадку на руках.
    Utug->SetupAttachment(GetRootComponent());
    Kasper->SetupAttachment(Utug.Get());
    for (auto* Mesh:{Utug.Get(),Kasper.Get()})
    {
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCastShadow(true);
    }
    Lens=CreateDefaultSubobject<UCameraComponent>(TEXT("Lens"));
    Lens->SetupAttachment(GetRootComponent());
    KrosCamera(Lens,0);
    Lens->bConstrainAspectRatio=true;
    Lens->SetAspectRatio(2.39f);
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    SetActorHiddenInGame(true);
}

bool APosadkaKros::FindStage(const APosadkaCar& Car)
{
    // Для вставки выбираем свободный участок загруженной дороги. Координаты ЗАГСа не привязаны.
    const FVector Forward=Car.GetActorForwardVector().GetSafeNormal2D();
    const FVector Up(0,0,140);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaKrosStage),true,this);
    for (const double Distance:{550.,850.,1150.})
    {
        const FVector Base=Car.GetActorLocation()+Forward*Distance;
        FHitResult Floor;
        if (!GetWorld()->LineTraceSingleByObjectType(Floor,Base+Up,Base-Up,
            FCollisionObjectQueryParams(ECC_WorldStatic),Query) ||
            Floor.bStartPenetrating || Floor.ImpactNormal.Z<.99) continue;
        const auto Rotation=FRotationMatrix::MakeFromZX(Floor.ImpactNormal,Forward).ToQuat();
        const FTransform Stage(Rotation,Floor.ImpactPoint);
        // Включаем начало движения за финальной отметкой и обе фазы опоры.
        if (GetWorld()->OverlapBlockingTestByChannel(Stage.TransformPosition(FVector(0,0,100)),Rotation,
            ECC_Pawn,FCollisionShape::MakeBox(FVector(125,115,94)),Query) ||
            !KrosFooting(GetWorld(),Stage,Floor.ImpactNormal,Query)) continue;
        // Кривая камеры. Проверяем хорды и направление взгляда каждые 0,25 с.
        const auto StartView=PosadkaCarry::WalkingCamera(0);
        auto Blocked=[&](PosadkaRig::Vec A,PosadkaRig::Vec B)
        {
            return GetWorld()->SweepTestByChannel(Stage.TransformPosition(KrosVector(A)),
                Stage.TransformPosition(KrosVector(B)),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeSphere(12.f),Query);
        };
        bool bBlocked=Blocked(StartView.Aim,StartView.Eye);
        auto PreviousEye=StartView.Eye;
        constexpr int Segments=int(PosadkaCarry::Duration*4);
        for (int I=1;I<=Segments && !bBlocked;++I)
        {
            const auto View=PosadkaCarry::WalkingCamera(PosadkaCarry::Duration*I/Segments);
            bBlocked=Blocked(PreviousEye,View.Eye) || Blocked(View.Aim,View.Eye);
            PreviousEye=View.Eye;
        }
        if (bBlocked) continue;
        return SetActorTransform(Stage);
    }
    return false;
}

bool APosadkaKros::PrepareCast(FPosadkaKrosCast& Pair)
{
    return Pair.Witness.Prepare(Utug,true) && Pair.Friend.Prepare(Kasper,false);
}

// Отдельный скрытый актор под -PosadkaPackage. Проверяем создание секций
// и обновление обеих поз без поиска дороги и передачи камеры.
bool APosadkaKros::CheckPackagedCast()
{
    if (CastData) return false;
    auto Pair=MakeShared<FPosadkaKrosCast>();
    return PrepareCast(*Pair) && Pair->Witness.Show(Utug,true,1.f,false) &&
        Pair->Friend.Show(Kasper,false,1.f+PosadkaCarry::Acting::FriendOffset,false);
}

bool APosadkaKros::Start(APosadkaCar* Car,APlayerController* Driver)
{
    if (Driver->GetPawn()!=Car || Driver->GetViewTarget()!=Car || !FindStage(*Car)) return false;
    auto Pair=MakeShared<FPosadkaKrosCast>();
    if (!PrepareCast(*Pair))
    {
        bMissingCast=true;
        return false;
    }
    const auto Place=[](PosadkaRig::Vec In,bool bPoint)
    {
        const auto Out=PosadkaCarry::Place(In,bPoint);
        return FVector(Out.X,Out.Y,Out.Z);
    };
    const auto Rotation=FRotationMatrix::MakeFromXZ(Place({1,0,0},false),Place({0,0,1},false));
    Kasper->SetRelativeLocationAndRotation(Place({0,0,0},true),Rotation.ToQuat());
    Driver->SetViewTarget(this);
    if (Driver->GetViewTarget()!=this) return false;
    Player=Driver;
    Vehicle=Car;
    CastData=Pair;
    bRestoreTick=Car->IsActorTickEnabled();
    Car->SetActorTickEnabled(false);
    // В режиме воспоминания HUD оставляет только субтитры и сигнал шага.
    if (auto* Hud=Driver->GetHUD(); Hud && !Hud->bShowHUD)
    {
        PreviouslyHidden=Hud;
        Hud->bShowHUD=true;
    }
    SetActorHiddenInGame(false);
    UE_LOG(LogTemp,Display,TEXT("POSADKA_KROS_READY utug=1 melange=1 carry=1 walk=1"));
    return true;
}

bool APosadkaKros::Advance(float Time,float CameraTime)
{
    if (!CastData || !Player.IsValid() || !Vehicle.IsValid() ||
        Player->GetViewTarget()!=this || Player->GetPawn()!=Vehicle.Get()) return false;
    if (!(Time>=0 && Time<PosadkaCarry::Duration && CameraTime>=0 && CameraTime<=PosadkaCarry::Duration))
        return false;
    KrosCamera(Lens,CameraTime);
    return CastData->Witness.Show(Utug,true,Time,false) &&
           CastData->Friend.Show(Kasper,false,Time+PosadkaCarry::Acting::FriendOffset,false);
}

void APosadkaKros::Release()
{
    if (!CastData) return;
    SetActorHiddenInGame(true);
    if (Vehicle.IsValid() && bRestoreTick) Vehicle->SetActorTickEnabled(true);
    if (PreviouslyHidden.IsValid()) PreviouslyHidden->bShowHUD=false;
    CastData.Reset();
    UE_LOG(LogTemp,Display,TEXT("POSADKA_KROS_END"));
}

void APosadkaKros::EndViewTarget(APlayerController* PC)
{
    // При внешней смене камеры не перехватываем управление обратно.
    if (Player.Get()==PC) Release();
    Super::EndViewTarget(PC);
}

void APosadkaKros::Stop()
{
    const bool bReturn=CastData.IsValid() && Player.IsValid() && Vehicle.IsValid() &&
        Player->GetViewTarget()==this && Player->GetPawn()==Vehicle.Get();
    Release();
    if (bReturn) Player->SetViewTarget(Vehicle.Get());
}

void APosadkaKros::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Reason==EEndPlayReason::Destroyed) Stop();
    else Release();
    Super::EndPlay(Reason);
}
