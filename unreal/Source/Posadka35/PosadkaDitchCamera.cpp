#include "PosadkaWalker.h"
#include "PosadkaMode.h"
#include "PosadkaHero.h"
#include "PosadkaCivilCar.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

// В начале игрок делает шаг к двери, затем видны обе руки и выражение лица.
// При препятствии возвращаем обычный вид до окончания попытки.
bool APosadkaWalker::DitchCamera(FMinimalViewInfo& Out)
{
    const auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (!Mode || Mode->Walker!=this || !Mode->bChapters || !Mode->Ditch.Pull)
    {
        bLatchBlocked=false;
        return false;
    }
    if (Mode->Ditch.T<.86 || bLatchBlocked || !IsValid(Mode->LostCar) || !HasHero()) return false;
    const auto Cabin=Mode->LostCar->GetActorTransform();
    const auto Aim=Cabin.TransformPositionNoScale(FVector(14,100,118.5));
    const auto Eye=Cabin.TransformPositionNoScale(FVector(-241,158,184));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaLatchView),false,this);
    Query.AddIgnoredActor(Mode->LostCar);
    if (GetWorld()->SweepTestByChannel(Aim,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(9.f),Query))
    {
        bLatchBlocked=true;
        return false;
    }
    int32 Width=0,Height=0;
    if (auto* PC=Cast<APlayerController>(GetController())) PC->GetViewportSize(Width,Height);
    const double Scale=Height>0 ? FMath::Max(1.,double(Width)/Height*500./840.):1.;
    Out.Location=Eye;
    Out.Rotation=(Aim-Eye).Rotation();
    Out.FOV=float(FMath::RadiansToDegrees(2.*FMath::Atan(18.*Scale/46.)));
    if (!bMomentVisible)
    {
        Hero->SetVisibility(true,true);
        bMomentVisible=true;
    }
    return true;
}
