// Одна машина потока. Маршрут, скорость и частоту обновления задаёт симуляция города.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PosadkaCivilCar.generated.h"

class FJsonObject;
class UBoxComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USpotLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UTexture2D;
struct FPosadkaCivilDamage;
namespace PosadkaTraffic { struct Pose; }
namespace PosadkaSoft { class Body; struct Vec; }

UCLASS()
class POSADKA35_API APosadkaCivilCar : public AActor
{
    GENERATED_BODY()
    friend class APosadkaShower;
    friend class APosadkaMode;

public:
    APosadkaCivilCar();
    bool Build(const TSharedPtr<FJsonObject>& Config);
    bool Place(const PosadkaTraffic::Pose& State, bool Night, float Dt);
    void Hide();
    virtual FVector GetVelocity() const override { return WorldVelocity; }
    FVector VelocityAt(const FVector& WorldPoint) const;
    void Strike(const PosadkaSoft::Body& Source,const PosadkaSoft::Vec& Point,
                const PosadkaSoft::Vec& Normal,double Speed,double Width,double Slip=0.);
    void ClearDamage();
    bool IsDamaged() const { return Dents.IsValid(); }
    bool TestDamage(const PosadkaSoft::Body& Source,TSet<UTexture2D*>& Fields);

private:
    double RoadZ[4]{};
    bool ContactPatch[4]{};
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Body;
    // Файлы 1…14 в исходном порядке, включая неподвижный моторный отсек.
    // У машины без повреждений весь кузов рисуется одним мешем.
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Pieces[14];
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Wheels[4];
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Motorist;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Steering;
    UPROPERTY(VisibleAnywhere) UBoxComponent* Obstacle;
    UPROPERTY(VisibleAnywhere) USpotLightComponent* Beams[2];
    UPROPERTY(Transient) UMaterialInstanceDynamic* HeadLens[2];
    UPROPERTY(Transient) UMaterialInstanceDynamic* TailLens = nullptr;
    UPROPERTY(Transient) UStaticMesh* TrafficMesh = nullptr;
    UPROPERTY(Transient) UStaticMesh* DriveMesh = nullptr;
    UPROPERTY(Transient) UStaticMeshComponent* BrakeLever = nullptr;
    UPROPERTY(Transient) UStaticMesh* BrakeMeshes[4];
    UPROPERTY(Transient) UStaticMeshComponent* Brakes[4];
    UPROPERTY(Transient) TArray<UMaterialInterface*> TrafficPaint;
    UPROPERTY(Transient) UTexture2D* CrashField = nullptr;
    UPROPERTY(Transient) UTexture2D* PanelFields[13];
    UPROPERTY(Transient) UProceduralMeshComponent* ClipMesh = nullptr;
    uint32 ClipRevision=0;
    UPROPERTY(Transient) UProceduralMeshComponent* SparkMesh = nullptr;
    TSharedPtr<FPosadkaCivilDamage> Dents;
    int32 VehicleIndex = 0, Variant=0;

    FVector Rest[4]{};
    FVector Shift[4]{FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
    double Toe[4]{};
    double WheelAngle[4]{};
    FVector LampBase[2]{};
    FVector BoxCenter=FVector::ZeroVector, BoxHalf=FVector::ZeroVector;
    FVector SteeringPivot=FVector::ZeroVector;
    FVector WorldVelocity = FVector::ZeroVector;
    double AngularSpeed=0.;
    double Radius = 0.;
    double Pitch = 0., Roll = 0.;
    int32 LensMask = -1;
    float BeamPower = 0.f;
    bool LostLight[2]{};
    UPROPERTY(Transient) UProceduralMeshComponent* TaxiSign=nullptr;
    bool bPlaced = false;

    void Lights(bool Night, bool Brake);
    bool SetPanels(UStaticMesh* Model,const TArray<UMaterialInterface*>& Materials);
    bool MountBrakes();
    void SetWheel(int32 I,const FVector& Hub,double Angle,double Spin);
    void RefreshDamage();
    void StepPanels(double Dt);
};
