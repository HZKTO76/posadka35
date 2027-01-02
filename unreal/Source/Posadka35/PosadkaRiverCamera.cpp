// Предметная вставка во время взаимодействия. Точку обзора игрок не покидает.
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaMode.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/World.h"

bool APosadkaWalker::RiverCamera(FMinimalViewInfo& Out)
{
    const auto* Mode=GetWorld()->GetAuthGameMode<APosadkaMode>();
    if (!Mode || Mode->Walker!=this || !Mode->bChapters || !Mode->River.Open() ||
        Mode->River.Now==PosadkaRiver::Beat::Review)
    {
        bRiverBlocked=false;
        return false;
    }
    using PosadkaRiver::Beat;
    const auto& V=Mode->River;
    if (V.T<=0.) bRiverBlocked=false; // R начинает новый дубль, проверяем проход заново.
    const bool Lock=V.Now==Beat::Locker;
    if (bRiverBlocked || (!Lock && V.Now!=Beat::Ramp)) return false;
    const auto* Set=Lock ? Mode->RiverStore:Mode->RiverPier;
    if (!IsValid(Set)) return false;
    const auto& Root=Set->GetActorTransform();
    const auto Shot=V.Frame();
    const FVector Eye=Root.TransformPositionNoScale(FVector(Shot.X,Shot.Y,Shot.Z));
    const FVector Focus=Root.TransformPositionNoScale(FVector(Shot.A,Shot.B,Shot.C));
    FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaRiverView),false,this);
    Query.AddIgnoredActor(Set);
    if (GetWorld()->SweepTestByChannel(Focus,Eye,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(5.f),Query))
    {
        bRiverBlocked=true;
        return false;
    }
    // Герой может стоять между объективом и дверцей. Обычная CalcCamera
    // вернёт актуальную позу в третьем лице при выходе из вставки.
    if (IsValid(Hero) && Hero->IsVisible()) Hero->SetVisibility(false,true);
    Out.Location=Eye;
    Out.Rotation=(Focus-Eye).Rotation();
    Out.FOV=float(Shot.Fov);
    Out.bConstrainAspectRatio=true;
    Out.AspectRatio=2.39f;
    return true;
}
