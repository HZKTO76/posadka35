// Запросы выполняются на игровом потоке, как для подвески.
// Общая адаптация для кузова игрока, потока и экипажей ДПС.
#pragma once
#include "PosadkaPanels.h"
#include "PosadkaPanelData.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace PosadkaPanels
{
class StaticScene final : public Scene
{
    UWorld* World;
    const AActor* Owner;
    UStaticMeshComponent* const* Parts;
    bool Civil,Parked;
public:
    StaticScene(const AActor* Actor,UStaticMeshComponent* const* SkinParts,bool Traffic,bool Garage=false)
        : World(Actor->GetWorld()),Owner(Actor),Parts(SkinParts),Civil(Traffic),Parked(Garage) {}
    Pose Attitude(const USceneComponent* Body) const
    {
        const FQuat Level=FRotator(0.,Owner->GetActorRotation().Yaw,0.).Quaternion().Inverse();
        return Basis(Level*Body->GetComponentQuat(),
            Level.RotateVector(Body->GetComponentLocation()-Owner->GetActorLocation()));
    }
    static Pose Basis(const FQuat& Bank,FVector Offset)
    {
        const auto Three=[](FVector P){ return Vec{-P.Y,P.Z,P.X}; };
        return {Three(Offset)*.01,
            Three(Bank.RotateVector(-FVector::RightVector)),Three(Bank.RotateVector(FVector::UpVector)),
            Three(Bank.RotateVector(FVector::ForwardVector))};
    }
    bool Flat() const override { return Parked; }
    std::vector<Vec> Skin(int I) const override
    {
        // У потока в массив дополнительно включён несъёмный моторный отсек.
        const auto* Part=Parts[Civil && I>=3 ? I+1:I];
        auto* Mesh=Part ? Part->GetStaticMesh():nullptr;
        if (!Mesh) return {};
        const auto* Data=Cast<UPosadkaPanelData>(Mesh->GetAssetUserDataOfClass(UPosadkaPanelData::StaticClass()));
        if (!Data) return {};
        std::vector<Vec> Out;
        Out.reserve(Data->Samples.Num());
        for (const auto& P:Data->Samples) Out.push_back({P.X*.001,P.Y*.001,P.Z*.001});
        return Out;
    }
    bool TraceHood(Vec From,Vec To,unsigned Key,Plane& Hit) const override
    {
        const auto Cm=[](Vec P){ return FVector(P.Z,-P.X,P.Y)*100.; };
        const auto Three=[](FVector P){ return Vec{-P.Y,P.Z,P.X}; };
        // Та же простая коллизия, что и в MoveSwept. Обратную сторону
        // стойки нельзя искусственно развернуть к листу.
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaHoodSlide),false,Owner);
        FHitResult Result;
        if (!World || !World->LineTraceSingleByObjectType(Result,Cm(From),Cm(To),
            FCollisionObjectQueryParams(ECC_WorldStatic),Params) || Result.bStartPenetrating ||
            !Result.GetComponent() || Result.GetComponent()->GetUniqueID()!=Key) return false;
        Hit={Three(Result.ImpactPoint)*.01,Three(Result.ImpactNormal)};
        return true;
    }
    bool Trace(Vec From,Vec To,Plane& Hit) const override
    {
        const auto Cm=[](Vec P){ return FVector(P.Z,-P.X,P.Y)*100.; };
        const auto Three=[](FVector P){ return Vec{-P.Y,P.Z,P.X}; };
        const FCollisionQueryParams Params(SCENE_QUERY_STAT(PosadkaDebris),true,Owner);
        const FCollisionObjectQueryParams Objects(ECC_WorldStatic);
        FHitResult Result;
        if (!World || !World->LineTraceSingleByObjectType(Result,Cm(From),Cm(To),Objects,Params)) return false;
        const Vec N=Three(Result.ImpactNormal);
        if (N.Squared()<.5) return false;
        Hit={Three(Result.ImpactPoint)*.01,N*((N.Dot(To-From)>0.?-1.:1.)/std::sqrt(N.Squared()))};
        return true;
    }
};
}
