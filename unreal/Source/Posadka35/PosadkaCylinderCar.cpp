// №61. На время поездки исходная Читырка остаётся целиком на стоянке.
// Её состояние физики, колёса и пакеты повреждений никогда не пересобираются.
#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaHero.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include <utility>

// Живые компоненты и их материалы принадлежат актору CylinderOwn (UPROPERTY).
// Здесь только доступ режима к ним. Все поля SelectCar, в том числе стекло,
// указатели приборов и закладки мастерской, уходят в отдельную область до
// первой замены меша. Новый каталог использует штатные настройки без профиля.
struct FPosadkaCylinderCar
{
    bool Collision=false,Motor=false;
    FRotator View{};
    FTransform Parking;
    decltype(APosadkaMode::Variant) Variant{};
    decltype(APosadkaMode::Selection) Selection{};
    decltype(APosadkaMode::Model) Model{};
    decltype(APosadkaMode::Rig) Rig{};
    decltype(APosadkaMode::Hood) Hood{};
    decltype(APosadkaMode::Mounted) Mounted{};
    decltype(APosadkaMode::Films) Films{};
    decltype(APosadkaMode::Stickers) Stickers{};
    decltype(APosadkaMode::FleetPaint) FleetPaint{};
    decltype(APosadkaMode::FleetRide) FleetRide{};
    decltype(APosadkaMode::FleetWheels) FleetWheels{};
    decltype(APosadkaMode::bFleetValid) bFleetValid{};
    decltype(APosadkaMode::bWheelsValid) bWheelsValid{};
    decltype(APosadkaMode::Parts) Parts{};
    decltype(APosadkaMode::FleetPanels) FleetPanels{};
    decltype(APosadkaMode::Fitted) Fitted{};
    decltype(APosadkaMode::GaugeNeedles) GaugeNeedles{};
    decltype(APosadkaMode::AppliedBody) AppliedBody{};
    decltype(APosadkaMode::AppliedFace) AppliedFace{};
    decltype(APosadkaMode::AppliedLip) AppliedLip{};
    decltype(APosadkaMode::AppliedWheels) AppliedWheels{};
    decltype(APosadkaMode::AppliedStamped) AppliedStamped{};
    decltype(APosadkaMode::bAppliedStickers) bAppliedStickers{};
    decltype(APosadkaMode::Headlights) Headlights{};
    decltype(APosadkaMode::HeadLens) HeadLens{};
    decltype(APosadkaMode::RightLens) RightLens{};
    decltype(APosadkaMode::TailLens) TailLens{};
    decltype(APosadkaMode::HatchLens) HatchLens{};
    decltype(APosadkaMode::RackLens) RackLens{};
    decltype(APosadkaMode::RackBeam) RackBeam{};
    decltype(APosadkaMode::FogLens) FogLens{};
    decltype(APosadkaMode::FogBeams) FogBeams{};
    decltype(APosadkaMode::BrakeReflections) BrakeReflections{};
    decltype(APosadkaMode::LensMask) LensMask{};
    decltype(APosadkaMode::ManualBeams) ManualBeams{};

    void Exchange(APosadkaMode& M)
    {
        std::swap(Variant,M.Variant);
        std::swap(Selection,M.Selection);
        std::swap(Model,M.Model);
        std::swap(Rig,M.Rig);
        std::swap(Hood,M.Hood);
        std::swap(Mounted,M.Mounted);
        std::swap(Films,M.Films);
        std::swap(Stickers,M.Stickers);
        std::swap(FleetPaint,M.FleetPaint);
        std::swap(FleetRide,M.FleetRide);
        std::swap(FleetWheels,M.FleetWheels);
        std::swap(bFleetValid,M.bFleetValid);
        std::swap(bWheelsValid,M.bWheelsValid);
        std::swap(Parts,M.Parts);
        std::swap(FleetPanels,M.FleetPanels);
        std::swap(Fitted,M.Fitted);
        std::swap(GaugeNeedles,M.GaugeNeedles);
        std::swap(AppliedBody,M.AppliedBody);
        std::swap(AppliedFace,M.AppliedFace);
        std::swap(AppliedLip,M.AppliedLip);
        std::swap(AppliedWheels,M.AppliedWheels);
        std::swap(AppliedStamped,M.AppliedStamped);
        std::swap(bAppliedStickers,M.bAppliedStickers);
        std::swap(Headlights,M.Headlights);
        std::swap(HeadLens,M.HeadLens);
        std::swap(RightLens,M.RightLens);
        std::swap(TailLens,M.TailLens);
        std::swap(HatchLens,M.HatchLens);
        std::swap(RackLens,M.RackLens);
        std::swap(RackBeam,M.RackBeam);
        std::swap(FogLens,M.FogLens);
        std::swap(FogBeams,M.FogBeams);
        std::swap(BrakeReflections,M.BrakeReflections);
        std::swap(LensMask,M.LensMask);
        std::swap(ManualBeams,M.ManualBeams);
    }
};

