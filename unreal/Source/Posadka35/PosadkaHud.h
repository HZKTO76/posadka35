// Приборы водителя, подсказки мастерской и план Харовска с точками интереса.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "PosadkaHud.generated.h"

class APosadkaMode;
class UTexture2D;
class FJsonObject;

UCLASS()
class POSADKA35_API APosadkaHud : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    struct FPlace
    {
        FVector2D Point;
        FString Name;
        bool bGarage;
        FString Id;
    };

    TWeakPtr<FJsonObject> MapSource;
    TArray<FVector2D> RoadSegments;
    TArray<FPlace> Places;
    FBox2D Bounds{ForceInit};
    float Unit = 1.f;
    UPROPERTY() UTexture2D* StampIcons = nullptr;
    UPROPERTY() UTexture2D* Brands = nullptr;
    UPROPERTY() UTexture2D* RimAtlas = nullptr;
    UPROPERTY() UTexture2D* RimMarks = nullptr;
    UPROPERTY() TMap<int32,UTexture2D*> WrapCards;

    void ReadMap(const TSharedPtr<FJsonObject>& Data);
    void GateDirection(const APosadkaMode& Mode,float Top);
    void DrawRiver(const APosadkaMode& Mode,float W,float H);
    void RiverDirection(const APosadkaMode& Mode,float Top);
    void DrawBulletin(const APosadkaMode& Mode,float W,float H);
    void BulletinDirection(const APosadkaMode& Mode,float Top);
    void DelightsDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void StepsDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ProofDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ConvoyDirection(const APosadkaMode& Mode,float Top);
    void SidingDirection(const APosadkaMode& Mode,float Top);
    void LineDirection(const APosadkaMode& Mode,float Top);
    void EscapeDirection(const APosadkaMode& Mode,float Top);
    void BankYardDirection(const APosadkaMode& Mode,float Top);
    void EightDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void BraceDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void CourtesyDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void BusStopDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void CylinderDirection(const APosadkaMode& Mode,float Top);
    void MeetDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void BackwaterDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void PierDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SummitDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ClashDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void DeskDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void PardonDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void LandingDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void RotorDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void RoccoDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void RoofDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void GraceDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void PriceDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void WharfDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void GiftDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ReelDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void HaltDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SpoolDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void LotDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SilenceDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ApronDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void CargoDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void RelayDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void MidnightDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void AirliftDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void LeftDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ScoreDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void HeirDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void CinemaDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SoloDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void TourDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SuiteDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void FundDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void AdvanceDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void StudioDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void WindowDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void ContractDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void OpenAirDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SpareDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void LatchDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void WallDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void LetterDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void DuetDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void AppraisalDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void MarketDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void WarmDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void SpotDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void DeliveryDirection(const APosadkaMode& Mode,float Top);
    void HomeDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void CheckoutDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void FamiliarDirection(const APosadkaMode& Mode,float Top);
    void FairDirection(const APosadkaMode& Mode,float Top);
    void DawnDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void StarletDirection(const APosadkaMode& Mode,float Top);
    void WestDirection(const APosadkaMode& Mode,float Top);
    void WardDirection(const APosadkaMode& Mode,float Top);
    void AshDirection(const APosadkaMode& Mode,float Top);
    void BeatDirection(const APosadkaMode& Mode,float Top);
    void DrawGarageTake(const APosadkaMode& Mode,float W,float H);
    void TakeDirection(const APosadkaMode& Mode,float Top);
    void DrawEncore(const APosadkaMode& Mode,float W,float H);
    void DrawRow(const APosadkaMode& Mode,float W,float H);
    void RowDirection(const APosadkaMode& Mode,float Top);
    void DrawBoxMenu(const APosadkaMode& Mode,float W,float H);
    void BoxDirection(const APosadkaMode& Mode,float Top);
    void DrawGate(const APosadkaMode& Mode,float W,float H);
    void DitchDirection(const APosadkaMode& Mode,float Top);
    void DrawFreight(const APosadkaMode& Mode,float W,float H);
    void FreightDirection(const APosadkaMode& Mode,float Top,float W,float H);
    void DrawDebt(const APosadkaMode& Mode,float W,float H);
    void DebtDirection(const APosadkaMode& Mode,float Top);
    void DrawCafe(const APosadkaMode& Mode,float W,float H);
    void CafeDirection(const APosadkaMode& Mode,float Top);
    void DrawChapters(const APosadkaMode& Mode,float W,float H);
    void DrawDraft(const APosadkaMode& Mode,float W,float H);
    void DrawSideJob(const APosadkaMode& Mode,float W,float H);
    void DrawWaybillProof(const APosadkaMode& Mode,float Right,float Top);
    void DrawWaybill(const APosadkaMode& Mode,float W,float H);
    void DrawProjector(const APosadkaMode& Mode,float W,float H);
    void DrawStory(const APosadkaMode& Mode,float W,float H);
    void DrawMap(const APosadkaMode& Mode, float W, float H);
    void Box(float X, float Y, float W, float H, FLinearColor Color);
    void Line(FVector2D A, FVector2D B, FLinearColor Color, float Thickness);
    void Label(const FString& Text, float X, float Y, float Size, FLinearColor Color,
               float MaxWidth, bool bCentered = false);
};
