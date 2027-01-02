// Машина игрока. GameMode присоединяет кузов и колёса выбранной модели.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "PosadkaDynamics.h"
#include "PosadkaLineup.h"
#include "PosadkaRide.h"
#include "PosadkaFit.h"
#include "PosadkaMotor.h"
#include "PosadkaRoadFace.h"
#include "PosadkaSteeringFeed.h"
#include "PosadkaBodies.h"
#include "PosadkaImpactContacts.h"
#include "PosadkaWheelhouse.h"
#include "PosadkaDamageGpu.h"
#include "PosadkaCrashSound.h"
#include "PosadkaTyreSound.h"
#include "PosadkaTyreShreds.h"
#include "PosadkaSlideTrace.h"
#include "PosadkaMirror.h"
#include "PosadkaCar.generated.h"

struct FPosadkaLinkCache;
class APosadkaCivilCar;
class UPosadkaHero;
class UAudioComponent;
class USoundWaveProcedural;
class UCameraComponent;
class USpringArmComponent;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UProceduralMeshComponent;
class UTexture2D;

UCLASS()
class POSADKA35_API APosadkaCar : public APawn
{
    GENERATED_BODY()
    friend class APosadkaShower;
    friend class APosadkaMode;

public:
    APosadkaCar();
    virtual void Tick(float DeltaSeconds) override;
    virtual FVector GetVelocity() const override;

    // Обе смены режима сбрасывают накопленную скорость, включая возврат после телепорта.
    void SetParked(bool bNewParked,bool bOnFoot=false);
    double ParkedSteer() const { return bParked ? Drive.Steer:0.; }
    bool SetModel(int32 Index,int32 Version=-1,bool bLocalWheels=false);
    int32 VersionIndex() const { return Variant; }
    int32 ModelIndex() const { return VehicleIndex; }
    bool SplitWheels() const { return !bImportedWheels && PosadkaLineup::SplitRims(Variant); }
    void SetRoadWetness(float Wetness);
    bool LoadBody();
    bool LoadSuspension();
    void PreviewRide(const PosadkaStyle::Catalog& Catalog,const PosadkaStance::Editor& Editor,double Dt,bool Snap=false);
    PosadkaStance::Motion Ride;
    PosadkaStance::ArchGuide ArchGuideFor(const PosadkaStyle::Catalog& Catalog,
                                         const PosadkaStance::Setup& Settings) const;
    void Repair();
    const PosadkaTyres::Damage& TyreState() const { return Drive.Tyres; }
    bool NeedsRepair() const
    {
        return IsDamaged() || Drive.Tyres.Damaged() || (Variant==PosadkaNiva::Model && MirrorRig.Broken());
    }
    bool IsDamaged() const { return Bodies.Damaged(); }
    void SetMount(int32 Corner, const FVector& Local);
    void BindDamage(UStaticMeshComponent* Only=nullptr);
    // По порядку файлов 1…14. Моторный отсек (4) остаётся на каркасе.
    static constexpr int32 PanelMeshes=PosadkaPanels::Rack::Count+1;
    void Panels(const TArray<UStaticMeshComponent*>& Pieces);
    void SetLeverAngle(float Angle) const;
    void Expedition(bool Installed) { bRackFitted=Installed; }
    bool HatchLightIntact()
    {
        const bool RoofHinges=Variant==PosadkaLineup::Eleven || Variant==PosadkaLineup::Twelve ||
            Variant==PosadkaLineup::Lanos;
        return Skin[12] && (RoofHinges ? Bodies.Panels().HatchOnHinges() : !Bodies.Panels().Broken(12));
    }
    bool BumperLightsIntact() { return Skin[1] && !Bodies.Panels().Broken(1); }
    bool LampIntact(int32 I) { return !Skin[3+I] || !Bodies.Panels().Broken(3+I); }
    bool TestDamage();
    const PosadkaSoft::Body& StockBody(int32 Index) const { return Bodies.Source(Index); }
    void BenchImpact(int32 Index);
    void MixImpact(int16* Samples,int32 Count) { ImpactAudio.Mix(Samples,Count); }
    bool DriverVisible() const;
    bool IsParked() const { return bParked; }
    float GetSpeedKmh() const { return static_cast<float>(3.6 * FMath::Abs(Drive.Forward())); }
    int32 GetGear() const { return Drive.Gear; }
    double Tachometer() const { return Drive.Rpm; }
    double Reserve() const { return Drive.Tank; }
    bool IsSpraying() const { return Drive.Boost; }
    bool IsBraking() const { return Drive.Braking; }
    bool IsFootBraking() const { return Drive.BrakingByPedal; }

    UPROPERTY(VisibleAnywhere)
    USceneComponent* Body;

    UPROPERTY(VisibleAnywhere)
    USceneComponent* SteeringColumn;

    // Передние левое, правое, задние левое, правое. Начало координат каждой детали в ступице.
    UPROPERTY(VisibleAnywhere)
    USceneComponent* Wheels[4];

    // Ступицы для суппортов. Повторяют поворот руля и ход подвески без вращения шины.
    UPROPERTY(VisibleAnywhere)
    USceneComponent* Hubs[4];

private:
    int32 VehicleIndex=0, Variant=0;
    double SaraiTank=1.;
    double RoadZ[4]{};
    bool ContactPatch[4]{};
    UPROPERTY(VisibleAnywhere) UPosadkaHero* Pilot;

    UPROPERTY(VisibleAnywhere)
    USpringArmComponent* CameraArm;

    UPROPERTY(VisibleAnywhere)
    UCameraComponent* ChaseCamera;

