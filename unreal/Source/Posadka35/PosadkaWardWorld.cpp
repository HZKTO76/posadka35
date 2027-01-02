#include "PosadkaMode.h"
#include "PosadkaHero.h"
#include "PosadkaWalker.h"
#include "PosadkaCar.h"
#include "Components/SceneComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::PlacePatient()
{
    WardPatient=NewObject<UPosadkaHero>(ClinicCart);
    WardPatient->SetupAttachment(WardBase);
    WardPatient->ForRecording(false,0);
    WardPatient->RegisterComponent();
    if (!WardPatient->HasRole(false)) return false;
    bWardAnimated=WardRun.Open();
    WardPatient->WardTake(WardRun);
    WardPatient->SetVisibility(true,true);
    return true;
}

void APosadkaMode::UpdateWardWorld()
{
    auto& V=WardRun;
    V.AtGrip=V.Ready=V.Ground=false;
    if (!IsValid(ClinicCart) || !IsValid(WardBase) || !IsValid(WardPatient) || !WardPatient->HasRole(false)) return;
    V.Ready=true;
    if (Chapters.Book.Page>21 || !IsValid(Walker)) return;
    const auto Person=Walker->GetActorLocation();
    const double X=Person.X*.01,Y=Person.Y*.01;
    FVector Eye;
    FRotator View;
    Driver->GetPlayerViewPoint(Eye,View);
    const bool Ground=Driver->GetPawn()==Walker && Walker->HasHero() &&
        Walker->GetCharacterMovement()->IsMovingOnGround() && std::abs(Person.Z-ClinicCart->GetActorLocation().Z)<166.;
    V.Foot(X,Y,FMath::DegreesToRadians(double(View.Yaw)),Ground,Walker->GetVelocity().SizeSquared()<100.);
}

// Геометрия, пациент и камера получают одно время после обработки ввода.
void APosadkaMode::PoseWard()
{
    if (!IsValid(ClinicCart) || !IsValid(WardBase) || !IsValid(WardPatient) || !WardPatient->HasRole(false)) return;
    const auto& V=WardRun;
    const bool End=Chapters.Book.Page>21;
    const double Roll=End ? 225.:V.Travel();
    // Уклон рамы уже учтён наклоном корневого компонента по четырём пробам.
    WardBase->SetRelativeLocation(FVector(0.,Roll,0.));
    WardBase->SetRelativeRotation(FRotator(0.,0.,End ? 0.:V.Pitch()));
    if (End) return;
    const auto Person=IsValid(Walker) ? Walker->GetActorLocation():Car->GetActorLocation();
    const auto& Mark=PosadkaBeat::Cot;
    const double X=Person.X*.01,Y=Person.Y*.01;
    if ((V.Open() || bWardAnimated) && Mark.Range(X,Y)<18.)
    {
        // Не пересчитывать сетку неподвижного больного вдалеке.
        WardPatient->WardTake(V);
        bWardAnimated=V.Open();
    }
}
