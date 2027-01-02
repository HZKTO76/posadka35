// №22. Штатный дорожный тик на время поездки уступает управление главе.
#include "PosadkaMode.h"
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "PosadkaCivilCar.h"
#include "PosadkaPassAudio.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void APosadkaMode::WestStream(bool Run)
{
    bool RouteFailed=false;
    if (Run && IsValid(WestVan) && Error.IsEmpty())
    {
        if (!bWestStream)
        {
            bWestStream=true;
            // Слоты потока, часы и повреждения сохраняются. Hide также
            // снимает коллизию и выключает фары оставшихся у ЦРБ машин.
            if (IsValid(PassAudio)) PassAudio->Silence();
            for (auto* Civil:Civilians) if (IsValid(Civil)) Civil->Hide();
            for (auto* Unit:Patrols) if (IsValid(Unit)) Unit->Hide();
        }
        Stream(WestVan->GetActorLocation(),false);
        if (Error.IsEmpty()) return;
        RouteFailed=true;
        UE_LOG(LogTemp,Warning,TEXT("West: прервана поездка, ошибка загрузки маршрута: %s"),*Error);
    }
    if (!bWestStream) return;
    bWestStream=false;
    if (!IsValid(Walker) && !IsValid(Car)) return;
    // Восстанавливаемся только после собственной ошибки Stream. Посторонняя
    // ошибка остаётся фатальной. ChapterWarning управляет записью журнала.
    const auto Cause=Error;
    if (!Cause.IsEmpty()) Error.Reset();
    Stream(IsValid(Walker) ? Walker->GetActorLocation() : Car->GetActorLocation(),true);
    if (!Cause.IsEmpty() && (!RouteFailed || !Error.IsEmpty()))
    {
        if (Error.IsEmpty()) Error=Cause;
        else Error=Cause+TEXT(" | Возврат к ЦРБ: ")+Error;
        return;
    }
    if (RouteFailed)
    {
        // Признак загруженной плитки сам по себе не гарантирует коллизию.
        // На стоянке проверяем асфальт у ног и под Читыркой, без реквизита.
        auto* World=GetWorld();
        const auto Supported=[&](FVector Feet)
        {
            FCollisionQueryParams Query(SCENE_QUERY_STAT(WestReturnFloor),true,Car);
            Query.AddIgnoredActor(ClinicCart);
            Query.AddIgnoredActor(WestVan);
            FHitResult Hit;
            const FVector Up(0.,0.,30.);
            return World && World->LineTraceSingleByObjectType(Hit,Feet+Up,Feet-Up,
                FCollisionObjectQueryParams(ECC_WorldStatic),Query) && !Hit.bStartPenetrating &&
                Hit.ImpactNormal.Z>=.83 && FMath::Abs(Hit.ImpactPoint.Z-Feet.Z)<=20.;
        };
        if (!IsValid(Driver) || !IsValid(Car) || !IsValid(Walker) || !IsValid(PassAudio) ||
            !IsValid(Walker->GetCapsuleComponent()) || !Supported(Car->GetActorLocation()) ||
            !Supported(Walker->GetActorLocation()-FVector(0.,0.,Walker->GetCapsuleComponent()->GetScaledCapsuleHalfHeight())))
        {
            Error=Cause+TEXT(" | Не подтверждён безопасный возврат на стоянку у ЦРБ");
            return;
        }
        Driver->ClientMessage(TEXT("Не удалось загрузить маршрут. Возврат к ЦРБ. Можно повторить поездку."));
    }
    if (Error.IsEmpty() && IsValid(Car) && IsValid(Driver) && IsValid(PassAudio) && (!Walker || IsValid(Walker)))
        UpdateTraffic(0.f,false);
}