bool APosadkaMode::RentCylinder()
{
    if (!bChapters || Chapters.Book.Page!=61 || CylinderState || CylinderOwn || !Error.IsEmpty() ||
        Walker || Variant!=PosadkaLineup::Torp || Story.Lead!=PosadkaStory::Hero::Tsarev ||
        !CanPassKey() || Car->IsHidden() || !Car->IsActorTickEnabled() ||
        !Car->Pilot->HasRole(false) || Car->VersionIndex()!=Variant) return false;

    auto* Loan=GetWorld()->SpawnActor<APosadkaCar>();
    if (!IsValid(Loan)) return false;
    Loan->SetActorTickEnabled(false);
    Loan->SetActorHiddenInGame(true);
    if (!Loan->LoadBody() || !Loan->LoadSuspension() || !IsValid(Loan->Pilot) ||
        !Loan->Pilot->SetPartner(false) || Loan->Pilot->OutfitName()!=Car->Pilot->OutfitName() ||
        !Loan->SetActorTransform(Car->GetActorTransform()))
    {
        Loan->Destroy();
        return false;
    }

    ResetDoorPanels();
    CylinderState=MakeShared<FPosadkaCylinderCar>();
    CylinderState->Parking=Car->GetActorTransform();
    CylinderState->Collision=Car->GetActorEnableCollision();
    CylinderState->Motor=IsValid(Car->MotorAudio) && Car->MotorAudio->IsPlaying();
    CylinderState->View=Driver->GetControlRotation();
    CylinderOwn=Car;
    CylinderState->Exchange(*this);
    Car=Loan;
    InstallHeadlights();
    Lamps(Weather.Read().Headlights);
    SelectCar(PosadkaLineup::Troyka);
    if (Error.IsEmpty() && Loan->VersionIndex()==PosadkaLineup::Troyka)
    {
        Loan->SetRoadWetness(float(Weather.Read().Wet));
        Loan->SetParked(false);
        Driver->Possess(Loan);
        if (Driver->GetPawn()==Loan)
        {
            if (!Loan->GetActorTransform().Equals(CylinderState->Parking))
                Loan->SetActorTransform(CylinderState->Parking);
            CylinderOwn->SetActorTickEnabled(false);
            CylinderOwn->SetActorEnableCollision(false);
            CylinderOwn->SetActorHiddenInGame(true);
            if (CylinderState->Motor) CylinderOwn->MotorAudio->SetPaused(true);
            Loan->SetActorHiddenInGame(false);
            Loan->SetActorTickEnabled(true);
            Driver->SetViewTarget(Loan);
            return true;
        }
    }

    // Неполную сборку не публикуем. Ошибка проката не должна останавливать
    // основной Tick и запрещать повторный вход в миссию на Читырке.
    if (!Error.IsEmpty()) UE_LOG(LogTemp,Warning,TEXT("Прокат №61: %s"),*Error);
    Error.Reset();
    Car=CylinderOwn;
    CylinderState->Exchange(*this);
    if (!Driver->GetPawn()) Driver->Possess(Car);
    if (Driver->GetPawn()==Car)
    {
        if (!Car->GetActorTransform().Equals(CylinderState->Parking))
            Car->SetActorTransform(CylinderState->Parking);
        Driver->SetControlRotation(CylinderState->View);
        Driver->SetViewTarget(Car);
    }
    CylinderOwn=nullptr;
    CylinderState.Reset();
    Loan->Destroy();
    return false;
}

bool APosadkaMode::ReturnCylinder()
{
    if (!CylinderState)
        return !CylinderOwn && IsValid(Car) && Variant==PosadkaLineup::Torp && IsValid(Driver) &&
            Driver->GetPawn()==Car && Car->VersionIndex()==Variant;
    if (!IsValid(CylinderOwn) || !IsValid(Driver) || !Driver->HasAuthority() || Walker || bGarage ||
        (Driver->GetPawn() && Driver->GetPawn()!=Car) ||
        (Pursuit.Stars && IsValid(Car) && Car->GetActorLocation().Z>=-3000.)) return false;

    // Сначала проверяем передачу управления. Если контроллер отказал,
    // прокат сохраняется целиком для следующей попытки.
    auto* Loan=Car;
    const auto Before=Driver->GetControlRotation();
    const auto Position=IsValid(Loan) ? Loan->GetActorTransform():FTransform::Identity;
    Driver->Possess(CylinderOwn);
    if (Driver->GetPawn()!=CylinderOwn)
    {
        if (!Driver->GetPawn() && IsValid(Loan)) Driver->Possess(Loan);
        if (IsValid(Loan) && Driver->GetPawn()==Loan)
        {
            if (!Loan->GetActorTransform().Equals(Position)) Loan->SetActorTransform(Position);
            Driver->SetControlRotation(Before);
            Driver->SetViewTarget(Loan);
        }
        return false;
    }
    Car=CylinderOwn;
    CylinderOwn=nullptr;
    CylinderState->Exchange(*this);
    // Некоторые контроллеры выставляют ориентацию нового Pawn при Possess.
    if (!Car->GetActorTransform().Equals(CylinderState->Parking))
        Car->SetActorTransform(CylinderState->Parking);
    Car->SetActorEnableCollision(CylinderState->Collision);
    Car->SetActorHiddenInGame(false);
    if (CylinderState->Motor && IsValid(Car->MotorAudio)) Car->MotorAudio->SetPaused(false);
    Car->SetActorTickEnabled(true);
    Driver->SetControlRotation(CylinderState->View);
    Driver->SetViewTarget(Car);
    CylinderState.Reset();
    if (IsValid(Loan)) Loan->Destroy();

    // Отмена возможна в другом районе и при изменившейся погоде.
    Car->SetRoadWetness(float(Weather.Read().Wet));
    Lamps(ManualBeams.Get(Weather.Read().Headlights));
    UpdateLenses();
    Stream(Car->GetActorLocation(),true);
    if (Error.IsEmpty()) UpdateTraffic(0.f);
    return true;
}
