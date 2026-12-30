#include "PosadkaWalker.h"
#include "PosadkaMode.h"
#include "PosadkaHero.h"
#include "PosadkaWestStage.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

bool APosadkaWalker::ActWest(const APosadkaMode* Mode)
{
    if (Mode && Mode->bChapters && Mode->Walker==this && Mode->WestRun.Active() &&
        IsValid(Mode->WestVan) && IsValid(Hero))
    {
        if (!bOnWest)
        {
            ConsumeMovementInputVector();
            GetCharacterMovement()->StopMovementImmediately();
            bOnWest=true;
        }
        const bool Visible=Mode->WestRun.LoadTime()<1.14;
        if (Hero->IsVisible()!=Visible) Hero->SetVisibility(Visible,true);
        if (Visible)
        {
            const auto& Base=Mode->WestVan->GetActorTransform();
            Hero->SetWorldLocationAndRotation(Base.TransformPositionNoScale(FVector(-579.,0.,0.)),Base.GetRotation());
            PosadkaWard::Rescue Grip;
            Grip.T=Mode->WestRun.Time;
            Hero->WardTake(Grip);
        }
        return true;
    }
    if (bOnWest)
    {
        if (IsValid(Hero))
        {
            Hero->SetRelativeLocationAndRotation(FVector(0.,0.,-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()),
                FRotator::ZeroRotator);
            Hero->SetVisibility(bThirdPerson,true);
        }
        bOnWest=false;
    }
    return false;
}

bool APosadkaWalker::WestCamera(FMinimalViewInfo& Out)
{
    auto* World=GetWorld();
    const auto* Mode=World ? World->GetAuthGameMode<APosadkaMode>():nullptr;
    if (!Mode || !Mode->bChapters || Mode->Walker!=this || !Mode->WestRun.Active() || !IsValid(Mode->WestVan)) return false;
    const auto& Base=Mode->WestVan->GetActorTransform();
    const auto Shot=PosadkaWest::Shot(Mode->WestRun);
    const auto At=[&](PosadkaWest::Mark P){return Base.TransformPositionNoScale(FVector(P.X,P.Y,P.Z));};
    FVector Eye=At(Shot.Eye),Focus=At(Shot.Look);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(WestView),false,this);
    Query.AddIgnoredActor(Mode->ClinicCart);
    Query.AddIgnoredActor(Mode->WestVan);
    FHitResult Hit;
    if (World->SweepSingleByChannel(Hit,Focus,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(9.f),Query))
    {
        Eye=Hit.Location;
        if ((Eye-Focus).SizeSquared()<300.*300.)
        {
            // Не возвращать взгляд к оставшейся за километры капсуле.
            Eye=At({-31.,0.,368.});
            Focus=At({98.,0.,123.});
        }
    }
    Out.Location=Eye;
    Out.Rotation=(Focus-Eye).Rotation();
    Out.FOV=float(Shot.Fov);
    Out.bConstrainAspectRatio=true;
    Out.AspectRatio=2.39f;
    return true;
}
