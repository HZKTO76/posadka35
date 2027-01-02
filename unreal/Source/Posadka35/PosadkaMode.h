// Сборка игрового мира из нативных ассетов. Один локальный игрок, отдельная зона мастерской.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Dom/JsonObject.h"
#include "PosadkaUpscale.h"
#include "PosadkaStyle.h"
#include "PosadkaFleetPaint.h"
#include "PosadkaFleetWheels.h"
#include "PosadkaFleetRide.h"
#include "PosadkaWheelPath.h"
#include "PosadkaReveal.h"
#include "PosadkaPartsTour.h"
#include "PosadkaRideTour.h"
#include "PosadkaDyno.h"
#include "PosadkaEngineParts.h"
#include "PosadkaMotorTour.h"
#include "PosadkaStickers.h"
#include "PosadkaFilmLibrary.h"
#include "PosadkaRoomTone.h"
#include "PosadkaMaster.h"
#include "PosadkaTill.h"
#include "PosadkaStreet.h"
#include "PosadkaTraffic.h"
#include "PosadkaStation.h"
#include "PosadkaLineup.h"
#include "PosadkaPursuit.h"
#include "PosadkaRoadblock.h"
#include "PosadkaStory.h"
#include "PosadkaChapters.h"
#include "PosadkaPlayout.h"
#include "PosadkaCafe.h"
#include "PosadkaDebt.h"
#include "PosadkaFreight.h"
#include "PosadkaDitch.h"
#include "PosadkaGate.h"
#include "PosadkaBoxRide.h"
#include "PosadkaRow.h"
#include "PosadkaGarageTake.h"
#include "PosadkaRiver.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaSmoke.h"
#include "PosadkaWard.h"
#include "PosadkaWestDrive.h"
#include "PosadkaWestSound.h"
#include "PosadkaBulletin.h"
#include "PosadkaShift.h"
#include "PosadkaBill.h"
#include "PosadkaBillSound.h"
#include "PosadkaDawnSound.h"
#include "PosadkaStepsSound.h"
#include "PosadkaDelightsSound.h"
#include "PosadkaFair.h"
#include "PosadkaFamiliar.h"
#include "PosadkaFairSound.h"
#include "PosadkaShiftSound.h"
#include "PosadkaBulletinSound.h"
#include "PosadkaBankYard.h"
#include "PosadkaEscape.h"
#include "PosadkaLineRun.h"
#include "PosadkaConvoy.h"
#include "PosadkaSidingRun.h"
#include "PosadkaCylinderRun.h"
#include "PosadkaCylinderCues.h"
#include "PosadkaStarlet.h"
#include "PosadkaDeliveryRun.h"
#include "PosadkaStarletSound.h"
#include "PosadkaSpotterPose.h"
#include "PosadkaSoundcheck.h"
#include "PosadkaVerse.h"
#include "PosadkaProjector.h"
#include "PosadkaWaybill.h"
#include "PosadkaEncore.h"
#include "PosadkaFirstTake.h"
#include "PosadkaSideJob.h"
#include "PosadkaFinaleAudio.h"
#include "PosadkaRescue.h"
#include "PosadkaPhoneTake.h"
#include "PosadkaStationReaction.h"
#include "PosadkaSeatReply.h"
#include "PosadkaConfrontation.h"
#include "PosadkaProof.h"
#include "PosadkaHandoff.h"
#include "PosadkaWalkTalk.h"
#include "PosadkaPastime.h"
#include "PosadkaKrosCue.h"
#include "PosadkaDoorway.h"
#include "PosadkaMode.generated.h"

class SWidget;
struct FStreamableHandle;
struct FPosadkaShotRun;
struct FPosadkaRescueStage;
struct FPosadkaKeysPlayer;
class ACameraActor;
class UTextureRenderTarget2D;
class APosadkaShower;
class UAudioComponent;
class USoundWaveProcedural;
class APosadkaWalker;
class UPosadkaHero;
class APosadkaKros;
class APosadkaCivilCar;
class UPosadkaPassAudio;
class APosadkaCrossing;
class APosadkaMeadow;
class APosadkaKasper;
class USpotLightComponent;
class UPointLightComponent;
class URectLightComponent;
class APosadkaCar;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UMaterialParameterCollection;
class UMaterialInstanceDynamic;
class UTexture2D;
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;

