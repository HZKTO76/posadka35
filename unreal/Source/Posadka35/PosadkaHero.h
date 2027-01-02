// Царёв и Утюг в салоне и в пешем режиме. Отрисовка полностью в runtime-модуле.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "PosadkaHero.generated.h"
namespace PosadkaSill { struct Frame; }
namespace PosadkaLocomotion { struct Floor; struct Root; }
namespace PosadkaCafe { struct Take; }
namespace PosadkaBulletin { struct Take; }
namespace PosadkaShift { struct Take; }
namespace PosadkaBill { struct Take; }
namespace PosadkaStarlet { struct Night; }
namespace PosadkaWest { struct Escape; }
namespace PosadkaWard { struct Rescue; }
namespace PosadkaGate { struct Take; }
namespace PosadkaRow { struct Take; }
namespace PosadkaSpotter { struct Cue; }
namespace PosadkaReunion { struct Moment; }

class UProceduralMeshComponent;
struct FPosadkaHeroPose;
namespace PosadkaPassenger { struct Frame; }
namespace PosadkaFace { struct Cue; }
namespace PosadkaTransfer { struct Frame; }

UCLASS()
class POSADKA35_API UPosadkaHero : public USceneComponent
{
    GENERATED_BODY()

public:
    bool Ready() const;
    bool HasRole(bool bUtug) const;
    bool HasTakeOutfit(int32 Slot) const;
    bool SetPartner(bool bEnabled);
    bool ChangeClothes(UPosadkaHero* Pilot,bool bSave);
    FString OutfitName() const;
    void ShowForShot();
    float DoorMotion(float Progress,const FVector& WorldMark,bool bAtPanel,float DeltaSeconds,const FVector& Inward,
                     const PosadkaSill::Frame& Crossing);
    void LookAtPartner(float Seconds,float Yaw,float Pitch);
    void Converse(const PosadkaFace::Cue& Line);
    void PerformMoment(int Beat,bool First,float Seconds,const PosadkaReunion::Moment* Shot=nullptr);
    void Advance(float DeltaSeconds,float VerticalCm,bool bAirborne,const FVector& Focus=FVector::ZeroVector,
                 float FloorGapCm=0,float LatchTime=-1.f,bool bFreed=false);
    void SeatPassenger(bool bUtug);
    bool Photograph(bool bUtug,const PosadkaPassenger::Frame& Grip,float Seconds,const PosadkaFace::Cue* Line=nullptr);
    void Drive(float DeltaSeconds,float Steer,const PosadkaFace::Cue* Line=nullptr,const PosadkaTransfer::Frame* Hands=nullptr);
    static int32 SelectedOutfit(bool bUtug);
    void ForRecording(bool bUtug,int32 Slot);
    void ForCaptain();
    bool HasCaptain() const;
    void SpotterTake(const PosadkaSpotter::Cue& Shot);
    void RowTake(const PosadkaRow::Take& Shot);
    bool ForEncore();
    void RecordTake(float Seconds,float Hold,bool bSolo=false);
    void GateTake(const PosadkaGate::Take& Shot);
    void ForMedicDriver();
    void BillTake(const PosadkaBill::Take& Shot);
    void ShiftTake(const PosadkaShift::Take& Shot);
    void BulletinTake(const PosadkaBulletin::Take& Shot);
    void StarletTake(const PosadkaStarlet::Night& Shot);
    void WestTake(const PosadkaWest::Escape& Shot);
    void WardTake(const PosadkaWard::Rescue& Shot);
    void CafeTake(const PosadkaCafe::Take& Shot);

protected:
    virtual void BeginPlay() override;

private:
    PosadkaLocomotion::Root FootOrigin() const;
    PosadkaLocomotion::Floor GroundAt(float ForwardCm,float RightCm) const;
    bool RebuildAvatar(bool bRequested);
    void UpdatePose(float Vertical,float Steer,bool bCreate,const PosadkaSpotter::Cue* Guide=nullptr,
                    const PosadkaRow::Take* Row=nullptr,const PosadkaWard::Rescue* Ward=nullptr,
                    const PosadkaWest::Escape* West=nullptr,
                    const PosadkaStarlet::Night* Motel=nullptr,
                    const PosadkaBulletin::Take* News=nullptr,const PosadkaShift::Take* Service=nullptr,
                    const PosadkaBill::Take* Clinic=nullptr);
    UPROPERTY(Transient) UProceduralMeshComponent* Skin = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* Head = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* EncoreBand = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* EncoreCape = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* CaptainHat = nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* CaptainJacket = nullptr;
    bool bCaptain=false;
    bool bPartner=false,bPassenger=false,bMedic=false;
    int32 TakeOutfit=INDEX_NONE;
    TSharedPtr<FPosadkaHeroPose> Pose;
};
