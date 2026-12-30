// №21. В кадре остаётся тот же Утюг, с его одеждой. Капсула не едет
// сквозь препятствия вместе с постановочной камерой и остаётся для повтора.
#include "PosadkaWalker.h"
#include "PosadkaMode.h"
#include "PosadkaHero.h"
#include "PosadkaWardPush.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "ProceduralMeshComponent.h"

bool APosadkaWalker::ActWard(const APosadkaMode* Mode)
{
    if (Mode && Mode->Walker==this && Mode->bChapters && Mode->WardRun.Open() &&
        Mode->WardRun.Ready && IsValid(Mode->WardBase) && Hero->HasRole(true))
    {
        if (Mode->WardRun.T<=0.) bWardBlocked=false;
        const auto& Base=Mode->WardBase->GetComponentTransform();
        const auto Feet=Base.TransformPositionNoScale(FVector(0.,PosadkaWard::AtHead,0.));
        Hero->SetWorldLocationAndRotation(Feet,Base.TransformRotation(FRotator(0.,90.,0.).Quaternion()));
        if (!Hero->IsVisible()) Hero->SetVisibility(true,true);
        Hero->WardTake(Mode->WardRun);
        bOnWard=true;
        return true;
    }
    if (bOnWard)
    {
        Hero->SetRelativeLocationAndRotation(FVector(0.,0.,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()),
            FRotator::ZeroRotator);
        Hero->SetVisibility(bThirdPerson,true);
        bOnWard=bWardBlocked=false;
    }
    return false;
}

bool APosadkaWalker::WardCamera(FMinimalViewInfo& Out)
{
    const auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (!bOnWard || !Mode || Mode->Walker!=this || !Mode->bChapters || !Mode->WardRun.Open() ||
        !Mode->WardRun.Ready || !IsValid(Mode->WardBase) || !IsValid(Mode->ClinicCart)) return false;
    if (bWardBlocked || !Hero->HasRole(true)) return false;
    const auto& Base=Mode->WardBase->GetComponentTransform();
    const auto Shot=Mode->WardRun.Frame();
    const FVector Eye=Base.TransformPositionNoScale(FVector(Shot.X,Shot.Y,Shot.Z));
    const FVector Focus=Base.TransformPositionNoScale(FVector(Shot.A,Shot.B,Shot.C));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaWardView),false,this);
    Query.AddIgnoredActor(Mode->ClinicCart);
    if (GetWorld()->SweepTestByChannel(Focus,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(5.f),Query))
    {
        bWardBlocked=true;
        return false;
    }
    Out.Location=Eye;
    Out.Rotation=(Focus-Eye).Rotation();
    Out.FOV=float(Shot.Fov);
    Out.bConstrainAspectRatio=true;
    Out.AspectRatio=2.39f;
    return true;
}