UCLASS()
class POSADKA35_API APosadkaMode : public AGameModeBase
{
    GENERATED_BODY()
    friend class APosadkaShower;
public:
    APosadkaMode();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float DeltaSeconds) override;

    TSharedPtr<FJsonObject> Data;
    UPROPERTY() APosadkaCar* Car = nullptr;
    UPROPERTY() APosadkaWalker* Walker = nullptr;
    UPROPERTY(Transient) APosadkaWalker* Companion = nullptr;
    PosadkaDoorway::Action Boarding;
    double DoorTravel[4]{};
    bool DoorWide[4]{};
    bool SillClear(unsigned Mask) const;
    TWeakObjectPtr<UStaticMeshComponent> DoorOwner[4];
    void TickSession(float DeltaSeconds);
    void UpdateDoorPanels(float Dt,bool ResetNow=false);
    void ResetDoorPanels();
    unsigned DoorTargets(bool FromSeat,bool Both) const;
    void TickDoorExit(float Dt,PosadkaDoorway::Action Previous,bool Pressed,bool Both);
    FVector DoorHandle(const PosadkaDoorway::Mark& Mark,FVector& Inward) const;
    void TickBoarding(float DeltaSeconds,PosadkaDoorway::Action Previous,bool Pressed);
    bool FixedDoor(const PosadkaDoorway::Mark& Mark) const;
    bool CanBoard() const;
    FString Error, Route, Quality, Model;
    int32 Selection = 0, Variant = 0;
    PosadkaPursuit::Chase Pursuit;
    double BlockDistance=-1;
    PosadkaTraffic::Pose* TrafficCar(APosadkaCivilCar* Civil);
    int32 PatrolVersion(APosadkaCivilCar* Civil) const
    {
        const int32 Index=Patrols.IndexOfByKey(Civil);
        return Index==INDEX_NONE ? -1 : PosadkaPursuit::Chase::Model(Index);
    }
    FString SaveStatus;
    bool bBenchEnabled=false;
    PosadkaShop::Till Shop;
    int OrderCost() const;
    float SaveTimer = 0;
    float OutfitWarning=0;
    PosadkaStyle::Catalog Style;
    PosadkaStyle::Catalog& VehicleMenu() { return Selection ? FleetWheels.Menu : Style; }
    const PosadkaStyle::Catalog& VehicleMenu() const { return Selection ? FleetWheels.Menu : Style; }
    PosadkaLacquer::Studio Enamel;
    bool CanPaintBody() const { return !Shop.Budget; }
    PosadkaStance::Editor Suspension;
    PosadkaStance::Tour RideTour;
    PosadkaPerf::Editor Performance;
    PosadkaPerf::Stand Dyno;
    PosadkaPerf::MotorTour MotorTour;
    PosadkaStickers::Editor Stickers;
    PosadkaFilms::Library Films;
    bool Typing() const { return LetterBox.IsValid(); }
    std::vector<PosadkaPins::Mark> Marks;
    PosadkaRail::Cursor PartCursor;
    PosadkaRail::WheelPath WheelMode;
    PosadkaStyle::Reveal Reveal;
    PosadkaRail::PartsTour BodyTour;
    bool bGarage = false, bMap = false;
    bool TakingShots() const { return bTakingShots; }
    PosadkaWeather::Climate Weather;
    PosadkaStory::Campaign Story;
    PosadkaStory::Projector Reel;
    PosadkaStory::FirstTake Debut;
    UPROPERTY(Transient) AActor* FirstRoom=nullptr;
    UPROPERTY(Transient) ACameraActor* FirstEye=nullptr;
    UPROPERTY(Transient) UPosadkaHero* FirstAuthor=nullptr;
    UPROPERTY(Transient) UPosadkaHero* FirstFriend=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* FirstDeck=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* SpareKey=nullptr;
    int32 FirstCut=-1;
    double FirstClock=-1.,FirstAudioNext=-1.;
    bool bFirstPaused=false;
    AActor* CreateBay(FString& Reason);
    bool StartRecording();
    bool UpdateRecording();
    bool OwnsStage() const;
    void StopRecording(bool bReturnToRoad=true);
    bool StartFirstTake();
    bool UpdateFirstTake();
    void StopFirstTake();
    PosadkaStory::SideJob Errand;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> ProjectorFrames;
    bool LoadProjector();
    void ReleaseProjector();
    PosadkaStory::Encore Remix;
    bool StartEncore();
    bool UpdateEncore();
    void StopEncore();
    PosadkaStory::Waybill Order;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> WaybillFrames;
    bool LoadWaybills();
    bool LoadReceipt();
    void ReleaseWaybills();
    PosadkaStory::Confrontation Dispute;
    PosadkaStory::Proof Trial;
    PosadkaStory::KrosCue Memory;
    PosadkaStory::HandoffTalk Talk;
    PosadkaFace::StationReaction AfterPhoto;
    PosadkaStory::WalkTalk StreetTalk;
    PosadkaReunion::Life Reunion;
    PosadkaReunion::Pastime Downtime;
    void ReadStoryPoints();
    void ToggleCompanion();
    void TickReunion(float Dt,bool Switched);
    bool InMemory() const;
    bool CanRecallWedding() const;
    UPROPERTY(Transient) UTextureRenderTarget2D* StationPhoto=nullptr;
    bool StationTaxi() const { return StationPickup.Target(Traffic)>=0; }
    bool bKrosObstructed=false;
    bool bStory=false,bFreeDuo=false;
    PosadkaRiver::Visit River;
    PosadkaBill::Take BillRun;
    void LeaveDawn();
    PosadkaBankYard::Run BankYard;
    PosadkaLine::Order LineOrder;
    PosadkaLine::Run LineRun;
    PosadkaEscape::Order EscapeOrder;
    PosadkaEscape::Run EscapeRun;
    PosadkaBankYard::Order YardOrder;
    TWeakObjectPtr<UAudioComponent> BankYardNotice;
    UPROPERTY(Transient)
    AActor* YardWorks=nullptr;
    double YardRetryAt=0.;
    TWeakObjectPtr<UAudioComponent> EscapeNotice;
    void EscapeSound(PosadkaEscape::Event Cue);
    void StopEscapeSound();
    bool TickEscape(float Dt);
    bool TickLine(float Dt,bool Map=false);
    void LineSound(PosadkaLine::Beat Part,int Pick);
    void LineSignal(int Kind);
    void StopLineSound();
    TWeakObjectPtr<UAudioComponent> LineNotice,LineTap;
    bool TickBankYard(float Dt);
    void BankYardSound(PosadkaBankYard::Event Cue);
    void StopBankYardSound();
    void UpdateBankYard();
    void ClearBankYard();
    PosadkaEight::Order EightOrder;
    PosadkaBrace::Order BraceOrder;
    PosadkaCourtesy::Order CourtesyOrder;
    PosadkaBusStop::Order BusStopOrder;
    PosadkaCylinder::Order CylinderOrder;
    PosadkaCylinder::Run CylinderRun;
    PosadkaHeir::Approach HeirBump;
    PosadkaScore::Order ScoreOrder;
    PosadkaMeet::Order MeetOrder;
    PosadkaBackwater::Order BackwaterOrder;
    PosadkaPier::Order PierOrder;
    PosadkaDesk::Order DeskOrder;
    PosadkaPardon::Order PardonOrder;
    PosadkaLanding::Order LandingOrder;
    PosadkaRotor::Order RotorOrder;
    PosadkaRocco::Order RoccoOrder;
    PosadkaRoof::Order RoofOrder;
    PosadkaGrace::Order GraceOrder;
    PosadkaPrice::Order PriceOrder;
    PosadkaWharf::Order WharfOrder;
    PosadkaGift::Order GiftOrder;
    PosadkaReel::Order ReelOrder;
    PosadkaHalt::Order HaltOrder;
    PosadkaSpool::Order SpoolOrder;
    PosadkaLot::Order LotOrder;
    PosadkaSilence::Order SilenceOrder;
    PosadkaApron::Order ApronOrder;
    PosadkaCargo::Order CargoOrder;
    PosadkaRelay::Order RelayOrder;
    PosadkaMidnight::Order MidnightOrder;
    PosadkaAirlift::Order AirliftOrder;
    PosadkaLeft::Order LeftOrder;
    PosadkaHeir::Order HeirOrder;
    PosadkaCinema::Order CinemaOrder;
    PosadkaSolo::Order SoloOrder;
    PosadkaTour::Order TourOrder;
    PosadkaSuite::Order SuiteOrder;
    bool bScoreMissing=false;
    bool bMeetMissing=false;
    bool bBackwaterMissing=false;
    bool bPierMissing=false;
    bool bClashMissing=false;
    bool bDeskMissing=false;
    bool bPardonMissing=false;
    bool bLandingMissing=false;
    bool bRotorMissing=false;
    bool bRoccoMissing=false;
    bool bRoofMissing=false;
    bool bGraceMissing=false;
    bool bPriceMissing=false;
    bool bWharfMissing=false;
    bool bGiftMissing=false;
    bool bReelMissing=false;
    bool bHaltMissing=false;
    bool bSpoolMissing=false;
    bool bLotMissing=false;
    bool bSilenceMissing=false;
    bool bApronMissing=false;
    bool bCargoMissing=false;
    bool bRelayMissing=false;
    bool bMidnightMissing=false;
    bool bAirliftMissing=false;
    bool bLeftMissing=false;
    bool bHeirMissing=false;
    bool bCinemaMissing=false;
    bool bSoloMissing=false;
    bool bTourMissing=false;
    bool bSuiteMissing=false;
    UPROPERTY(Transient) APosadkaCar* CylinderOwn=nullptr;
    friend struct FPosadkaCylinderCar;
    TSharedPtr<struct FPosadkaCylinderCar> CylinderState;
    bool RentCylinder();
    bool ReturnCylinder();
    void InstallHeadlights();
    bool TickCylinder(float Dt);
    void CylinderSound(PosadkaCylinder::Event E);
    void StopCylinderSound();
    TWeakObjectPtr<UAudioComponent> CylinderNotice;
    bool TickScore(float Dt);
    bool TickMeet(float Dt);
    bool TickBackwater(float Dt);
    bool TickPier(float Dt);
    void TickTerms(float Dt);
    void TermsSound();
    bool StartTermsWorld();
    bool UpdateTermsWorld();
    void ReleaseTerms();
    bool TickSummit(float Dt);
    void SummitSound();
    void StopSummitSound();
    TWeakObjectPtr<UAudioComponent> SummitTrack;
    bool bSummitMissing=false;
    bool TickClash(float Dt);
    bool TickDesk(float Dt);
    bool TickPardon(float Dt);
    bool TickLanding(float Dt);
    bool TickRotor(float Dt);
    bool TickRocco(float Dt);
    bool TickRoof(float Dt);
    bool TickGrace(float Dt);
    bool TickPrice(float Dt);
    bool TickWharf(float Dt);
    bool TickGift(float Dt);
    bool TickReel(float Dt);
    bool TickHalt(float Dt);
    bool TickSpool(float Dt);
    bool TickLot(float Dt);
    bool TickSilence(float Dt);
    bool TickApron(float Dt);
    bool TickCargo(float Dt);
    bool TickRelay(float Dt);
    bool TickMidnight(float Dt);
    bool TickAirlift(float Dt);
    bool TickLeft(float Dt);
    bool TickHeir(float Dt);
    bool TickCinema(float Dt);
    bool TickSolo(float Dt);
    bool TickTour(float Dt);
    bool TickSuite(float Dt);
    void ScoreSound();
    void MeetSound();
    void BackwaterSound();
    void PierSound();
    void BendSound(int Cue);
    void StopBendSound();
    void DeskSound();
    void PardonSound();
    void OfferPlayback();
    void LandingSound();
    void RotorSound();
    void RoccoSound();
    void RoofSound();
    void GraceSound();
    void PriceSound();
    void WharfSound();
    void GiftSound();
    void ReelSound();
    void RotorCue();
    void RoccoCue(int N);
    void RoofClick();
    void GraceClick();
    void PriceClick();
    void WharfClick();
    void GiftClick();
    void ReelClick();
    void HaltSound();
    void SpoolSound();
    void SpoolKnockSound(int Cue);
    void LotSound();
    void LotCompareSound();
    void SilenceSound();
    void PierWater(bool Landing);
    void SilenceReject();
    void LotGain(float Gain);
    void SilenceGain(float Gain);
    void BackwaterBelt();
    void ApronSound();
    void CargoSound();
    void RelaySound();
    void MidnightSound();
    void AirliftSound();
    void LeftSound();
    void HeirSound();
    void StopScoreSound();
    void StopMeetSound();
    void StopBackwaterSound();
    void StopPierSound();
    void StopDeskSound();
    void StopPardonSound();
    void StopLandingSound();
    void StopRotorSound();
    void StopRoccoSound();
    void StopRoofSound();
    void StopGraceSound();
    void StopPriceSound();
    void StopWharfSound();
    void StopGiftSound();
    void StopReelSound();
    void StopHaltSound();
    void StopSpoolSound();
    void StopLotSound();
    void StopSilenceSound();
    void StopApronSound();
    void StopCargoSound();
    void StopRelaySound();
    void StopMidnightSound();
    void StopAirliftSound();
    void StopLeftSound();
    void StopHeirSound();
    void CinemaSound();
    void SoloSound();
    void TourSound();
    void SuiteSound();
    void StopCinemaSound();
    void StopSoloSound();
    void StopTourSound();
    void StopSuiteSound();
    TWeakObjectPtr<UAudioComponent> ScoreNotice;
    TWeakObjectPtr<UAudioComponent> MeetNotice;
    TWeakObjectPtr<UAudioComponent> BackwaterNotice;
    TWeakObjectPtr<UAudioComponent> PierNotice;
    TWeakObjectPtr<UAudioComponent> BendTruck,BendLatch,ClashRoad;
    TWeakObjectPtr<UAudioComponent> DeskNotice;
    TWeakObjectPtr<UAudioComponent> PardonNotice;
    TWeakObjectPtr<UAudioComponent> LandingNotice;
    TWeakObjectPtr<UAudioComponent> RotorNotice,RotorEcho;
    TWeakObjectPtr<UAudioComponent> RoccoNotice,RoccoEcho;
    TWeakObjectPtr<UAudioComponent> RoofNotice,RoofEcho;
    TWeakObjectPtr<UAudioComponent> GraceNotice,GraceEcho;
    TWeakObjectPtr<UAudioComponent> PriceNotice,PriceEcho;
    TWeakObjectPtr<UAudioComponent> WharfNotice,WharfEcho;
    TWeakObjectPtr<UAudioComponent> GiftNotice,GiftEcho;
    TWeakObjectPtr<UAudioComponent> ReelNotice,ReelSnap;
    TWeakObjectPtr<UAudioComponent> HaltNotice;
    TWeakObjectPtr<UAudioComponent> SpoolNotice;
    TWeakObjectPtr<UAudioComponent> LotNotice;
    TWeakObjectPtr<UAudioComponent> SilenceNotice;
    TWeakObjectPtr<UAudioComponent> BackwaterClick;
    TWeakObjectPtr<UAudioComponent> PierClick;
    TWeakObjectPtr<UAudioComponent> SilenceClick;
    TWeakObjectPtr<UAudioComponent> ApronNotice;
    TWeakObjectPtr<UAudioComponent> CargoNotice;
    TWeakObjectPtr<UAudioComponent> RelayNotice;
    TWeakObjectPtr<UAudioComponent> MidnightNotice;
    TWeakObjectPtr<UAudioComponent> AirliftNotice;
    TWeakObjectPtr<UAudioComponent> LeftNotice;
    TWeakObjectPtr<UAudioComponent> HeirNotice;
    TWeakObjectPtr<UAudioComponent> CinemaNotice;
    TWeakObjectPtr<UAudioComponent> SoloNotice;
    TWeakObjectPtr<UAudioComponent> TourNotice;
    TWeakObjectPtr<UAudioComponent> SuiteNotice;
    PosadkaFund::Order FundOrder;
    PosadkaFund::Signal FundSignal;
    bool bFundMissing=false;
    bool TickFund(float Dt);
    void FundHorn(int Reply);
    void FundSound();
    void StopFundSound();
    TWeakObjectPtr<UAudioComponent> FundNotice;
    PosadkaAdvance::Order AdvanceOrder;
    PosadkaStudio::Order StudioOrder;
    PosadkaWindow::Order WindowOrder;
    bool bEightMissing=false;
    bool bBraceMissing=false;
    bool bCourtesyMissing=false;
    bool bBusStopMissing=false;
    bool bAdvanceMissing=false;
    bool bStudioMissing=false;
    bool bWindowMissing=false;
    bool TickEight(float Dt);
    bool TickBrace(float Dt);
    bool TickCourtesy(float Dt);
    bool TickBusStop(float Dt);
    bool TickAdvance(float Dt);
    bool TickStudio(float Dt);
    bool TickWindow(float Dt);
    void EightSound();
    void EightTap(int I,bool Hit);
    void BraceSound();
    void BraceRatchet(int Quarter);
    void CourtesySound();
    void BusStopSound();
    void AdvanceSound();
    void StudioSound();
    void WindowSound();
    void StopEightSound();
    void StopBraceSound();
    void StopCourtesySound();
    void StopBusStopSound();
    void StopAdvanceSound();
    void StopStudioSound();
    void StopWindowSound();
    TWeakObjectPtr<UAudioComponent> EightNotice,EightEcho;
    TWeakObjectPtr<UAudioComponent> BraceNotice;
    TWeakObjectPtr<UAudioComponent> CourtesyNotice;
    TWeakObjectPtr<UAudioComponent> BusStopNotice;
    TWeakObjectPtr<UAudioComponent> AdvanceNotice;
    TWeakObjectPtr<UAudioComponent> StudioNotice;
    TWeakObjectPtr<UAudioComponent> WindowNotice;
    PosadkaContract::Order ContractOrder;
    bool bContractMissing=false;
    bool TickContract(float Dt);
    void ContractSound();
    void StopContractSound();
    TWeakObjectPtr<UAudioComponent> ContractNotice;
    PosadkaOpenAir::Order ConcertOrder;
    bool bConcertMissing=false;
    bool TickOpenAir(float Dt);
    void OpenAirSound();
    void StopOpenAirSound();
    TWeakObjectPtr<UAudioComponent> ConcertNotice;
    PosadkaConvoy::Order ConvoyOrder;
    PosadkaConvoy::Trip Convoy;
    UPROPERTY(Transient) AActor* SoundVan=nullptr;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> SoundParts;
    UPROPERTY(Transient) TArray<UPointLightComponent*> SoundLamps;
    TWeakObjectPtr<UAudioComponent> ConvoyNotice;
    bool TickConvoy(float Dt);
    void ConvoySound(PosadkaConvoy::Event Cue);
    void StopConvoySound();
    void ClearConvoy();
    void UpdateConvoy();
    bool ConvoyPresent() const;
    double ConvoyClear() const;
    PosadkaSiding::Order SidingOrder;
    PosadkaSiding::Take Siding;
    PosadkaSpare::Order SpareOrder;
    bool bSpareMissing=false;
    bool TickSiding(float Dt);
    void SidingSound(PosadkaSiding::Event Cue);
    void StopSidingSound();
    TWeakObjectPtr<UAudioComponent> SidingNotice;
    bool TickSpare(float Dt);
    void SpareSound(PosadkaSpare::Event Cue,bool Jammed);
    void StopSpareSound();
    TWeakObjectPtr<UAudioComponent> SpareNotice;
    PosadkaLatch::Order LatchOrder;
    bool bLatchMissing=false;
    bool TickLatch(float Dt);
    void LatchSound(PosadkaLatch::Event Cue,bool Neighbour);
    void StopLatchSound();
    TWeakObjectPtr<UAudioComponent> LatchNotice;
    PosadkaWall::Order WallOrder;
    bool bWallMissing=false;
    bool TickWall(float Dt);
    void WallSound(PosadkaWall::Event Cue);
    void StopWallSound();
    TWeakObjectPtr<UAudioComponent> WallNotice;
    PosadkaMothersYard::Order LetterOrder;
    bool bLetterMissing=false;
    bool TickLetter(float Dt);
    void LetterSound(PosadkaMothersYard::Event Cue);
    void StopLetterSound();
    TWeakObjectPtr<UAudioComponent> LetterNotice;
    PosadkaDuet::Order DuetOrder;
    bool bDuetMissing=false;
    bool TickDuet(float Dt);
    void DuetSound(PosadkaDuet::Event Cue);
    void StopDuetSound();
    PosadkaProof::Order ProofOrder;
    bool bProofMissing=false;
    bool TickProofDeck(float Dt);
    void ProofSound(PosadkaProof::Event Cue);
    void StopProofSound();
    PosadkaAppraisal::Order AppraisalOrder;
    bool bAppraisalMissing=false;
    bool TickAppraisal(float Dt);
    void AppraisalSound(PosadkaAppraisal::Event Cue);
    void StopAppraisalSound();
    TWeakObjectPtr<UAudioComponent> DuetNotice;
    TWeakObjectPtr<UAudioComponent> ProofNotice;
    TWeakObjectPtr<UAudioComponent> AppraisalNotice;
    PosadkaMarket::Order MarketOrder;
    bool bMarketMissing=false;
    bool TickMarket(float Dt);
    void MarketSound(PosadkaMarket::Event Cue);
    void StopMarketSound();
    TWeakObjectPtr<UAudioComponent> MarketNotice;
    PosadkaWarm::Order WarmOrder;
    bool bWarmMissing=false;
    bool TickWarm(float Dt);
    void WarmSound(PosadkaWarm::Event Cue);
    void StopWarmSound();
    TWeakObjectPtr<UAudioComponent> WarmNotice;
    PosadkaSpot::Order SpotOrder;
    bool bSpotMissing=false;
    bool TickSpot(float Dt);
    void SpotSound(PosadkaSpot::Foley::Event Cue);
    void StopSpotSound();
    TWeakObjectPtr<UAudioComponent> SpotNotice;
    PosadkaDelivery::Trip Delivery;
    bool TickDelivery(float Dt);
    void DeliverySound(PosadkaDelivery::Foley::Event Cue);
    void StopDeliverySound();
    TWeakObjectPtr<UAudioComponent> DeliveryNotice;
    PosadkaHome::Drive ReturnRide;
    bool TickHome(float Dt);
    void HomeSound(PosadkaHome::Foley::Event Cue);
    void StopHomeSound();
    TWeakObjectPtr<UAudioComponent> HomeNotice;
    PosadkaCheckout::Journey Evac;
    bool TickCheckout(float Dt);
    void CheckoutSound(PosadkaCheckout::Foley::Event Cue);
    void StopCheckoutSound();
    TWeakObjectPtr<UAudioComponent> CheckoutNotice;
    TWeakObjectPtr<UAudioComponent> CheckoutSignal;
    PosadkaFamiliar::Call Familiar;
    bool TickFamiliar(float Dt);
    void FamiliarSound();
    void StopFamiliarSound();
    TWeakObjectPtr<UAudioComponent> FamiliarNotice;
    PosadkaFair::Trip Fair;
    bool TickFair(float Dt);
    void FairSound(PosadkaFair::Foley::Event Cue);
    void StopFairSound();
    TWeakObjectPtr<UAudioComponent> FairNotice;
    bool FairStopped() const;
    void UpdateFairWorld();
    void ClearFairWorld();
    void CloseFairView();
    UPROPERTY(Transient) AActor* FairGround=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* FairBag=nullptr;
    UPROPERTY(Transient) ACameraActor* FairCamera=nullptr;
    TWeakObjectPtr<AActor> FairReturn;
    int FairCut=-1;
    bool TickDelights(float Dt);
    void DelightsSound(PosadkaDelights::Foley::Event Cue,unsigned Late=0);
    void StopDelightsSound();
    TWeakObjectPtr<UAudioComponent> DelightsNotice;
    bool TickSteps(float Dt);
    void StepsSound(PosadkaSteps::Foley::Event Cue,unsigned Late=0);
    void StopStepsSound();
    TWeakObjectPtr<UAudioComponent> StepsNotice;
    bool TickDawn(float Dt);
    void DawnSound(PosadkaDawn::Foley::Event Cue);
    void StopDawnSound();
    TWeakObjectPtr<UAudioComponent> DawnNotice;
    bool TickBill(float Dt);
    void BillSound(PosadkaBill::Foley::Event Cue);
    void StopBillSound();
    TWeakObjectPtr<UAudioComponent> BillNotice;
    PosadkaShift::Take Duty;
    bool TickShift(float Dt);
    void ShiftSound(PosadkaShift::Foley::Event Cue);
    void StopShiftSound();
    TWeakObjectPtr<UAudioComponent> ShiftNotice;
    PosadkaBulletin::Take Broadcast;
    bool TickBulletin(float Dt);
    bool CanEnterBulletin() const;
    bool StartBulletin();
    bool UpdateBulletin();
    void StopBulletin(bool bResume=true);
    void LoadBulletinFrames();
    void BulletinSound(PosadkaBulletin::Foley::Event Cue,int Offset=0);
    void StopBulletinSound();
    TWeakObjectPtr<UAudioComponent> BulletinNotice;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> BulletinFrames;
    UPROPERTY(Transient) AActor* BulletinRoom=nullptr;
    UPROPERTY(Transient) ACameraActor* BulletinEye=nullptr;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> BulletinParts;
    UPROPERTY(Transient) TArray<UPointLightComponent*> BulletinLights;
    UPROPERTY(Transient) UPosadkaHero* BulletinFriend=nullptr;
    TWeakObjectPtr<AActor> BulletinReturn,BulletinCar;
    bool bBulletinPaused=false;
    int32 BulletinCut=-1;
    PosadkaStarlet::Night Motel;
    bool TickStarlet(float Dt);
    bool CanEnterStarlet() const;
    bool SpotLocal(int Id,int Piece,std::string& Key,FVector& Position) const;
    bool bSpotLocal[2]={};
    // №93. Положение без нагрузки читаем при загрузке, включая локальный комплект.
    FVector SummitMounts[9]{};
    bool StartClashWorld();
    bool UpdateClashWorld();
    void ReleaseClash(bool bResume);
    bool PlaceSpotCars(USceneComponent* Root);
    bool UpdateSpotCars();
    bool StartStarlet();
    bool UpdateStarlet();
    void StopStarlet(bool bResume=true);
    void StarletSound(PosadkaStarlet::Foley::Event Cue);
    void StopStarletSound();
    TWeakObjectPtr<UAudioComponent> StarletNotice;
    UPROPERTY(Transient) AActor* StarletRoom=nullptr;
    UPROPERTY(Transient) ACameraActor* StarletEye=nullptr;
    UPROPERTY(Transient) APosadkaKasper* WarmGuest=nullptr;
    UPROPERTY(Transient) TArray<UStaticMeshComponent*> SpotCars;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> StarletParts;
    UPROPERTY(Transient) TArray<UPointLightComponent*> StarletLights;
    UPROPERTY(Transient) UPosadkaHero* TermsCaptain=nullptr;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> TermsProps;
    UPROPERTY(Transient) UPosadkaHero* StarletPatient=nullptr;
    UPROPERTY(Transient) UPosadkaHero* StarletFriend=nullptr;
    TWeakObjectPtr<AActor> StarletReturn,StarletCar;
    bool bStarletPaused=false;
    bool bClashStream=false;
    int32 StarletCut=-1;
    PosadkaWest::Escape WestRun;
    PosadkaWest::Memory WestNote;
    PosadkaWest::Cabin WestAudio;
    UPROPERTY(Transient) UAudioComponent* WestEngine=nullptr;
    UPROPERTY(Transient) USoundWaveProcedural* WestLoop=nullptr;
    TWeakObjectPtr<UAudioComponent> WestNotice;
    void LoadWestSound();
    void WestMotor(double SpeedMs,bool Siren);
    void StopWestSound();
    void WestAnswer(int Pick);
    bool TickWest(float Dt);
    void UpdateWestWorld(float Dt);
    bool bWestStream=false;
    void WestStream(bool Run);
    void WestReturn();
    void UpdateWestSignals();
    void ClearWestSignals();
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> WestMarkers;
    UPROPERTY(Transient) UPointLightComponent* WestLamp=nullptr;
    void ClearWest();
    UPROPERTY(Transient) AActor* WestVan=nullptr;
    UPROPERTY(Transient) UPosadkaHero* WestPilot=nullptr;
    UPROPERTY(Transient) TArray<UProceduralMeshComponent*> WestParts;
    UPROPERTY(Transient) TArray<UPointLightComponent*> WestLights;
    PosadkaWard::Rescue WardRun;
    bool TickWard(float Dt);
    void WardSound(bool Start,bool Caught);
    UPROPERTY(Transient) USoundWaveProcedural* WardReel=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* WardBase=nullptr;
    UPROPERTY(Transient) UPosadkaHero* WardPatient=nullptr;
    bool bWardAnimated=false;
    bool PlacePatient();
    void UpdateWardWorld();
    void PoseWard();
    PosadkaSmoke::Yard AshYard;
    bool TickSmoke(float Dt);
    void UpdateSmokeWorld(float Dt);
    void PoseSmokeGate();
    void ClearSmokeWorld();
    UPROPERTY(Transient) AActor* YardFence=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* YardLeaf=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* YardGrip=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* SmokeMist=nullptr;
    UPROPERTY(Transient) UPointLightComponent* SmokeLight=nullptr;
    double SmokeSeconds=0.;
    void SmokePlume(float Dt,bool Enabled);
    UPROPERTY(Transient) UAudioComponent* SmokeFire=nullptr;
    UPROPERTY(Transient) USoundWaveProcedural* SmokeLoop=nullptr;
    TWeakObjectPtr<UAudioComponent> SmokeAlert;
    FVector SmokeSource=FVector::ZeroVector;
    void SmokeSound(PosadkaSmoke::Cue Cue);
    void SmokeAmbience(bool Enabled,float X,float Y);
    PosadkaBeat::Drive BeatRide;
    bool TickBeatDrive(float Dt);
    void BeatSound(bool bReply);
    UPROPERTY(Transient) AActor* ClinicCart=nullptr;
    bool TickRiver(float Dt);
    void RiverSound(PosadkaRiver::Cue Sound);
    void UpdateRiverWorld();
    void PoseRiver();
    void ClearRiver();
    UPROPERTY(Transient) AActor* StrandedBus=nullptr;
    UPROPERTY(Transient) AActor* RiverStore=nullptr;
    UPROPERTY(Transient) AActor* RiverPier=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* RiverLamps=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* StoreDoor=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* StoreBag=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* RiverPlank=nullptr;
    PosadkaChapters::GarageTake GarageTake;
    bool TickGarageTake(float Dt);
    PosadkaRow::Visit RowScene;
    bool TickRow(float Dt);
    void RowSound(bool bReply);
    void StopRowSound();
    PosadkaBox::Run BoxRun;
    PosadkaSpotter::Cue BoxCue;
    PosadkaSoundcheck::Set CheckSet;
    bool bBoxMenu=false;
    double BoxFootZ=0.,BoxRetryAt=0.;
    UPROPERTY(Transient) AActor* BoxSite=nullptr;
    UPROPERTY(Transient) UPosadkaHero* BoxGuide=nullptr;
    PosadkaBox::Pose BoxPosition() const;
    void UpdateBoxSite();
    bool ShowSpotter(float Dt);
    void CloseSpotter();
    bool TickBoxes(float Dt);
    void BoxContact(double Side,double Kmh);
    void PlayCheck(int32 I);
    void StopCheck();
    PosadkaGate::Visit Gate;
    void TickChapterMap(float Dt);
    void UpdateBusApproach(float Dt,double Distance);
    bool TickGate(float Dt);
    bool StartGate();
    bool UpdateGate();
    void StopGate();
    void GateSound();
    void GateReply();
    TWeakObjectPtr<UAudioComponent> GateEcho;
    PosadkaDitch::Search Ditch;
    UPROPERTY(Transient) APosadkaCivilCar* LostCar=nullptr;
    double LostRetryAt=0.;
    bool PlaceLostCar(double X,double Y,double Yaw,float Dt);
    void ClearLostCar();
    bool TickDitch(float Dt);
    void BeginPull();
    void StopPull();
    void StopBeacon();
    void UpdateDitchWorld(float Dt);
    PosadkaFreight::Trip Freight;
    PosadkaVerse::Recording Verse;
    PosadkaDebt::Session Debt;
    PosadkaCafe::Take Cafe;
    PosadkaCafe::Trip CafeRoad;
    PosadkaCafe::Ignition Starter;
    void StarterSound(PosadkaCafe::Ignition::Event Turn);
    bool bCafeMenu=false;
    int CafeHandoff=0;
    bool FinishCafe();
    void AdvanceCafe(float Dt,bool bRespond);
    bool bChapterProbe=false;
    int32 ChapterProbeWait=0,ChapterProbeCuts=0;
    bool TickChapterProbe();
    int32 EncoreProbeCuts=0;
    bool TickEncoreProbe();
    int32 StudioProbeFrame=-1;
    bool TickStudioProbe();
    bool StudioSetReady() const;
    int32 AdvanceProbeFrame=-1;
    bool TickAdvanceProbe();
    bool AdvanceSetReady() const;
    int32 SuiteProbeFrame=-1;
    bool TickSuiteProbe();
    bool SuiteSetReady() const;
    int32 LotProbeFrame=-1;
    bool TickLotProbe();
    bool LotSetReady() const;
    int32 ApronProbeFrame=-1;
    bool TickApronProbe();
    bool ApronSetReady() const;
    int32 CourtesyProbeFrame=-1;
    bool TickCourtesyProbe();
    bool CourtesySetReady() const;
    bool StartCafe();
    bool UpdateCafe();
    void StopCafe();
    void CafeSound();
    bool TickCafe(float Dt);
    bool TickDebt(float Dt);
    const char* ChapterPoint() const;
    bool TickFreight(float Dt);
    bool StartVerse();
    bool UpdateVerse(float Dt);
    void StopVerse(bool bReturnToRoad=true);
    void PlayVerse();
    void StopVerseSound();
    void PlayDebt();
    void PlayIdent(int Cuts);
    void CloseDebt();
    bool bChapters=false;
    bool bStudioTrial=false,bBankTrial=false;
    int32 SignalTrial=0; // 1–3 у номера 405, 4–6 на выезде от ДК
    int32 ApronTrial=0; // 1 ДК, 2 поле без механика, 3 поле с механиком
    int32 CinemaTrial=0; // 1 платный дуэт, 2 бесплатное соло, 3 возврат билетов
    PosadkaPlayout::Tail VoiceTail;
    PosadkaChapters::Rehearsal Chapters;
    FString ChapterWarning;
    bool ChapterRole() const;
    double ChapterDistance() const;
    bool CanPassKey() const;
    bool AtRestForKey() const;
    FString StoryWarning;
    double StoryDistance(PosadkaStory::Stop Destination) const;
    FString StoryPoint() const;