    UPROPERTY(VisibleAnywhere)
    UAudioComponent* MotorAudio;

    UPROPERTY(Transient)
    USoundWaveProcedural* MotorWave = nullptr;

    PosadkaDrive::Motor Mixer;
    bool bSoundFailed = false;
    bool bGrounded = false;
    bool LoadMotor();
    void UpdateMotor();
    void TurnWheel(double Angle);

    PosadkaDrive::State Drive;
    PosadkaFace::RoadFace RoadFace;
    PosadkaTransfer::Feed WheelHands;
    std::array<PosadkaTyres::Damage,PosadkaLineup::Count> TyreSets{};
    PosadkaTyres::Damage::RimData UploadedRim[4]{};
    void FitTyre(int32 Corner,bool bRefit=true);
    struct FTornWheelState
    {
        TWeakObjectPtr<UStaticMeshComponent> Source;
        TWeakObjectPtr<UStaticMesh> Asset;
        TArray<int32> Slots;
        TArray<int32> Rubber;
        bool bBare=false,bStamped=false,bHeel=false,bProjected=false;
        double Angle=0.,Amount=0.,SecondAngle=0.,SecondAmount=0.,Flange=0.;
    };
    FTornWheelState TornState[4];
    UPROPERTY(Transient) UProceduralMeshComponent* TornWheel[4];
    void SetTornContact(int32 I,bool bOnRoad);
    bool TestTornWheel(int32 Corner,bool bExpectTrail=false);
    bool SyncTornWheel(int32 Corner,bool bRefit,bool bSeparate);
    PosadkaTyres::Shreds::Cloud Tread;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> ShredMeshes;
    void StepTread(const FVector& Position,uint32 Lost);
    void DrawTread();
    void ClearTread();
    UPROPERTY(Transient) UProceduralMeshComponent* WheelLinks=nullptr;
    TSharedPtr<FPosadkaLinkCache> LinkCache;
    void ClearWheelLinks();
    void SyncWheelLinks();
    bool CheckWheelLinks(int32 ChangedAxles);
    PosadkaStance::Fit ClearanceMap;
    double StandStroke(const PosadkaStyle::Catalog& Catalog,int32 I) const;
    void StepRide(const PosadkaStyle::Catalog& Catalog,const PosadkaStance::Setup& Wanted,
                  double Dt,int Turn,bool Snap,const PosadkaDrive::State* Road);
    FVector WheelBase(int32 I) const;
    FQuat HubAngle(int32 I) const;
    FPlane RimFloor[4]{};
    double SlideLiftCM=0.;
    // Укорочение хода от колеса при последней опоре, вдоль стойки в см.
    double SupportDrop[4]{-1.,-1.,-1.,-1.};
    double FreeTime[4]{};
    bool MissedFloor[4]{};
    bool bArchPressed[4]{};
    void SetArchContact(int32 I,double Stroke,bool bRefit);
    double DrawRimStroke(int32 I,const FVector& Position,const FVector& Mount,const FQuat& Turn) const;
    PosadkaDamage::Bodies Bodies;
    PosadkaDamage::SlideTrace ContactSlide;
    void ScrapeBody(const FVector& Position);
    PosadkaDamage::Wheelhouse Arches;
    PosadkaMirror::Pair MirrorRig;
    UPROPERTY(Transient) UStaticMeshComponent* BrakeLever = nullptr;
    UPROPERTY(Transient) UStaticMeshComponent* MirrorHead[2];
    void StepMirrors(const FVector& Position,const PosadkaPanels::Scene& Streets);
    void SyncMirrors();
    UPROPERTY(Transient) UProceduralMeshComponent* ClipMesh = nullptr;
    uint32 ClipRevision=0;
    UPROPERTY(Transient) UProceduralMeshComponent* SparkMesh = nullptr;
    UPROPERTY(Transient) UStaticMeshComponent* Skin[13];
    UPROPERTY(Transient) UStaticMeshComponent* EngineFrame = nullptr;
    // Одна и та же текстура сохраняется при отрыве. На целой машине
    // индивидуальные текстуры не создаются.
    UPROPERTY(Transient) UTexture2D* PanelField[13];
    PosadkaDamage::PanelCache PanelState[13];
    bool bFrameChanged=false;
    PosadkaDamage::Field PanelBuffer;
    void DrawSparks();
    void SyncPanels();
    PosadkaSound::Impact ImpactAudio;
    PosadkaSound::TyreNoise TyreAudio;
    UPROPERTY(Transient) UTexture2D* CrashField = nullptr;
    bool bSlowImpact = false;
    PosadkaImpact::History ImpactContacts;
    void StrikeTraffic(APosadkaCivilCar& Civil,int32 Model,const PosadkaPair::Contact& Pair);
    double Toe[4]{};
    FVector Shift[4]{FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector,FVector::ZeroVector};
    void Crash(const FVector& Contact,const FVector& Normal,double Speed,double Radius,double Slip=0.,double HalfHeight=0.,PosadkaDamage::StrikeAxes Axes={},const FVector* SweepOrigin=nullptr);
    void UpdateDamage();
    void UploadDamage();
    void AlignMounts(bool bIntermediate=false);
    FVector Rest[4];
    double Spin[4]{};
    double Travel[4]{};
    double Accumulator = 0;
    bool bParked = true;
    bool bRackFitted = false;
    bool bImportedWheels = false;
    bool bInitialized = false;

    void Step(FVector& Position, const PosadkaDrive::Controls& Input);
    void MoveSwept(FVector& Position, const FVector& Delta);
    FRotator RoadRotation() const;
    FTransform ChassisMount(FQuat& Tip,FVector& PivotShift) const;
};
