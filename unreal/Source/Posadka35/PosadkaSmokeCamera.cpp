// Камера вставки не сдвигает капсулу. Если между замком и объективом
// препятствие, сохраняем свободную камеру до завершения попытки.
#include "PosadkaWalker.h"
#include "PosadkaMode.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"

bool APosadkaWalker::YardCamera(FMinimalViewInfo& Out)
{
    const auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (!Mode || Mode->Walker!=this || !Mode->bChapters || !Mode->AshYard.Insert() ||
        !Mode->AshYard.AtGate || !Mode->AshYard.Ready || !IsValid(Mode->YardFence))
    {
        bYardBlocked=false;
        return false;
    }
    // R из фазы промаха начинает новую попытку без выхода из вставки.
    if (Mode->AshYard.Now==PosadkaSmoke::Step::Listen && Mode->AshYard.T==0.) bYardBlocked=false;
    if (bYardBlocked) return false;
    const auto& Root=Mode->YardFence->GetActorTransform();
    const auto Shot=Mode->AshYard.Frame();
    const FVector Eye=Root.TransformPositionNoScale(FVector(Shot.X,Shot.Y,Shot.Z));
    const FVector Focus=Root.TransformPositionNoScale(FVector(Shot.A,Shot.B,Shot.C));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaYardView),false,this);
    Query.AddIgnoredActor(Mode->YardFence);
    if (GetWorld()->SweepTestByChannel(Focus,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(5.f),Query))
    {
        bYardBlocked=true;
        return false;
    }
    Out.Location=Eye;
    Out.Rotation=(Focus-Eye).Rotation();
    Out.FOV=float(Shot.Fov);
    Out.bConstrainAspectRatio=true;
    Out.AspectRatio=2.39f;
    return true;
}
