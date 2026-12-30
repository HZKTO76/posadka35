// Проба у малярки в реальных координатах обоих пеших акторов.
// Вариант без выхода из салона остаётся доступен через Enter.
#include "PosadkaMode.h"
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "CollisionQueryParams.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

void APosadkaMode::TickProof(float Dt)
{
    using namespace PosadkaStory;
    const bool bHeld=Driver->IsInputKeyDown(EKeys::E);
    const auto Press=[this](const FKey& Key){return Driver->WasInputKeyJustPressed(Key);};
    if (bMap || bGarage || !bStory || Story.Mode!=Phase::Travel ||
        (Story.Place!=Stop::Paint && Trial.Next()!=Instruction::Print) ||
        !IsValid(Walker) || !IsValid(Companion) || !IsValid(Car) || IsValid(Kros) ||
        Variant!=PosadkaLineup::Torp || Pursuit.Stars || Car->TyreState().Overturned ||
        !Car->IsParked() || !Walker->HoldsCar(Car) ||
        Driver->GetPawn()!=Walker || Driver->GetViewTarget()!=Walker ||
        Press(EKeys::M) || Press(EKeys::F) || Press(EKeys::Q) || Press(EKeys::R) ||
        Press(EKeys::F6) || Press(EKeys::PageDown) || Press(EKeys::BackSpace))
    {
        Trial.Cancel(bHeld);
        return;
    }
    const double Metres=StoryDistance(Stop::Paint);
    if (!(Metres>=0. && Metres<=Campaign::Radius(Stop::Paint)))
    {
        Trial.Cancel(bHeld);
        return;
    }

    Sighting S;
    S.Down=bHeld;
    if (Story.Place==Stop::Paint)
    {
        const bool bDriver=Story.Lead==Story.StationDriver;
        const auto Local=[this](const APosadkaWalker* Who)
        {
            const FVector V=Car->GetActorTransform().InverseTransformPosition(Who->GetActorLocation());
            return Mark{V.X,V.Y,V.Z};
        };
        S.Driver=Local(bDriver ? Walker:Companion);
        S.Camera=Local(bDriver ? Companion:Walker);
        S.Following=Companion->Follows();
        S.FirstPerson=!Walker->ThirdPerson();
        // Живые капсулы на опоре. Не даём засчитать E в кадре смены
        // камеры, прыжка или передачи управления даже при нулевой скорости.
        S.Still=!Press(EKeys::Tab) && !Press(EKeys::SpaceBar) && !Press(EKeys::V) &&
            !Press(EKeys::O) && Walker->GetVelocity().SizeSquared()<=25. &&
            Companion->GetVelocity().SizeSquared()<=25. && Walker->CanHandOver(Companion,Driver);
        if (!bDriver && Trial.Marked() && S.FirstPerson && S.Still)
        {
            const FVector Eye=Walker->GetPawnViewLocation();
            const FVector Plate=Car->Body->GetComponentTransform().TransformPosition(
                FVector(Proof::PlateX,0.,Proof::PlateZ));
            S.Aim=FVector::DotProduct((Plate-Eye).GetSafeNormal(),Walker->GetControlRotation().Vector());
            FCollisionQueryParams Query(SCENE_QUERY_STAT(PosadkaPhoto),false,Walker);
            Query.AddIgnoredActor(Car);
            S.Clear=!GetWorld()->LineTraceTestByChannel(Eye,Plate,ECC_Visibility,Query);
            // Центр может быть в щели между двумя препятствиями. В момент
            // экспозиции проверяем ещё четыре точки внутри рамки 52 × 11 см.
            if (S.Down && S.Clear && S.Aim>=Proof::AimLimit)
            {
                for (double Y:{-23.,23.}) for (double Z:{-4.,4.})
                {
                    const FVector Corner=Car->Body->GetComponentTransform().TransformPosition(
                        FVector(Proof::PlateX,Y,Proof::PlateZ+Z));
                    if (S.Clear && GetWorld()->LineTraceTestByChannel(Eye,Corner,ECC_Visibility,Query))
                        S.Clear=false;
                }
            }
        }
    }
    if (Trial.Tick(Story,S,Dt)) RecordLead();
}
