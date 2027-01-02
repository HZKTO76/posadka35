// №5 «Минус один». Машина Сани уходит из мира только при явном ClearLostCar.
// Слот трафика не занимаем. TrafficCar возвращает nullptr и игрок упирается
// в штатный Obstacle как в неподвижную преграду с нулевой VelocityAt.
#include "PosadkaMode.h"
#include "PosadkaCivilCar.h"
#include "PosadkaDitchPose.h"
#include "PosadkaShotRelease.h"
#include "PosadkaLineup.h"
#include "PosadkaTraffic.h"
#include "Components/StaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include <cmath>

void APosadkaMode::ClearLostCar()
{
    auto* Old=LostCar;
    LostCar=nullptr;
    LostRetryAt=0.;
    if (IsValid(Old))
    {
        Old->Hide();
        Old->Destroy();
    }
}

bool APosadkaMode::PlaceLostCar(double X,double Y,double Yaw,float Dt)
{
    if (!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Yaw) ||
        !std::isfinite(Dt) || Dt<0.f) return false;
    constexpr int32 Id=PosadkaLineup::Klassik;
    if (!IsValid(LostCar) || !LostCar->bPlaced)
    {
        auto* World=GetWorld();
        if (!World || !Data) return false;
        const double Now=World->GetTimeSeconds();
        if (Now<LostRetryAt) return false;
        if (!IsValid(LostCar))
        {
            LostCar=nullptr;
            LostRetryAt=Now+1.;
            const TArray<TSharedPtr<FJsonValue>>* Fleet=nullptr;
            const TSharedPtr<FJsonObject>* Entry=nullptr;
            FString Key;
            if (!Data->TryGetArrayField(TEXT("vehicles"),Fleet) || !Fleet || !Fleet->IsValidIndex(Id) ||
                !(*Fleet)[Id] || !(*Fleet)[Id]->TryGetObject(Entry) || !Entry || !*Entry ||
                !(*Entry)->TryGetStringField(TEXT("body"),Key) || Key!=TEXT("klassik")) return false;
            auto* Candidate=World->SpawnActor<APosadkaCivilCar>();
            if (!IsValid(Candidate)) return false;
            // У целой модели дверь приварена. Включаем штатные панели до
            // первого показа, без деформации. Слоты фар и краски на каждой
            // детали идут в своём порядке, поэтому связываем их по материалу.
            const auto PreparePanels=[Candidate]()
            {
                const auto& Whole=Candidate->TrafficMesh->GetStaticMaterials();
                TArray<UMaterialInterface*> Paint;
                const auto Remap=[&](UStaticMesh* Model)
                {
                    Paint.Reset();
                    for (const auto& Slot:Model->GetStaticMaterials())
                    {
                        const int32 J=Whole.IndexOfByPredicate([&](const auto& Item)
                        {
                            return Item.MaterialInterface==Slot.MaterialInterface;
                        });
                        if (!Candidate->TrafficPaint.IsValidIndex(J) || !Candidate->TrafficPaint[J]) return false;
                        Paint.Add(Candidate->TrafficPaint[J]);
                    }
                    return true;
                };
                for (auto* Piece:Candidate->Pieces)
                {
                    if (!Remap(Piece->GetStaticMesh())) return false;
                    for (int32 J=0;J<Paint.Num();++J) Piece->SetMaterial(J,Paint[J]);
                    Piece->SetVisibility(true);
                }
                return Remap(Candidate->DriveMesh) && Candidate->SetPanels(Candidate->DriveMesh,Paint)
                    && Candidate->MountBrakes();
            };
            if (!Candidate->Build(*Entry) || !PreparePanels())
            {
                Candidate->Destroy();
                return false;
            }
            Candidate->Motorist->SetVisibility(false);
            LostCar=Candidate;
        }

        PosadkaTraffic::Pose Park{};
        Park.X=X;
        Park.Y=Y;
        Park.Heading=Yaw;
        Park.Type=Id;
        Park.Steer=-.37;
        // Place проверяет четыре колеса. До подгрузки земли оставляем
        // собранную машину скрытой, без столкновений и повторного Spawn.
        if (!LostCar->Place(Park,false,Dt))
        {
            LostRetryAt=Now+.25;
            return false;
        }
        LostRetryAt=0.;
    }

    // Передняя правая дверь, см в координатах кузова. Общий с кистями
    // угол вокруг петли, без накопления поворота. После №5 Search уже сброшен.
    auto* Door=LostCar->Pieces[10];
    const bool Open=Ditch.Freed || Chapters.Book.Page>5;
    float Angle=PosadkaDitch::DoorYaw(Open || (Ditch.Pull && Ditch.Hit),Open ? 4.f:float(Ditch.T));
    // On interruption, fade the actual partial angle with the actor's
    // release. Repeated Cancel calls must not restart the return.
    if (Ditch.CancelledAt>0.f)
    {
        Ditch.ReturnAge+=Dt;
        const float Weight=PosadkaActing::Release::ArmWeight(Ditch.ReturnAge);
        if (Open || Weight<=0.f || (Ditch.Pull && Ditch.Hit)) Ditch.CancelledAt=0.f;
        else Angle=PosadkaDitch::DoorYaw(true,Ditch.CancelledAt)*Weight;
    }
    const FQuat Swing(FVector::UpVector,Angle);
    if (!Door->GetRelativeTransform().GetRotation().Equals(Swing,1.e-7))
    {
        const FVector Hinge(85.,80.,0.);
        Door->SetRelativeLocationAndRotation(Hinge-Swing.RotateVector(Hinge),Swing);
    }

    // Как в RoadsideAudio::Wreck, замыкание на 369 мс, пауза 431 мс.
    // Только рассеиватели стопов. Lights меняет материал на фронтах сигнала,
    // без динамических конусов и без повторных лучей по неподвижным колёсам.
    const double Age=LostCar->GetGameTimeSinceCreation();
    LostCar->Lights(false,std::fmod(Age+.058,.8)<.369);
    return true;
}