private:
    bool bLeadPending=false;
    bool bStoryPrimary=false,bStoryRehearsal=false,bStoryDriving=false;
    bool bKrosPending=false,bMissingCast=false;
    UPROPERTY(Transient) APosadkaKros* Kros=nullptr;
    UPROPERTY(Transient) ACameraActor* StoryCamera=nullptr;
    TMap<FString,FVector2D> StoryPoints;
    std::array<uint8_t,8> StoryDisk{};
    bool ReadStory();
    bool PassKey();
    bool SwapStoppedDriver();
    bool TickDuo();
    void RestoreLead();
    void RecordLead();
    bool CheckStoryPair();
    bool SaveStory();
    void BeginStory();
    bool StartKros();
    PosadkaDitch::Radio DitchMix;
    UPROPERTY(Transient) UAudioComponent* DitchAudio=nullptr;
    UPROPERTY(Transient) USoundWaveProcedural* DitchWave=nullptr;
    TWeakObjectPtr<UAudioComponent> ChapterSignal;
    void ChapterReply(bool bBell);
    std::string ChapterDisk;
    void BeginChapters();
    bool TickChapters(float Dt);
    void SaveChapters();
    bool TickStory(float Dt);
    void TickProof(float Dt);
    UPROPERTY(Transient) URectLightComponent* StoryFill=nullptr;
    void StoryLight(bool bDriverShot,bool bRight=false);
    void EndStoryShot();
    PosadkaStory::Rescue::Signal MixerSignal;
    TSharedPtr<FPosadkaRescueStage> RescueStage;
    UPROPERTY(Transient) AActor* RescueRoom=nullptr;
    AActor* CreateRescueRoom();
    bool LostRescueView() const;
    bool ShowRescue();
    void StopRescue();
    UPROPERTY(Transient) UAudioComponent* FinaleSound=nullptr;
    UPROPERTY(Transient) USoundWaveProcedural* FinaleWave=nullptr;
    PosadkaSound::FinaleTrack FinaleMix;
    FDelegateHandle FinaleFocus;
    void FinaleAudio();
    void StopFinaleAudio();
    TSharedPtr<FPosadkaKeysPlayer> KeysPlayer;
    void UpdateKeysAudio();
    void StopKeysAudio();
    bool bTakingShots=false;
    UPROPERTY(Transient) ACameraActor* ShotCamera=nullptr;
    TSharedPtr<FPosadkaShotRun> ShotRun;
    void BeginShots();
    void PlaceShot();
    void TickShots();
    void EndShots();
    UPROPERTY() APosadkaShower* Shower=nullptr;
    UPROPERTY() APlayerController* Driver = nullptr;
    UPROPERTY() TArray<USpotLightComponent*> Headlights;
    UPROPERTY() ACameraActor* Orbit = nullptr;
    UPROPERTY() UDirectionalLightComponent* Sun = nullptr;
    UPROPERTY() USkyLightComponent* Sky = nullptr;
    UPROPERTY() UDirectionalLightComponent* Moon = nullptr;
    UPROPERTY() USkyAtmosphereComponent* Atmosphere = nullptr;
    UPROPERTY() UVolumetricCloudComponent* Clouds = nullptr;
    UPROPERTY() UExponentialHeightFogComponent* Haze = nullptr;
    UPROPERTY() UPostProcessComponent* Grade = nullptr;
    UPROPERTY() UMaterialParameterCollection* WeatherParams = nullptr;
    UPROPERTY() TArray<APosadkaCivilCar*> Civilians;
    UPROPERTY() APosadkaCrossing* Crossing=nullptr;
    UPROPERTY() APosadkaMeadow* Meadow=nullptr;
    UPROPERTY() UPosadkaPassAudio* PassAudio=nullptr;
    PosadkaTraffic::Flow Traffic;
    PosadkaStory::StationRun StationPickup;
    UPROPERTY(Transient) UPosadkaHero* Passenger=nullptr;
    UPROPERTY(Transient) UProceduralMeshComponent* HandsetMesh=nullptr;
    PosadkaStory::PhoneTake PhoneTake;
    PosadkaPassenger::SeatReply PassengerReply;
    bool bPhoneInsert=false;
    void TickPassenger(float Dt);
    void TickFreeRider(float Dt);
    int32 FreeRiderRole=INDEX_NONE;
    double FreeRiderSeconds=0.,FreeRiderIdle=0.;
    void TickBeatRider(float Dt);
    double RiderClock=0.;
    bool bBeatRider=false;
    void HidePassenger();
    FVector StationEye(const FTransform& Cabin) const;
    PosadkaStory::NumberView StationPlate() const;
    void TakeStationPhoto(PosadkaStory::NumberView Plate);
    UPROPERTY() TArray<APosadkaCivilCar*> Patrols;
    bool bPendingStars=true;
    PosadkaRoadblock::Block Roadblock;
    UPROPERTY() AActor* Barricade=nullptr;
    UPROPERTY() UProceduralMeshComponent* SpikeMesh=nullptr;
    void UpdatePursuit(float Dt,bool Restart=false);
    void UpdateRoadblock(float Dt,bool Restart=false);
    PosadkaTraffic::Pose* PatrolCar(APosadkaCivilCar* Civil);
    bool LoadTraffic();
    int32 UpdateTraffic(float Dt,bool Restart=false);
    UPROPERTY() AActor* Street = nullptr;
    UPROPERTY() UMaterialInstanceDynamic* StreetGlass = nullptr;
    FString StreetGlassSlot;
    void UpdateLenses(bool bRebind=false);
    UPROPERTY() UMaterialInstanceDynamic* HeadLens=nullptr;
    UPROPERTY() UMaterialInstanceDynamic* RightLens=nullptr;
    UPROPERTY() UMaterialInstanceDynamic* TailLens=nullptr;
    UPROPERTY() UMaterialInstanceDynamic* HatchLens=nullptr;
    UPROPERTY() UMaterialInstanceDynamic* RackLens=nullptr;
    UPROPERTY() USpotLightComponent* RackBeam=nullptr;
    UPROPERTY() UMaterialInstanceDynamic* FogLens=nullptr;
    UPROPERTY() TArray<USpotLightComponent*> FogBeams;
    UPROPERTY() TArray<USpotLightComponent*> BrakeReflections;
    int32 LensMask=-1;
    UPROPERTY() TArray<USpotLightComponent*> StreetLights;
    PosadkaWeather::StreetPool StreetPool;
    FVector LightOrigin = FVector::ZeroVector;
    double LampPower = -1.;
    float AppliedWetness = -1.f;
    TOptional<bool> ManualBeams;
    void UpdateStreet(const FVector& Location);
    void CheckWeather();
    UPROPERTY() AActor* Room = nullptr;
    UPROPERTY() TArray<UStaticMeshComponent*> Parts;
    UPROPERTY() TArray<UStaticMeshComponent*> FleetPanels;
    UPROPERTY() TArray<UStaticMeshComponent*> GaugeNeedles;
    void UpdateGauges();
    UPROPERTY() TMap<int32, AActor*> ActiveTiles;
    UPROPERTY() TMap<int32, AActor*> DetailTiles;
    UPROPERTY() AActor* Kubena = nullptr;
    UPROPERTY() TMap<int32, UInstancedStaticMeshComponent*> TreeGroups;

    FTransform Saved;
    FVector LastStream = FVector::ZeroVector;
    FPosadkaUpscale Upscale;
    int32 StartIndex = 0;
    UPROPERTY() TMap<FString,UStaticMeshComponent*> Fitted;
    UPROPERTY() UAudioComponent* RoomAudio = nullptr;
    UPROPERTY() USoundWaveProcedural* RoomWave = nullptr;
    PosadkaSound::RoomTone RoomTone;
    PosadkaSound::Master StoryMaster;
    void LoadStoryMaster();
    void GarageAudio(int32 Event = 0);
    PosadkaOrbit::Camera Rig;
    PosadkaOrbit::View ReturnView = PosadkaOrbit::Overview;
    bool bMirrorCard = false;
    int32 AppliedColor = -1, AppliedFinish = -1;
    PosadkaLacquer::Mix AppliedMix;
    std::array<PosadkaLacquer::Mix,4> AppliedWheels{};
    bool AppliedStamped[2]={false,false};
    PosadkaStyle::PrintSet AppliedWrap{};
    int32 AppliedOpacity = -1;
    int32 AppliedFace[2] = {-1,-1}, AppliedLip[2] = {-1,-1};
    bool bOrbiting = false, bComparingMouse = false, bSlidingOpacity = false;
    FVector2D PinPointer = FVector2D(-1,-1);
    FVector2D LastPointer = FVector2D::ZeroVector;
    TSharedPtr<FStreamableHandle> CatalogLoad;
    void WarmCatalog();
    bool bKharovsk=false;
    void DemoNotice(float Seconds);
    bool BudgetMode();
    void Purchase(PosadkaShop::Job Work,bool Confirm=false);
    void OrderInput(float Dt);
    bool WriteBuild(const std::string& DataBytes);
    FVector2D OrderPointer{-1,-1};
    void LoadBuild();
    void SaveBuild();
    bool bPrimaryValid = false;
    bool bFleetValid = false;
    PosadkaLacquer::FleetPaint FleetPaint;
    PosadkaStyle::FleetWheels FleetWheels;
    PosadkaStance::FleetRide FleetRide;
    void LoadFleetRide();
    void SaveFleetRide();
    bool bWheelsValid=false;
    void LoadFleetWheels();
    void SaveFleet(bool Body,bool Wheels);
    bool CheckFleetWheels();
    bool CheckFleetRide();
    UStaticMeshComponent* FitMesh(const FString& Key,USceneComponent* Parent,const std::string& ModelId,
                                  double Offset,bool& NewPart);
    void SyncWheels();
    PosadkaLacquer::Mix AppliedBody;
    void LoadFleetPaint();
    void SyncFleetPaint();
    bool CheckFleetPaint();
    bool LoadCatalog();
    void SyncStyle();
    void OpenEnamel(int32 InitialZone=0);
    void EnamelInput(float Dt);
    int32 BenchIndex=-1;
    float BenchDelay=0;
    int32 EnamelDirection=0;
    float EnamelDelay=0;
    int32 RideDirection=0;
    float RideDelay=0;
    void RideInput(float Dt);
    PosadkaPerf::Bonnet Hood;
    PosadkaPerf::EngineParts Mounted;
    void SyncEngineParts();
    void OpenPerformance();
    void PerformanceInput(float Dt);
    void InspectEngine(float Dt);
    void WorkshopInput(float Dt);
    UPROPERTY() UTexture2D* StickerTexture = nullptr;
    TArray<uint8> StampMasks;
    PosadkaInk::Surface Ink;
    bool bAppliedStickers = false;
    PosadkaOrbit::Shot LastStickerShot{};
    TSharedPtr<SWidget> LetterBox;
    bool bLetterGate=false;
    void OpenLetterBox(bool Edit);
    void CloseLetterBox();
    void StickerInput();
    void LoadFilms();
    void SaveFilms();
    void UpdateStickers(bool Sync=true);
    bool CheckFleetFilms();
    void Environment();
    void Lamps(bool bOn);
    bool TryReturn(bool bForce);
    void CheckWorld();
    void TimeOfDay();
    void Stream(const FVector& Location, bool bForce);
    void BuildTile(int32 Index, bool bDetail);
    void UpdatePlants(int32 Index, AActor* Group, const FVector& Center, const FVector& Location, bool bTrees);
    void GoToStart();
    void SelectCar(int32 Index);
    void Workshop();
    void LookAround(float DeltaSeconds);
};
