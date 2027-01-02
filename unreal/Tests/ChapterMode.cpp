// Checks the actual game-mode methods with a temporary Saved folder, real journal
// files and the real Remix clock. Camera ownership and actor spawning are mocked.
#include "ChapterFileMock.h"
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include "PosadkaChapters.h"
#include "PosadkaEarlyChoice.h"
#include "PosadkaPlayout.h"
#include "PosadkaCafe.h"
#include "PosadkaCafePose.h"
#include "PosadkaDebt.h"
#include "PosadkaFreight.h"
#include "PosadkaDitch.h"
#include "PosadkaGate.h"
#include "PosadkaSoundcheck.h"
#include "PosadkaBoxRide.h"
#include "PosadkaRow.h"
#include "PosadkaGarageTake.h"
#include "PosadkaRiver.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaSmoke.h"
#include "PosadkaWard.h"
#include "PosadkaWestDrive.h"
#include "PosadkaSidingSound.h"
#include "PosadkaBankYard.h"
#include "PosadkaEscape.h"
#include "PosadkaLineRun.h"
#include "PosadkaPardonGuide.h"
#include "PosadkaLandingGuide.h"
#include "PosadkaRotorGuide.h"
#include "PosadkaRoccoRoad.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaWharfRoad.h"
#include "PosadkaPursuit.h"
#include "PosadkaConvoy.h"
#include "PosadkaSoundcheckSound.h"
#include "PosadkaSidingRun.h"
#include "PosadkaCylinderRun.h"
#include "PosadkaCylinderCues.h"
#include "PosadkaStarlet.h"
#include "PlayoutTimes.h"
#include "PosadkaRelayGuide.h"
#include "OpenAirReview.h"
#include "AdvanceReview.h"
#include "StudioReview.h"
#include "PosadkaStudioProps.h"
#include "WindowReview.h"
#include "ContractReview.h"
#include "PosadkaDeliveryRun.h"
#include "CheckoutReview.h"
#include "PosadkaBulletin.h"
#include "PosadkaShiftCues.h"
#include "PosadkaBillCues.h"
#include "PosadkaDawnCues.h"
#include "PosadkaStepsCues.h"
#include "StepsReview.h"
#include "DelightsReview.h"
#include "PosadkaDelightsCues.h"
#include "PosadkaDawnRoad.h"
#include "PosadkaFair.h"
#include "PosadkaFamiliar.h"
#include "PosadkaFairSound.h"
#include "PosadkaBulletinSound.h"
#include "PosadkaStarletSound.h"
#include "PosadkaSmokeSound.h"
#include "PosadkaRiverSound.h"
#include "PosadkaVerse.h"
#include "PosadkaEncore.h"
#include "PosadkaEncorePose.h"

#define UTF8_TO_TCHAR(X) (X)
namespace PosadkaLineup { constexpr int Torp=3,Troyka=21; }
enum class EKeys {None,W,S,A,D,H,F6,PageDown,E,BackSpace,R,F,G,M,Tab,One,Two,Three,I,Enter};
using FKey=EKeys;
struct FVector2D
{
    double X,Y,Z=0.;
    double Size() const {return std::hypot(X,Y,Z);}
    static double Distance(FVector2D A,FVector2D B){return std::hypot(A.X-B.X,A.Y-B.Y);}
};
struct Seat
{
    bool Ready=true,Partner=false,Visible=false;
    int Outfit=0;
    bool HasTakeOutfit(int Slot) const {return Ready && Outfit==Slot;}
    bool IsVisible() const {return Visible;}
    bool HasRole(bool Friend) const {return Partner==Friend;}
    bool SetPartner(bool Friend){if (!Ready) return false;Partner=Friend;return true;}
};
bool IsValid(const Seat* V){return V!=nullptr;}
struct Vehicle
{
    Seat DriverSeat;
    bool Ticking=true;
    bool IsActorTickEnabled() const {return Ticking;}
    bool HidePilot=false;
    bool DriverVisible() const {return !HidePilot;}
    Seat* Pilot=&DriverSeat;
    bool Overturned=false;
    bool bGrounded=true,ContactPatch[4]={true,true,true,true};
    struct {double Height=170.;double Clearance() const{return Height;}} Ride;
    FVector2D At{},Forward{1.,0.};
    FVector2D Speed{};
    FVector2D GetVelocity() const {return Speed;}
    FVector2D GetActorLocation() const {return At;}
    FVector2D GetActorForwardVector() const {return Forward;}
    const Vehicle& TyreState() const {return *this;}
    void Repair(){Overturned=false;}
};
bool IsValid(const Vehicle* V){return V!=nullptr;}
struct APosadkaMode
{
    PosadkaBill::Take BillRun;
    PosadkaConvoy::Trip Convoy;
    PosadkaConvoy::Order ConvoyOrder;
    bool Van=true;
    double Ahead=1000.;
    std::vector<PosadkaConvoy::Event> Radio;
    double ConvoyClear() const {return Ahead;}
    bool ConvoyPresent() const {return Van;}
    void ClearConvoy(){}
    void StopConvoySound(){Radio.clear();}
    void ConvoySound(PosadkaConvoy::Event E){Radio.push_back(E);}
    bool TickConvoy(float);
    PosadkaSiding::Order SidingOrder;
    PosadkaSiding::Take Siding;
    PosadkaLine::Order LineOrder;
    PosadkaLine::Run LineRun;
    PosadkaEscape::Order EscapeOrder;
    PosadkaEscape::Run EscapeRun;
    PosadkaBankYard::Order YardOrder;
    PosadkaBankYard::Run BankYard;
    std::vector<PosadkaBankYard::Event> YardRadio;
    void ClearBankYard(){}
    void BankYardSound(PosadkaBankYard::Event E)
    {
        if (WithOutput) VoiceTail.Arm(.001*PosadkaBankYard::DurationMs);
        YardRadio.push_back(E);
    }
    void StopBankYardSound(){VoiceTail={};YardRadio.clear();}
    bool TickBankYard(float);
    PosadkaEight::Order EightOrder;
    PosadkaBrace::Order BraceOrder;
    PosadkaCourtesy::Order CourtesyOrder;
    PosadkaBusStop::Order BusStopOrder;
    PosadkaCylinder::Order CylinderOrder;
    PosadkaCylinder::Run CylinderRun;
    PosadkaHeir::Approach HeirBump;
    PosadkaMeet::Order MeetOrder;
    PosadkaMidnight::Order MidnightOrder;
    PosadkaRelay::Order RelayOrder;
    PosadkaCargo::Order CargoOrder;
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
    PosadkaAirlift::Order AirliftOrder;
    PosadkaLeft::Order LeftOrder;
    PosadkaScore::Order ScoreOrder;
    bool bMeetMissing=false;
    bool bMidnightMissing=false;
    bool bRelayMissing=false;
    bool bCargoMissing=false;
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
    bool bAirliftMissing=false;
    bool bLeftMissing=false;
    bool bScoreMissing=false;
    bool TickMeet(float Dt);
    bool TickMidnight(float Dt);
    bool TickRelay(float Dt);
    bool TickCargo(float Dt);
    bool TickBackwater(float Dt);
    bool TickPier(float Dt);
    bool TickClash(float Dt);
    bool TickSummit(float Dt);
    bool bSummitMissing=false;
    int AirCue=0;
    void StopSummitSound(){AirCue=0;VoiceTail={};}
    void SummitSound()
    {
        StopSummitSound();AirCue=Motel.Summit.Cue();
        if (!Motel.Summit.Loop()) VoiceTail.Arm(Motel.Summit.Duration());
    }
    void TickTerms(float Dt);
    bool StartTermsWorld(){return UpdateClashWorld();}
    void TermsSound(){StopBendSound();VoiceTail={};}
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
    bool TickAirlift(float Dt);
    bool TickLeft(float Dt);
    bool TickScore(float Dt);
    std::vector<PosadkaMeet::Phase> MeetCues;
    std::vector<PosadkaMidnight::Phase> MidnightCues;
    std::vector<PosadkaRelay::Phase> RelayCues;
    std::vector<PosadkaCargo::Phase> CargoCues;
    std::vector<PosadkaBackwater::Phase> BackwaterCues;
    std::vector<PosadkaPier::Phase> PierCues;
    std::vector<PosadkaDesk::Phase> DeskCues;
    std::vector<PosadkaPardon::Phase> PardonCues;
    std::vector<PosadkaLanding::Phase> LandingCues;
    std::vector<PosadkaRotor::Phase> RotorCues;
    std::vector<PosadkaRocco::Phase> RoccoCues;
    std::vector<PosadkaRoof::Phase> RoofCues;
    std::vector<PosadkaGrace::Phase> GraceCues;
    std::vector<PosadkaPrice::Phase> PriceCues;
    std::vector<PosadkaWharf::Phase> WharfCues;
    std::vector<PosadkaGift::Phase> GiftCues;
    std::vector<PosadkaReel::Phase> ReelCues;
    std::vector<PosadkaHalt::Phase> HaltCues;
    std::vector<PosadkaSpool::Phase> SpoolCues;
    std::vector<PosadkaLot::Phase> LotCues;
    std::vector<PosadkaSilence::Phase> SilenceCues;
    std::vector<PosadkaApron::Phase> ApronCues;
    std::vector<PosadkaAirlift::Phase> AirliftCues;
    std::vector<PosadkaLeft::Phase> LeftCues;
    std::vector<PosadkaScore::Phase> ScoreCues;
    void MeetSound(){MeetCues.push_back(Motel.Meet.Now);}
    void MidnightSound(){MidnightCues.push_back(Motel.Midnight.Now);}
    void RelaySound(){RelayCues.push_back(Motel.Relay.Now);}
    void CargoSound(){CargoCues.push_back(Motel.Cargo.Now);}
    int BeltClicks=0;
    int Rejects=0;
    void SilenceReject(){++Rejects;}
    void LotGain(float Gain){assert(Gain>=0.f && Gain<=1.f);}
    void SilenceGain(float Gain){assert(Gain>=0.f && Gain<=1.f);}
    int Throws=0,Splashes=0;
    void PierWater(bool Landing){if (Landing) ++Splashes;else ++Throws;}
    void BackwaterBelt(){++BeltClicks;}
    void BackwaterSound(){BackwaterCues.push_back(Motel.Backwater.Now);}
    void PierSound(){PierCues.push_back(Motel.Pier.Now);}
    bool LotListening=false;
    void LotCompareSound(){LotListening=true;}
    int RotorCalls=0;
    int RoccoCalls=0;
    void RotorCue(){++RotorCalls;}
    void RoccoCue(int N){assert(N==1 || N==2);++RoccoCalls;}
    int RoofClicks=0;
    int GraceClicks=0;
    int PriceClicks=0;
    int WharfClicks=0;
    int GiftClicks=0;
    int ReelClicks=0;
    void RoofClick(){++RoofClicks;}
    void GraceClick(){++GraceClicks;}
    void PriceClick(){++PriceClicks;}
    void WharfClick(){++WharfClicks;}
    void GiftClick(){++GiftClicks;}
    void ReelClick(){++ReelClicks;}
    void OfferPlayback(){PardonCues.push_back(PosadkaPardon::Phase::Call);}
    std::vector<int> BendCues;
    void BendSound(int Cue){BendCues.push_back(Cue);}
    void StopBendSound(){BendCues.clear();}
    void DeskSound(){DeskCues.push_back(Motel.Desk.Now);}
    void PardonSound(){PardonCues.push_back(Motel.Pardon.Now);}
    void LandingSound(){LandingCues.push_back(Motel.Landing.Now);}
    void RotorSound(){RotorCues.push_back(Motel.Rotor.Now);}
    void RoccoSound(){RoccoCues.push_back(Motel.Rocco.Now);}
    void RoofSound(){RoofCues.push_back(Motel.Roof.Now);}
    void GraceSound(){GraceCues.push_back(Motel.Grace.Now);}
    void PriceSound(){PriceCues.push_back(Motel.Price.Now);}
    void WharfSound(){WharfCues.push_back(Motel.Wharf.Now);}
    void GiftSound(){GiftCues.push_back(Motel.Gift.Now);}
    void ReelSound(){ReelCues.push_back(Motel.Reel.Now);}
    int RoadCalls=0;
    void HaltSound()
    {
        if (Motel.Halt.Speaker.Active()) {assert(!Motel.Halt.Active());++RoadCalls;}
        else HaltCues.push_back(Motel.Halt.Now);
    }
    void SpoolSound(){SpoolCues.push_back(Motel.Spool.Now);}
    int PipeSound=0;
    void SpoolKnockSound(int Cue){assert(Cue>=1 && Cue<=4);PipeSound=Cue;}
    void LotSound(){LotCues.push_back(Motel.Lot.Now);}
    void SilenceSound(){SilenceCues.push_back(Motel.Silence.Now);}
    void ApronSound(){ApronCues.push_back(Motel.Apron.Now);}
    void AirliftSound(){AirliftCues.push_back(Motel.Airlift.Now);}
    void LeftSound(){LeftCues.push_back(Motel.Left.Now);}
    void ScoreSound(){ScoreCues.push_back(Motel.Score.Now);}
    PosadkaHeir::Order HeirOrder;
    bool bHeirMissing=false;
    bool TickHeir(float Dt);
    std::vector<PosadkaHeir::Phase> HeirCues;
    void HeirSound(){HeirCues.push_back(Motel.Heir.Now);}
    void StopMeetSound(){MeetCues.clear();}
    void StopMidnightSound(){MidnightCues.clear();}
    void StopRelaySound(){RelayCues.clear();}
    void StopCargoSound(){CargoCues.clear();}
    void StopBackwaterSound(){BackwaterCues.clear();}
    void StopPierSound(){PierCues.clear();}
    void StopDeskSound(){VoiceTail={};DeskCues.clear();}
    void StopPardonSound(){VoiceTail={};PardonCues.clear();}
    void StopLandingSound(){VoiceTail={};LandingCues.clear();}
    void StopRotorSound(){VoiceTail={};RotorCues.clear();}
    void StopRoccoSound(){VoiceTail={};RoccoCues.clear();}
    void StopRoofSound(){VoiceTail={};RoofCues.clear();}
    void StopGraceSound(){VoiceTail={};GraceCues.clear();}
    void StopPriceSound(){VoiceTail={};PriceCues.clear();}
    void StopWharfSound(){VoiceTail={};WharfCues.clear();}
    void StopGiftSound(){VoiceTail={};GiftCues.clear();}
    void StopReelSound(){VoiceTail={};ReelCues.clear();}
    void StopHaltSound(){Motel.Halt.Speaker={};VoiceTail={};HaltCues.clear();}
    void StopSpoolSound(){PipeSound=0;VoiceTail={};SpoolCues.clear();}
    void StopLotSound(){LotListening=false;VoiceTail={};LotCues.clear();}
    void StopSilenceSound(){VoiceTail={};SilenceCues.clear();}
    void StopApronSound(){ApronCues.clear();}
    void StopAirliftSound(){AirliftCues.clear();}
    void StopLeftSound(){LeftCues.clear();}
    void StopScoreSound(){ScoreCues.clear();}
    void StopHeirSound(){HeirCues.clear();}
    PosadkaCinema::Order CinemaOrder;
    PosadkaSolo::Order SoloOrder;
    PosadkaTour::Order TourOrder;
    PosadkaSuite::Order SuiteOrder;
    bool bCinemaMissing=false;
    bool bSoloMissing=false;
    bool bTourMissing=false;
    bool bSuiteMissing=false;
    Vehicle* CylinderOwn=nullptr;
    Vehicle Leased;
    bool LeaseOK=true,RestoreOK=true;
    bool RentCylinder()
    {
        if (!LeaseOK || CylinderOwn || Variant!=PosadkaLineup::Torp) return false;
        CylinderOwn=Car;Leased.At=Car->At;Car=&Leased;Variant=PosadkaLineup::Troyka;return true;
    }
    bool ReturnCylinder()
    {
        if (!RestoreOK || !CylinderOwn) return false;
        Car=CylinderOwn;CylinderOwn=nullptr;Variant=PosadkaLineup::Torp;return true;
    }
    bool TickCylinder(float Dt);
    std::vector<PosadkaCylinder::Event> CylinderCues;
    void CylinderSound(PosadkaCylinder::Event E){QueueTime(E);CylinderCues.push_back(E);}
    void StopCylinderSound(){VoiceTail={};CylinderCues.clear();}
    bool TickCinema(float Dt);
    bool TickSolo(float Dt);
    bool TickTour(float Dt);
    bool TickSuite(float Dt);
    std::vector<PosadkaCinema::Phase> CinemaCues;
    std::vector<PosadkaSolo::Phase> SoloCues;
    std::vector<PosadkaTour::Phase> TourCues;
    std::vector<PosadkaSuite::Phase> SuiteCues;
    void CinemaSound(){CinemaCues.push_back(Motel.Cinema.Now);}
    void SoloSound(){QueueTime(Motel.Solo);SoloCues.push_back(Motel.Solo.Now);}
    void TourSound(){QueueTime(Motel.Tour);TourCues.push_back(Motel.Tour.Now);}
    void SuiteSound(){QueueTime(Motel.Suite);SuiteCues.push_back(Motel.Suite.Now);}
    void StopCinemaSound(){CinemaCues.clear();}
    void StopSoloSound(){VoiceTail={};SoloCues.clear();}
    void StopTourSound(){VoiceTail={};TourCues.clear();}
    void StopSuiteSound(){VoiceTail={};SuiteCues.clear();}
    PosadkaFund::Order FundOrder;
    PosadkaFund::Signal FundSignal;
    bool bFundMissing=false;
    bool TickFund(float Dt);
    std::vector<PosadkaFund::Phase> FundCues;
    std::vector<int> HornReplies;
    void FundHorn(int Reply){HornReplies.push_back(Reply);}
    void FundSound(){QueueTime(Motel.Pool);FundCues.push_back(Motel.Pool.Now);}
    void StopFundSound(){VoiceTail={};FundCues.clear();}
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
    bool TickEight(float);
    bool TickBrace(float);
    bool TickCourtesy(float);
    bool TickBusStop(float);
    bool TickAdvance(float);
    bool TickStudio(float);
    bool TickWindow(float);
    std::vector<PosadkaEight::Phase> EightCues;
    std::vector<PosadkaBrace::Phase> BraceCues;
    std::vector<PosadkaCourtesy::Phase> CourtesyCues;
    std::vector<PosadkaBusStop::Phase> BusStopCues;
    std::vector<PosadkaAdvance::Phase> AdvanceCues;
    std::vector<PosadkaStudio::Phase> StudioCues;
    std::vector<PosadkaWindow::Phase> WindowCues;
    std::vector<int> Clicks;
    void BraceRatchet(int Quarter){Clicks.push_back(Quarter);}
    std::vector<int> Taps;
    void EightTap(int I,bool Hit){Taps.push_back(Hit ? I:-I-1);}
    void EightSound(){EightCues.push_back(Motel.Eight.Now);QueueTime(Motel.Eight);}
    void BraceSound(){QueueTime(Motel.Brace);BraceCues.push_back(Motel.Brace.Now);}
    void CourtesySound(){QueueTime(Motel.Courtesy);CourtesyCues.push_back(Motel.Courtesy.Now);}
    void BusStopSound(){if (WithOutput) VoiceTail.Arm(.001*Motel.BusStop.DurationMs());BusStopCues.push_back(Motel.BusStop.Now);}
    void AdvanceSound(){QueueTime(Motel.Fund);AdvanceCues.push_back(Motel.Fund.Now);}
    void StudioSound(){QueueTime(Motel.Studio);StudioCues.push_back(Motel.Studio.Now);}
    void WindowSound(){QueueTime(Motel.Window);WindowCues.push_back(Motel.Window.Now);}
    void StopEightSound(){EightCues.clear();VoiceTail={};}
    void StopBraceSound(){VoiceTail={};BraceCues.clear();}
    void StopCourtesySound(){VoiceTail={};CourtesyCues.clear();}
    void StopBusStopSound(){VoiceTail={};BusStopCues.clear();}
    void StopAdvanceSound(){VoiceTail={};AdvanceCues.clear();}
    void StopStudioSound(){VoiceTail={};StudioCues.clear();}
    void StopWindowSound(){VoiceTail={};WindowCues.clear();}
    PosadkaContract::Order ContractOrder;
    bool bContractMissing=false;
    bool TickContract(float);
    std::vector<PosadkaContract::Phase> ContractCues;
    void ContractSound(){QueueTime(Motel.Contract);ContractCues.push_back(Motel.Contract.Now);}
    void StopContractSound(){VoiceTail={};ContractCues.clear();}
    PosadkaOpenAir::Order ConcertOrder;
    bool bConcertMissing=false;
    bool TickOpenAir(float);
    std::vector<PosadkaOpenAir::Phase> ConcertCues;
    void OpenAirSound(){ConcertCues.push_back(Motel.Concert.Now);}
    void StopOpenAirSound(){ConcertCues.clear();}
    PosadkaSpare::Order SpareOrder;
    bool bSpareMissing=false;
    bool TickSiding(float Dt);
    std::vector<PosadkaSiding::Event> SidingCues;
    void SidingSound(PosadkaSiding::Event Cue){SidingCues.push_back(Cue);}
    void StopSidingSound(){SidingCues.clear();}
    bool TickSpare(float Dt);
    std::vector<PosadkaSpare::Event> SpareCues;
    void SpareSound(PosadkaSpare::Event Cue,bool Jam){SpareCues.push_back(Cue);Jammed=Jam;}
    bool Jammed=false;
    void StopSpareSound(){SpareCues.clear();}
    PosadkaLatch::Order LatchOrder;
    bool bLatchMissing=false;
    bool TickLatch(float Dt);
    std::vector<PosadkaLatch::Event> LatchCues;
    void LatchSound(PosadkaLatch::Event Cue,bool Neighbour){LatchCues.push_back(Cue);Witness=Neighbour;}
    bool Witness=false;
    void StopLatchSound(){LatchCues.clear();}
    PosadkaWall::Order WallOrder;
    bool bWallMissing=false;
    bool TickWall(float Dt);
    std::vector<PosadkaWall::Event> WallCues;
    void WallSound(PosadkaWall::Event Cue){WallCues.push_back(Cue);}
    void StopWallSound(){WallCues.clear();}
    PosadkaMothersYard::Order LetterOrder;
    bool bLetterMissing=false;
    bool TickLetter(float Dt);
    std::vector<PosadkaMothersYard::Event> LetterCues;
    void LetterSound(PosadkaMothersYard::Event Cue){LetterCues.push_back(Cue);}
    void StopLetterSound(){LetterCues.clear();}
    PosadkaDuet::Order DuetOrder;
    bool bDuetMissing=false;
    bool TickDuet(float Dt);
    std::vector<PosadkaDuet::Event> DuetCues;
    void DuetSound(PosadkaDuet::Event Cue){DuetCues.push_back(Cue);}
    PosadkaProof::Order ProofOrder;
    bool bProofMissing=false;
    bool TickProofDeck(float Dt);
    std::vector<PosadkaProof::Event> ProofCues;
    void ProofSound(PosadkaProof::Event Cue){ProofCues.push_back(Cue);}
    PosadkaAppraisal::Order AppraisalOrder;
    bool bAppraisalMissing=false;
    bool TickAppraisal(float Dt);
    std::vector<PosadkaAppraisal::Event> AppraisalCues;
    void AppraisalSound(PosadkaAppraisal::Event Cue){AppraisalCues.push_back(Cue);}
    void StopDuetSound(){DuetCues.clear();}
    void StopProofSound(){ProofCues.clear();}
    void StopAppraisalSound(){AppraisalCues.clear();}
    PosadkaMarket::Order MarketOrder;
    bool bMarketMissing=false;
    bool TickMarket(float Dt);
    std::vector<PosadkaMarket::Event> MarketCues;
    void MarketSound(PosadkaMarket::Event Cue){MarketCues.push_back(Cue);}
    void StopMarketSound(){MarketCues.clear();}
    PosadkaWarm::Order WarmOrder;
    bool bWarmMissing=false;
    bool TickWarm(float Dt);
    std::vector<PosadkaWarm::Event> WarmCues;
    void WarmSound(PosadkaWarm::Event Cue){WarmCues.push_back(Cue);}
    void StopWarmSound(){WarmCues.clear();}
    PosadkaSpot::Order SpotOrder;
    bool bSpotMissing=false;
    bool TickSpot(float Dt);
    std::vector<PosadkaSpot::Event> SpotCues;
    void SpotSound(PosadkaSpot::Event Cue){SpotCues.push_back(Cue);}
    void StopSpotSound(){SpotCues.clear();}
    PosadkaDelivery::Trip Delivery;
    bool TickDelivery(float Dt);
    std::vector<PosadkaDelivery::Event> DeliveryCues;
    void DeliverySound(PosadkaDelivery::Event Cue){DeliveryCues.push_back(Cue);}
    void StopDeliverySound(){DeliveryCues.clear();}
    PosadkaHome::Drive ReturnRide;
    bool TickHome(float Dt);
    std::vector<PosadkaHome::Event> HomeCues;
    void HomeSound(PosadkaHome::Event Cue){HomeCues.push_back(Cue);}
    void StopHomeSound(){HomeCues.clear();}
    PosadkaCheckout::Journey Evac;
    bool TickCheckout(float);
    std::vector<PosadkaCheckout::Foley::Event> CheckoutCues;
    void CheckoutSound(PosadkaCheckout::Foley::Event Cue){CheckoutCues.push_back(Cue);}
    void StopCheckoutSound(){CheckoutCues.clear();}
    PosadkaFamiliar::Call Familiar;
    bool TickFamiliar(float);
    std::vector<PosadkaFamiliar::Phase> FamiliarCues;
    void FamiliarSound(){FamiliarCues.push_back(Familiar.Now);}
    void StopFamiliarSound(){FamiliarCues.clear();}
    PosadkaFair::Trip Fair;
    bool FairStopped() const {return !Walker && CanPassKey();}
    bool TickFair(float);
    std::vector<PosadkaFair::Foley::Event> FairCues;
    void FairSound(PosadkaFair::Foley::Event Cue){FairCues.push_back(Cue);}
    void StopFairSound(){}
    bool TickDelights(float);
    int ClubStops=0;
    unsigned ClubMask=0;
    std::vector<PosadkaDelights::Foley::Event> ClubCues;
    void DelightsSound(PosadkaDelights::Foley::Event Cue,unsigned Late=0)
    {
        ClubCues.push_back(Cue);ClubMask=Late;
    }
    void StopDelightsSound(){++ClubStops;}
    bool TickSteps(float);
    std::vector<PosadkaSteps::Foley::Event> StepsSounds;
    unsigned LastStepsMask=0;
    void StepsSound(PosadkaSteps::Foley::Event Cue,unsigned Late=0){StepsSounds.push_back(Cue);LastStepsMask=Late;}
    void StopStepsSound(){++StepsStops;}
    int StepsStops=0;
    void LeaveDawn();
    bool TickDawn(float);
    std::vector<PosadkaDawn::Foley::Event> DawnSounds;
    void DawnSound(PosadkaDawn::Foley::Event Cue){DawnSounds.push_back(Cue);}
    void StopDawnSound(){}
    bool TickBill(float);
    int BillSilences=0;
    std::vector<PosadkaBill::Foley::Event> BillSounds;
    void BillSound(PosadkaBill::Foley::Event Cue){BillSounds.push_back(Cue);}
    void StopBillSound(){++BillSilences;}
    PosadkaShift::Take Duty;
    bool TickShift(float);
    int ShiftSilences=0;
    std::vector<PosadkaShift::Foley::Event> ShiftSounds;
    void ShiftSound(PosadkaShift::Foley::Event Cue){ShiftSounds.push_back(Cue);}
    void StopShiftSound(){++ShiftSilences;}
    PosadkaBulletin::Take Broadcast;
    int NewsStarts=0,NewsStops=0,NewsUpdates=0,NewsSilences=0;
    using Sound25=PosadkaBulletin::Foley::Event;
    std::vector<std::pair<Sound25,int>> NewsSounds;
    bool TickBulletin(float);
    bool CanEnterBulletin() const {return Steady && !Pursuit.Stars && IsValid(Car) && !Car->Overturned;}
    bool StartBulletin(){assert(int(Broadcast.Active())+int(Duty.Active())+int(BillRun.Active())==1);++NewsStarts;return Stage && UpdateBulletin();}
    bool UpdateBulletin(){assert(int(Broadcast.Active())+int(Duty.Active())+int(BillRun.Active())==1);++NewsUpdates;return Camera;}
    void BulletinSound(Sound25 Cue,int Offset=0){NewsSounds.emplace_back(Cue,Offset);}
    void StopBulletinSound(){++NewsSilences;}
    void StopBulletin(bool=true){StopBulletinSound();StopShiftSound();StopBillSound();++NewsStops;Broadcast={};Duty={};BillRun={};}
    PosadkaStarlet::Night Motel;
    int MotelStarts=0,MotelStops=0,MotelUpdates=0,MotelSilences=0;
    std::vector<PosadkaStarlet::Foley::Event> MotelSounds;
    bool TickStarlet(float);
    bool CanEnterStarlet() const {return Walker || Steady;}
    bool StartStarlet(){assert(Motel.Active());++MotelStarts;return Stage;}
    bool UpdateStarlet(){assert(Motel.Active());++MotelUpdates;return Camera;}
    void StarletSound(PosadkaStarlet::Foley::Event Cue){MotelSounds.push_back(Cue);}
    void StopStarletSound(){++MotelSilences;}
    bool StartClashWorld(){return StartStarlet();}
    bool UpdateClashWorld(){return UpdateStarlet();}
    void StopStarlet(){if (Motel.Number==93) StopSummitSound();if (Motel.Number==92) StopBendSound();if (Motel.Number==91) {StopDeskSound();StopSpoolSound();}if (Motel.Number==90) StopPardonSound();if (Motel.Number==89) StopLandingSound();if (Motel.Number==88) StopRotorSound();if (Motel.Number==87) StopRoccoSound();if (Motel.Number==86) StopRoofSound();if (Motel.Number==85) StopGraceSound();if (Motel.Number==84) StopPriceSound();if (Motel.Number==83) StopWharfSound();if (Motel.Number==82) StopGiftSound();if (Motel.Number==80) StopReelSound();if (Motel.Number==79) StopHaltSound();if (Motel.Number==78) StopSpoolSound();if (Motel.Number==77) StopLotSound();if (Motel.Number==76) StopSilenceSound();if (Motel.Number==75) StopPierSound();if (Motel.Number==74) StopBackwaterSound();if (Motel.Number==73) StopApronSound();if (Motel.Number==72) StopCargoSound();if (Motel.Number==71) StopRelaySound();if (Motel.Number==70) StopMidnightSound();if (Motel.Number==69) StopAirliftSound();if (Motel.Number==68) StopLeftSound();if (Motel.Number==67) StopMeetSound();if (Motel.Number==66) StopScoreSound();if (Motel.Number==65) StopHeirSound();if (Motel.Number==64) StopCinemaSound();if (Motel.Number==63) StopSoloSound();if (Motel.Number==62) StopTourSound();if (Motel.Number==60) StopSuiteSound();if (Motel.Number==59) StopFundSound();if (Motel.Number==57) StopEightSound();if (Motel.Number==56) StopBraceSound();if (Motel.Number==55) StopCourtesySound();if (Motel.Number==54) StopBusStopSound();if (Motel.Number==52) StopAdvanceSound();if (Motel.Number==51) StopStudioSound();if (Motel.Number==50) StopWindowSound();if (Motel.Number==49) StopContractSound();if (Motel.Number==48) StopOpenAirSound();if (Motel.Number==45) StopSpareSound();if (Motel.Number==44) {StopLatchSound();StopWallSound();}if (Motel.Number==43) StopWallSound();if (Motel.Number==42) StopLetterSound();if (Motel.Number==41) StopDuetSound();if (Motel.Number==40) StopProofSound();if (Motel.Number==39) StopAppraisalSound();if (Motel.Number==38) StopMarketSound();if (Motel.Number==37) StopWarmSound();if (Motel.Number==36) StopSpotSound();if (Motel.Number==34) StopHomeSound();if (Motel.Number==33) StopCheckoutSound();if (Motel.Number==30) StopDelightsSound();if (Motel.Number==29) StopStepsSound();StopStarletSound();++MotelStops;Motel={};}
    PosadkaWest::Escape WestRun;
    PosadkaWest::Memory WestNote;
    int WestStarts=0,WestEnds=0,WestMotors=0,WestWords=0;
    void LoadWestSound(){++WestStarts;}
    void WestAnswer(int Pick){assert(Pick>0 && Pick<=3);++WestWords;}
    void WestMotor(double Speed,bool){assert(Speed>=0 && Speed<22.);++WestMotors;}
    void StopWestSound(){++WestEnds;}
    bool TickWest(float);
    PosadkaWard::Rescue WardRun;
    bool TickWard(float);
    int WardStarts=0,WardTails=0,RowStops=0;
    bool WardHit=false;
    void WardSound(bool Start,bool Hit)
    {
        if (Start) ++WardStarts;
        else {++WardTails; WardHit=Hit;}
    }
    PosadkaSmoke::Yard AshYard;
    bool TickSmoke(float);
    std::vector<PosadkaSmoke::Cue> YardAudio;
    void SmokeSound(PosadkaSmoke::Cue C){YardAudio.push_back(C);}
    PosadkaBeat::Drive BeatRide;
    PosadkaPlayout::Tail VoiceTail;
    bool WithOutput=false;
    template<class Cue> void QueueTime(const Cue& Part)
    {
        if (WithOutput) VoiceTail.Arm(PlayoutTimes::Length(Part));
    }
    PosadkaChapters::Rehearsal Chapters;
    PosadkaBox::Run BoxRun;
    bool bBoxMenu=false;
    PosadkaSoundcheck::Set CheckSet;
    PosadkaGate::Visit Gate;
    PosadkaDitch::Search Ditch;
    PosadkaFreight::Trip Freight;
    PosadkaVerse::Recording Verse;
    PosadkaDebt::Session Debt;
    PosadkaCafe::Take Cafe;
    PosadkaCafe::Trip CafeRoad;
    PosadkaCafe::Ignition Starter;
    int Cranks=0,Fires=0;
    void StarterSound(PosadkaCafe::Ignition::Event Ev)
    {
        if (Ev==PosadkaCafe::Ignition::Event::Crank) ++Cranks;
        if (Ev==PosadkaCafe::Ignition::Event::Started) ++Fires;
    }
    bool bCafeMenu=false;
    int CafeHandoff=0;
    bool FinishCafe();
    void AdvanceCafe(float Dt,bool bRespond);
    bool bChapterProbe=false,bStudioTrial=false,bBankTrial=false;
    int SignalTrial=0;
    int ApronTrial=0;
    int CinemaTrial=0;
    int Lives=0,Tracks=0;
    // The set is virtual. The shot timing, player roles and book are live.
    bool bChapters=true,bFreeDuo=true,bStory=false,bStoryRehearsal=true,bLeadPending=false;
    int ChapterProbeWait=0,ChapterProbeCuts=0,FirstCut=-1;
    FString Error;
    Seat Guest{true,true},CafeAuthor{};
    Seat* FirstFriend=&Guest;
    Seat* FirstAuthor=&CafeAuthor;
    Seat* FirstEye=nullptr;
    bool FirstRoom=false;
    void RestoreLead(){bLeadPending=false;}
    bool TickChapterProbe();
    int EncoreProbeCuts=0;
    bool TickEncoreProbe();
    int StudioProbeFrame=-1;
    bool TickStudioProbe();
    int LotProbeFrame=-1;
    bool TickLotProbe();
    Seat LotWriter{},LotFriend{true,true};
    bool LotSetReady() const
    {
        return Camera && Stage && Motel.Number==77 && Motel.Lot.Active() &&
            LotWriter.HasRole(false) && LotFriend.HasRole(true);
    }
    int ApronProbeFrame=-1;
    bool TickApronProbe();
    bool ApronSetReady() const {return Camera && Stage && Motel.Number==73 && Motel.Apron.Active();}
    int SuiteProbeFrame=-1;
    bool TickSuiteProbe();
    bool SuiteSetReady() const {return Camera && Stage && Motel.Number==60 && Motel.Suite.Active();}
    int CourtesyProbeFrame=-1;
    bool TickCourtesyProbe();
    bool CourtesySetReady() const {return Camera && Stage && Motel.Number==55 && Motel.Courtesy.Active();}
    int AdvanceProbeFrame=-1;
    bool TickAdvanceProbe();
    bool AdvanceSetReady() const {return Camera && Stage && Motel.Number==52 && Motel.Fund.Active();}
    bool StudioSetReady() const {return Camera && Stage && Motel.Number==51 && Motel.Studio.Active();}
    bool UpdateCafe()
    {
        FirstCut=PosadkaCafe::Camera(Cafe).Cut;
        CafeAuthor.Visible=Cafe.Author();
        Guest.Visible=!Cafe.Author();
        return Camera;
    }
    bool StartCafe()
    {
        ++Lives;
        FirstRoom=true;
        User.View=FirstEye=&Guest;
        Guest.Outfit=PosadkaFirst::Costume(true);
        CafeAuthor.Outfit=PosadkaFirst::Costume(false);
        Car->Ticking=false;
        return Stage && UpdateCafe();
    }
    void StopCafe()
    {
        Cafe={};--Lives;
        FirstRoom=false;
        FirstEye=nullptr;
        User.View=Car;
        Car->Ticking=true;
    }
    void CafeSound() {++Tracks;}
    bool TickCafe(float Dt);
    bool TickDebt(float Dt);
    int Pulls=0,Releases=0;
    void BeginPull() {++Pulls;}
    void StopPull() {++Releases;}
    int GateStarts=0,GateEnds=0,GatePlays=0,Replies=0;
    bool ActorReady=true;
    PosadkaBox::Pose Here{};
    int Spotters=0,TracksPlayed=0,Responses=0;
    PosadkaRiver::Visit River;
    bool TickRiver(float);
    bool TickBeatDrive(float);
    int Phrases=0,Hits=0,Misses=0;
    void BeatSound(bool Reply){if (!Reply) ++Phrases;else if (BeatRide.Hit) ++Hits; else ++Misses;}
    std::vector<PosadkaRiver::Cue> RiverAudio;
    void RiverSound(PosadkaRiver::Cue C){RiverAudio.push_back(C);}
    PosadkaChapters::GarageTake GarageTake;
    bool TickGarageTake(float Dt);
    PosadkaRow::Visit RowScene;
    int RowStarts=0,RowEchoes=0;
    bool TickRow(float);
    void RowSound(bool Reply){if (Reply) ++RowEchoes; else ++RowStarts;}
    void StopRowSound() {++RowStops;}
    bool TickBoxes(float);
    PosadkaBox::Pose BoxPosition() const {return Here;}
    bool ShowSpotter(float) {if (Stage) ++Spotters; return Stage;}
    void CloseSpotter() {Spotters=0;}
    void StopCheck() {bBoxMenu=false; CheckSet={};}
    int Scrapes=0;
    void BoxContact(double Side,double Kmh) {assert(Side>0. && Kmh==7.2); ++Scrapes;}
    void PlayCheck(int I) {if (I<0) ++TracksPlayed; else ++Responses;}
    void TickChapterMap(float Dt);
    void UpdateBusApproach(float Dt,double Distance);
    bool TickGate(float Dt);
    bool StartGate(){++GateStarts;return Stage;}
    bool UpdateGate() const {return Camera;}
    void StopGate(){++GateEnds;Gate.Scene={};}
    void GateSound(){++GatePlays;}
    void GateReply(){++Replies;}
    bool PassKey(){return !Pursuit.Stars && SwapStoppedDriver();}
    bool TickDuo();
    void RecordLead(){}
    bool TickDitch(float Dt);
    bool TickFreight(float Dt);
    const char* ChapterPoint() const;
    int Takes=0,Stops=0,Playback=0;
    bool StartVerse() {++Takes; return Stage;}
    bool UpdateVerse(float) const {return Camera;}
    void StopVerse(bool=true) {++Stops;}
    void PlayVerse() {++Playback;}
    void StopVerseSound() {}
    int Plays=0,Edits=0;
    bool WithRoof=false;
    void PlayIdent(int Cuts) {++Edits; WithRoof=Cuts!=7;}
    void PlayDebt() {assert(Debt.Now==PosadkaDebt::Phase::Listen); ++Plays;}
    void CloseDebt() {Debt={};}
    PosadkaStory::Campaign Story;
    PosadkaStory::Encore Remix;
    struct Points
    {
        FVector2D Here{};
        bool Valid=true;
        const FVector2D* Find(const char* S) const
        {
            assert(std::string_view(S)=="леспром" || std::string_view(S)=="гараж" || std::string_view(S)=="продукты" ||
                   std::string_view(S)=="полиция" || std::string_view(S)=="запчасти" || std::string_view(S)=="площадь" ||
                   std::string_view(S)=="привокзал" || std::string_view(S)=="стадион" || std::string_view(S)=="дк" || std::string_view(S)=="азс");
            return Valid ? &Here:nullptr;
        }
    } StoryPoints;
    Vehicle Auto,*Car=&Auto;
    struct Input
    {
        EKeys Key=EKeys::None,Chord=EKeys::None;
        Vehicle* Pawn=nullptr;
        bool Authority=true;
        bool HasAuthority() const {return Authority;}
        bool WasInputKeyJustPressed(EKeys K) const {return Key==K || (Chord!=EKeys::None && Chord==K);}
        bool HoldingE=false,WestGas=false;
        bool IsInputKeyDown(EKeys K) const {return Key==K || (K==EKeys::E && HoldingE) || (K==EKeys::W && WestGas);}
        void* View=nullptr;
        void* GetViewTarget() const {return View;}
        Vehicle* GetPawn() const {return Pawn;}
    } User,*Driver=&User;
    PosadkaPursuit::Chase Pursuit;
    struct FootPawn
    {
        bool Present=false;
        FVector2D At{};
        operator bool() const {return Present;}
        FootPawn& operator=(bool B){Present=B;return *this;}
        const FootPawn* operator->() const {return this;}
        FVector2D GetActorLocation() const {return At;}
        friend bool IsValid(const FootPawn& W){return W.Present;}
    } Walker;
    bool Steady=true,Stage=true,Camera=true;
    int Variant=PosadkaLineup::Torp,Loads=0,Closed=0;
    std::string ChapterDisk;
    FString ChapterWarning;
    APosadkaMode(){User.Pawn=Car;}
    bool AtRestForKey() const {return Steady && !Remix.Open();}
    bool CanPassKey() const {return AtRestForKey() && !Pursuit.Stars;}
    bool SwapStoppedDriver()
    {
        return AtRestForKey() && Story.Transfer(0.,true,true,[this]()
        {
            return ActorReady && IsValid(Car->Pilot) && Car->Pilot->SetPartner(Story.Partner()==PosadkaStory::Hero::Utyug);
        });
    }
    bool TickLine(float,bool Map=false);
    std::vector<PosadkaLine::Beat> LineCues;
    std::vector<int> LineTaps;
    void LineSignal(int Kind){LineTaps.push_back(Kind);}
    void LineSound(PosadkaLine::Beat Part,int)
    {
        LineCues.clear();
        VoiceTail.Arm(PosadkaLine::Parts(Part)*PosadkaLine::SlotSeconds);
        if (Part!=PosadkaLine::Beat::None) LineCues.push_back(Part);
    }
    void StopLineSound(){VoiceTail={};LineCues.clear();}
    bool TickEscape(float);
    std::vector<PosadkaEscape::Event> Radio58;
    void EscapeSound(PosadkaEscape::Event E){QueueTime(E);Radio58.push_back(E);}
    void StopEscapeSound(){VoiceTail={};Radio58.clear();}
    int Bell=0,Tap=0;
    void ChapterReply(bool WithBell){if (WithBell) ++Bell; else ++Tap;}
    bool StartEncore()
    {
        assert(Remix.Open());
        if (bChapterProbe)
        {
            FirstRoom=true;
            User.View=FirstEye=&Guest;
            Guest.Visible=CafeAuthor.Visible=true;
            Guest.Outfit=PosadkaFirst::Costume(true);
            CafeAuthor.Outfit=PosadkaFirst::Costume(false);
            Car->Ticking=false;
            FirstCut=PosadkaEncore::Camera(Remix.Time).Cut;
        }
        return Stage;
    }
    bool OwnsStage() const {return Camera && (!bChapterProbe || (FirstRoom && FirstEye && User.View==FirstEye));}
    bool UpdateEncore()
    {
        if (bChapterProbe) FirstCut=PosadkaEncore::Camera(Remix.Time).Cut;
        return Camera;
    }
    void StopEncore()
    {
        ++Closed;
        Remix.Close();
        if (bChapterProbe)
        {
            FirstRoom=false;
            if (User.View==FirstEye) User.View=Car;
            FirstEye=nullptr;
            Car->Ticking=true;
        }
    }
    void LoadStoryMaster() {++Loads;}
    void ReadChapterState();
    void BeginChapters()
    {
        ReadChapterState();
        // В игре RestoreLead применяет выбранную при чтении роль к пилоту.
        if ((bStudioTrial || bBankTrial || CinemaTrial || ApronTrial || SignalTrial || PosadkaBeat::Injury(Chapters.Book.Page)) && IsValid(Car) && IsValid(Car->Pilot))
            assert(Car->Pilot->SetPartner(Story.Lead==PosadkaStory::Hero::Utyug));
    }
    void SaveChapters();
    bool ChapterRole() const;
    double ChapterDistance() const;
    bool TickChapters(float Dt);
    void Key(EKeys K,int Hz=60) {User.Key=K;TickChapters(1.f/Hz);User.Key=EKeys::None;}
};
using TCHAR=char;
#define UE_LOG(...)
#define BeginChapters ReadChapterState
#include "LiveChapterMode.inl"
#undef BeginChapters
#undef UE_LOG
using K=EKeys;
using Hero=PosadkaStory::Hero;
namespace
{
void Stage(int Hz,int Which)
{
    APosadkaMode M;
    auto& R=M.Chapters.Book;
    for (int I=0;I<12;++I) assert(R.Record(1,false));
    M.SaveChapters();
    assert(M.ChapterWarning.IsEmpty());
    M.Key(K::I);
    M.Stage=Which!=5;
    M.Key(Which==6 ? K::Two:K::Three);
    assert(M.Loads==1 && M.Remix.Open()==M.Stage);
    if (!M.Stage)
    {
        assert(M.GarageTake.NoStage && M.Chapters.Open && R.Page==12 && !R.Choice[12]);
        APosadkaMode Reopen;
        Reopen.BeginChapters();
        assert(Reopen.Chapters.Book.Page==12 && Reopen.ChapterDisk==M.ChapterDisk);
        M.Key(K::One);
        assert(!M.GarageTake.NoStage && M.Loads==1 && R.First(12));
    }
    if (M.Stage)
    {
        APosadkaMode Reopen;
        Reopen.BeginChapters();
        assert(Reopen.Chapters.Book.Page==12 && !Reopen.Remix.Open());
        if (Which==2) M.Key(K::BackSpace);
        if (Which==3) M.Key(K::F6);
        if (Which==4) M.Camera=false;
        if (Which==7)
        {
            M.Remix.Time=M.Remix.Duration-.5/Hz;
            M.Camera=false;
        }
        for (int I=0;I<18*Hz && M.Remix.Open();++I)
        {
            const bool Sample=Which==0 && I==8*Hz;
            M.Key(Sample ? K::E:K::None,Hz);
        }
    }
    assert(!M.Remix.Open() && M.Closed==1);
    const bool Aborted=Which==3 || Which==4 || Which==7;
    assert(R.Page==(Aborted ? 12:13) && M.Chapters.Open!=Aborted);
    assert(R.Choice[12]==(Aborted ? 0:Which==0 ? 3:Which==6 ? 2:1));
    APosadkaMode Loaded;
    Loaded.BeginChapters();
    assert(Loaded.Chapters.Book.Encode()==R.Encode());
    if (!Aborted)
    {
        auto& L=Loaded.Chapters.Book;
        while (L.Page<68) assert(L.Record(1,false));
        assert(L.OptionsNow().Count()==(Which==0 ? 3:2));
        Loaded.Key(K::I);
        Loaded.Key(K::Three);
        assert(Loaded.Bell==(Which==0 ? 1:0));
        if (Which!=0) Loaded.Key(K::One);
        assert(L.Page==69 && Loaded.Tap==(Which==0 ? 0:1));
        Loaded.Key(K::BackSpace);
        assert(L.Page==68 && Loaded.Bell+Loaded.Tap==1);
    }
}
void CafeTake(int Hz,int Pick,bool Hit,bool Paid,bool Kasper)
{
    using PosadkaCafe::Stop;
    APosadkaMode M;
    M.BeginChapters();
    M.Key(K::E);
    assert(!M.bCafeMenu);
    M.Story.Lead=Hero::Utyug;
    M.Car->At.X=4501;
    M.Key(K::E);
    assert(!M.bCafeMenu);
    M.Car->At.X=4500;
    M.Key(K::E);
    assert(M.bCafeMenu);
    M.Key(K::BackSpace);
    assert(!M.bCafeMenu);
    M.Key(K::E);
    M.Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
    auto& R=M.Chapters.Book;
    assert(M.Cafe.Open && M.Cafe.Pick==Pick && !M.Cafe.Return && M.Lives==1);
    M.Key(K::F6);
    assert(!M.Cafe.Open && !M.Lives && !R.Page);
    M.Key(K::E);
    M.Key(Pick==1 ? K::One:Pick==2 ? K::Two:K::Three);
    auto Play=[&]()
    {
        for (int I=0;I<3*Hz;++I) M.Key(I==Hz*5/2 ? K::E:K::None,Hz);
        assert(M.Cafe.Hit);
        M.Key(K::R,Hz);
        assert(!M.Cafe.Hit && M.Cafe.T<.04);
        int Frames=1;
        while (M.Cafe.Open && Frames<11*Hz)
        {
            M.Key((Frames==Hz || (Hit && Frames==Hz*5/2)) ? K::E:K::None,Hz);
            ++Frames;
            if (Frames==7*Hz)
            {
                APosadkaMode Again;
                Again.BeginChapters();
                assert(Again.Chapters.Book.Encode()==R.Encode() && !Again.CafeRoad.Active());
            }
        }
        assert(!M.Lives && Frames==10*Hz);
    };
    Play();
    assert(R.Page==1 && R.Choice[0]==(Hit ? Pick:2));
    while (R.Page<9)
    {
        M.Story.Lead=PosadkaChapters::Cards[R.Page].Role=='U' ? Hero::Utyug:Hero::Tsarev;
        if (!M.Chapters.Open) M.Key(K::I);
        const auto I=R.Page;
        M.Key(R.OptionsNow().Count()==1 ? K::Enter:((I==6 && !Paid) || (I==2 && !Kasper)) ? K::Two:K::One);
        assert(R.Page==I+1);
    }
    M.Key(K::I);
    assert(!M.Chapters.Open);
    M.Story.Lead=Hero::Utyug;
    M.Key(K::E);
    assert(M.Cafe.Open && M.Cafe.Return && M.Cafe.Paid==Paid && M.Cafe.Help==Kasper);
    M.Key(K::BackSpace);
    assert(!M.Cafe.Open && R.Page==9 && !M.CafeRoad.Active());
    M.Key(K::E);
    Play();
    assert(R.Page==9 && M.CafeRoad.Next==(Paid || (Hit && Kasper) ? Stop::Lot:Stop::Advance));
    M.Car->At.X=3500;
    int Arrivals=0;
    while (M.CafeRoad.Active())
    {
        const auto Here=M.CafeRoad.Next;
        assert(++Arrivals<=3);
        APosadkaMode Saved;
        Saved.BeginChapters();
        assert(Saved.CafeRoad.Next==Here && Saved.Chapters.Book.Encode()==R.Encode());
        assert(std::string_view(PosadkaCafe::Target(R,M.CafeRoad))==
            (Here==Stop::Lot ? "полиция":Here==Stop::Advance ? "запчасти":"площадь"));
        M.Key(K::I);
        assert(!M.Chapters.Open);
        M.Story.Lead=Here==Stop::Lot ? Hero::Tsarev:Hero::Utyug;
        M.Key(K::E);
        assert(M.CafeRoad.Next==Here);
        M.Story.Lead=Here==Stop::Lot ? Hero::Utyug:Hero::Tsarev;
        M.Steady=false;
        M.Key(K::E);
        M.Steady=true;
        M.Pursuit.Stars=1;
        M.Key(K::E);
        M.Pursuit.Stars=0;
        M.StoryPoints.Valid=false;
        M.Key(K::E);
        M.StoryPoints.Valid=true;
        M.Car->At.X=3501;
        M.Key(K::E);
        assert(M.CafeRoad.Next==Here && R.Page==9);
        M.Car->At.X=3500;
        M.Key(K::E);
        if (Here==Stop::Lot)
        {
            assert(M.Starter.Active() && M.Cranks==1);
            M.Key(K::None,Hz); // слишком рано
            assert(M.Starter.Missed && !M.Starter.Active() && !M.Fires);
            for (int I=0;I<=2*Hz;++I) M.Key(K::E,Hz);
            assert(!M.Fires);
            M.Key(K::M,Hz);
            assert(!M.Starter.Active() && M.CafeRoad.Next==Stop::Lot);
            for (int I=0;I<=int(1.2*Hz);++I) M.Key(K::E,Hz);
            assert(M.Starter.Window() && M.Starter.Paid==Paid);
            M.Key(K::None,Hz);
            assert(M.Fires==1);
        }
        assert(M.CafeRoad.Next!=Here && M.ChapterWarning.IsEmpty());
    }
    assert(R.Page==10 && !M.Chapters.Open && Arrivals==(Paid || (Hit && Kasper) ? 2:3));
    APosadkaMode End;
    End.BeginChapters();
    assert(!End.CafeRoad.Active() && End.Chapters.Book.Encode()==R.Encode());
    M.Key(K::I);
    assert(M.Chapters.Open);
    M.Key(K::BackSpace);
    M.Key(K::I);
    assert(R.Page==9 && !M.CafeRoad.Active());
    M.Story.Lead=Hero::Utyug;
    M.Key(K::E);
    // Закрытие камеры ровно перед записью маршрута не выдаёт машину.
    M.Cafe.T=PosadkaCafe::Take::Duration-.5/Hz;
    M.Camera=false;
    M.Key(K::None,Hz);
    assert(!M.Cafe.Open && !M.Lives && R.Page==9 && !M.CafeRoad.Active());
    M.Camera=true;
    M.Key(K::E);
    M.Cafe.T=PosadkaCafe::Take::Duration-.5/Hz;
    M.Key(K::None,Hz);
    assert(M.CafeRoad.Active());
    M.Key(K::BackSpace,Hz);
    APosadkaMode Cancelled;
    Cancelled.BeginChapters();
    assert(!Cancelled.CafeRoad.Active() && Cancelled.Chapters.Book.Encode()==R.Encode());
    M.Stage=false;
    M.Key(K::E);
    assert(!M.Lives && !M.Cafe.Open && M.Chapters.Open && R.Page==9);
    M.Key(K::Enter);
    assert(R.Page==10);
}

// Живые развилки во дворах БПАН и у вокзала, включая загрузку между ними.
void EarlyJobs(int Hz,int Intro,int First,int Second)
{
    using PosadkaDebt::Phase;
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    assert(B.Record(Intro,true));
    M.SaveChapters();
    for (int Page:{1,2})
    {
        const int Pick=Page==1 ? First:Second;
        auto& D=M.Debt;
        assert(B.Page==Page && !M.Chapters.Open);
        M.Story.Lead=Hero::Utyug;
        M.Key(K::E);
        assert(!D.Active());
        M.Story.Lead=Hero::Tsarev;
        M.Car->At.X=4501;
        M.Key(K::E);
        assert(!D.Active());
        M.Car->At.X=4500;
        for (auto Interrupt:{K::Tab,K::M,K::F,K::PageDown,K::G,K::F6,K::I,K::None})
        {
            M.Key(K::E);
            assert(D.Now==Phase::Offer);
            M.Key(K::Three);
            M.Steady=Interrupt!=K::None;
            M.Key(Interrupt);
            M.Steady=true;
            assert(B.Page==Page && !D.Active());
            if (M.Chapters.Open) M.Key(K::I);
        }
        M.Key(K::E);
        M.Key(K::Three);
        assert(D.Now==Phase::Listen && D.Kiosk==(Page==2));
        M.Key(K::BackSpace);
        assert(D.Now==Phase::Offer);
        M.Key(K::BackSpace);
        assert(!D.Active());
        M.Key(K::E);
        if (Pick!=3) M.Key(Pick==1 ? K::One:K::Two);
        else
        {
            const auto Run=[&](int Mask)
            {
                assert(D.Now==Phase::Listen);
                for (int I=0;I<6*Hz;++I)
                {
                    const int At=D.Window();
                    M.Key(At>=0 && (Mask&(1<<At)) ? K::E:K::None,Hz);
                }
                assert(D.Now!=Phase::Listen && D.Marks==Mask && B.Page==Page);
                APosadkaMode Resume;
                Resume.BeginChapters();
                assert(!Resume.Debt.Active() && Resume.Chapters.Book.Encode()==B.Encode());
            };
            M.Key(K::Three);
            Run(0);
            assert(D.Now==Phase::Miss);
            M.Key(K::R);
            if (Page==2)
            {
                Run(1);
                assert(D.Now==Phase::Check && D.Original==(First==3));
                assert(D.Match(1)!=D.Match(2) && !D.Match(3));
                assert(D.Receipt(D.Match(1) ? 1:2)==(First==3 ? 29:32)+(Intro==1 ? -1:Intro==3 ? 2:1));
                M.Key(D.Match(1) ? K::Two:K::One);
                assert(D.Now==Phase::Miss);
                M.Key(K::E);
                assert(B.Page==2);
                M.Key(K::R);
                Run(1);
                assert(D.Now==Phase::Check && !D.Answer);
                M.Key(D.Match(1) ? K::One:K::Two);
            }
            else
            {
                Run(5);
                if (Intro!=3)
                {
                    assert(D.Now==Phase::Miss);
                    M.Key(K::R);
                    Run(7);
                }
                assert(D.UsedKnocks()==(Intro==3));
            }
            assert(D.Now==Phase::Ready && B.Page==Page);
            M.Key(K::E);
        }
        assert(!D.Active() && B.Page==Page+1 && B.Choice[Page]==Pick);
        assert(!M.Chapters.Open);
        APosadkaMode Next;
        Next.BeginChapters();
        assert(Next.Chapters.Book.Encode()==B.Encode());
    }
    assert(M.Edits==(First==3) && M.WithRoof==(Intro==3 && First==3));
    while (B.Page<9) assert(B.Record(B.Page==6 ? 2:1,true));
    PosadkaCafe::Trip Trip;
    Trip.Start(B,true);
    assert(Trip.Next==(Second==2 ? PosadkaCafe::Stop::Advance:PosadkaCafe::Stop::Lot));
    assert(B.Record(1,false));
    assert((std::string_view(B.Recall()).find("эвакуатор")!=std::string_view::npos)==(First!=2));
    while (B.Page<37) assert(B.Record(1,true));
    assert(B.OptionsNow().Count()==(Second==2 ? 2:3));
}

// Общая проверка конфликтов при работе у банка, в отеле и на сцене.
// TickChapters должен забрать обе клавиши до TickDuo и общего сброса по R.
void BankChord(APosadkaMode& M,int Hz,const auto& V,const auto& Order,K A,K B)
{
    const auto Disk=M.ChapterDisk;
    const auto Saved=Order;
    const auto Lead=M.Story.Lead;
    const auto Pilot=M.Auto.DriverSeat.Partner;
    const auto Page=M.Chapters.Book.Page;
    const auto Phase=V.Now;
    const double Clock=V.Clock;
    M.User.Key=A;M.User.Chord=B;
    assert(M.TickChapters(1.f/Hz));
    M.User.Key=M.User.Chord=K::None;
    assert(M.Story.Lead==Lead && Pilot==M.Auto.DriverSeat.Partner && !M.Chapters.Open);
    assert(M.Chapters.Book.Page==Page && V.Now==Phase && Order==Saved && Disk==M.ChapterDisk);
    if (V.Active()) assert(std::abs(V.Clock-Clock-1./Hz)<1.e-6);
}

void BankChords(APosadkaMode& M,int Hz,const auto& V,const auto& Order)
{
    constexpr K Keys[]={K::E,K::Tab,K::R,K::BackSpace,K::Enter,K::One,K::Two,K::Three};
    for (K A:Keys) for (K B:Keys) if (A<B) BankChord(M,Hz,V,Order,A,B);
}

#include "FreightMode.inl"
#include "DitchMode.inl"
#include "GateMode.inl"
#include "BoxMode.inl"
#include "RowMode.inl"
#include "RiverMode.inl"
#include "BeatMode.inl"
#include "SmokeMode.inl"
#include "WardMode.inl"
#include "WestMode.inl"
#include "StarletMode.inl"
#include "BulletinMode.inl"
#include "ShiftMode.inl"
#include "BillMode.inl"
#include "DawnMode.inl"
#include "StepsMode.inl"
#include "DelightsMode.inl"
#include "FairMode.inl"
#include "FamiliarMode.inl"
#include "CheckoutMode.inl"
#include "HomeMode.inl"
#include "DeliveryMode.inl"
#include "WarmReview.h"
#include "DuetReview.h"
#include "ProofReview.h"
#include "AppraisalReview.h"
#include "MarketReview.h"
#include "SpotMode.inl"
#include "WarmMode.inl"
#include "DuetMode.inl"
#include "SidingMode.inl"
#include "ConvoyMode.inl"
#include "SpareMode.inl"
#include "OpenAirMode.inl"
#include "AdvanceMode.inl"
#include "FundMode.inl"
#include "CylinderMode.inl"
#include "TourMode.inl"
#include "CinemaMode.inl"
#include "HeirMode.inl"
#include "MeetMode.inl"
#include "LeftMode.inl"
#include "AirliftMode.inl"
#include "MidnightMode.inl"
#include "RelayMode.inl"
#include "CargoMode.inl"
#include "BackwaterMode.inl"
#include "PierMode.inl"
#include "SpoolReview.h"
#include "SpoolMode.inl"
#include "SpoolReply.inl"
#include "OfferPlayback.inl"
#include "HaltReview.h"
#include "HaltMode.inl"
#include "DeskReview.h"
#include "PardonReview.h"
#include "LandingReview.h"
#include "RotorReview.h"
#include "RoofReview.h"
#include "GraceReview.h"
#include "PriceReview.h"
#include "WharfReview.h"
#include "GiftReview.h"
#include "ReelReview.h"
#include "DeskMode.inl"
#include "FinaleInput.inl"
#include "BendMode.inl"
#include "ClashMode.inl"
#include "TermsMode.inl"
#include "SummitMode.inl"
#include "PardonMode.inl"
#include "LandingMode.inl"
#include "RotorMode.inl"
#include "RoccoMode.inl"
#include "RoofMode.inl"
#include "GraceMode.inl"
#include "PriceMode.inl"
#include "WharfMode.inl"
#include "GiftMode.inl"
#include "ReelMode.inl"
#include "LineMode.inl"
#include "LineReplay.inl"
#include "LotMode.inl"
#include "SilenceMode.inl"
#include "ApronMode.inl"
#include "LifebuoyMode.inl"
#include "PlayoutMode.inl"
#include "VoiceTrip.inl"
#include "ScoreMode.inl"
#include "SoloMode.inl"
#include "SuiteMode.inl"
#include "EightMode.inl"
#include "EscapeMode.inl"
#include "BraceMode.inl"
#include "CourtesyMode.inl"
#include "BusStopMode.inl"
#include "BankYardMode.inl"
#include "StudioMode.inl"
#include "WindowMode.inl"
#include "ContractMode.inl"
#include "LatchMode.inl"
#include "WallMode.inl"
#include "LetterMode.inl"
#include "ProofMode.inl"
#include "AppraisalMode.inl"
#include "MarketMode.inl"

void CorruptTrip()
{
    PosadkaChapters::Reading Book;
    PosadkaCafe::Trip Drive;
    for (auto File:{"K1/1/P35C1/111111111.", "K1/0/P35C1/111111111.", "K1/3/P35C1/11111111.",
                    "K1/2/P35C1/1111111111.", "K1/3/P35C1/911111111.", "K1/", "K1/9/"})
        assert(!Drive.Load(File,Book) && !Book.Page && !Drive.Active());
    assert(Drive.Load("K1/3/P35C1/111111111.",Book) && Drive.Active());
    assert(Drive.Load("P35C1/111111111.",Book) && !Drive.Active());
}

void Disk()
{
    APosadkaMode M;
    M.BeginChapters();
    M.Key(K::I);
    M.Key(K::Three);
    assert(!M.ChapterRole() && !M.Chapters.Book.Page); // Царёв за рулём
    M.Story.Lead=Hero::Utyug;
    M.Car->At.X=4501;
    M.Key(K::Three);
    assert(!M.Chapters.Book.Page);
    M.Car->At.X=4500;
    M.Key(K::Three);
    assert(M.Chapters.Book.Extra(0) && !M.ChapterRole() && M.Tap==1);
    M.Story.Lead=Hero::Tsarev;
    M.StoryPoints.Valid=false;
    M.Key(K::Three);
    assert(M.Chapters.Book.Page==1);
    M.Key(K::Tab);
    assert(M.Chapters.Open);
    M.Key(K::M);
    assert(!M.Chapters.Open);
    M.Key(K::I);
    M.Pursuit.Stars=1;
    M.Key(K::One);
    assert(!M.Chapters.Open && M.Chapters.Book.Page==1);
    M.Pursuit.Stars=0;
    APosadkaMode Other;
    Other.BeginChapters();
    assert(Other.Chapters.Book.Extra(0));
    M.Key(K::I); M.Key(K::One);
    Other.Key(K::I); Other.Key(K::Two);
    assert(!Other.ChapterWarning.IsEmpty());
    APosadkaMode Winner;
    Winner.BeginChapters();
    assert(Winner.Chapters.Book.First(1));
    IFileManager::Get().FailMove=true;
    Winner.Key(K::I); Winner.Key(K::One);
    assert(!Winner.ChapterWarning.IsEmpty());
    IFileManager::Get().FailMove=false;
    APosadkaMode Backup;
    Backup.BeginChapters();
    assert(Backup.Chapters.Book.Page==2);
    const auto Path=ChapterFile();
    for (const auto& Bad:std::vector<std::string>{"",std::string("P35C1/1.\0xx",11),"P35C1/4.",std::string(129,'9')})
    {
        std::ofstream(Path.c_str(),std::ios::binary)<<Bad;
        APosadkaMode Recovery;
        Recovery.BeginChapters();
        assert(!Recovery.ChapterWarning.IsEmpty());
        Recovery.SaveChapters();
        std::ifstream File(Path.c_str(),std::ios::binary);
        assert((std::string{std::istreambuf_iterator<char>(File),{}}==Bad));
    }
}
}
#include "ChapterStart.inl"
#include "BusRoute.inl"
#include "ClinicJourney.inl"
#include "MotelJourney.inl"
#include "DawnJourney.inl"
#include "HomeRoute.inl"
#include "LetterTrip.inl"
#include "StudioTrip.inl"
#include "AdvanceTrip.inl"
#include "BankTrip.inl"
#include "HotelTrip.inl"
#include "CinemaTrip.inl"
#include "AirfieldTrip.inl"
#include "SignalTrip.inl"
#include "WharfTrip.inl"
#include "SignalTrial.inl"
#include "AirfieldInput.inl"
#include "CinemaTrial.inl"
#include "ApronTrial.inl"
#include "OpenAirTrip.inl"
#include "LatchTrip.inl"
#include "WarmTrip.inl"
#include "SpotTrip.inl"
#include "FirstShift.inl"
#include "TwoMics.inl"
#include "ChapterWrite.inl"
int main(int argc,char** argv)
{
    if (argc==3 && std::string_view(argv[2])=="--chapter-write") {CheckChapterWrite(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--advance-trip") {CheckFirstShift(argv[1],55);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--bank-trip") {CheckFirstShift(argv[1],60);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--hotel-trip") {CheckFirstShift(argv[1],64);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--airfield-input") {CheckAirfieldReader();return 0;}
    if (argc==3 && std::string_view(argv[2])=="--wharf-trip") {CheckFirstShift(argv[1],85);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--signal-trip") {CheckFirstShift(argv[1],81);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--silence-trip") {CheckFirstShift(argv[1],77);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--airfield-trip") {CheckFirstShift(argv[1],74);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--cinema-trip") {CheckFirstShift(argv[1],69);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--studio-trip") {CheckFirstShift(argv[1],52);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--openair-trip") {CheckFirstShift(argv[1],49);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--latch-trip") {CheckFirstShift(argv[1],46);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--letter-trip") {CheckFirstShift(argv[1],43);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--warm-trip") {CheckFirstShift(argv[1],40);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--spot-trip") {CheckFirstShift(argv[1],37);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--home-route") {CheckFirstShift(argv[1],34);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--dawn-journey") {CheckFirstShift(argv[1],31);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--motel-journey") {CheckFirstShift(argv[1],28);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--clinic-journey") {CheckFirstShift(argv[1],23);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--bus-route") {CheckFirstShift(argv[1],19);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--two-mics") {CheckTwoMics(argv[1]);CheckFirstShift(argv[1],15);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--first-shift") {CheckFirstShift(argv[1],10);CheckShiftMap(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--chapter-start") {CheckChapterStart(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--voice-trip") {VoiceTrip(argv[1]);VoiceTrip(argv[1],true);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--warm") {WarmRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--proof") {ProofRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--convoy") {ConvoyRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--siding") {SidingRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--escape") {EscapeRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--eight") {EightRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--brace") {BraceRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--courtesy") {CourtesyRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--busstop") {BusStopRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--bankyard") {BankYardRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--cylinder") {CylinderRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--meet") {MeetRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--left") {LeftRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--midnight") {MidnightRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--relay") {RelayRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--cargo") {CargoRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--lifebuoy") {LifebuoyRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--pier") {PierRuns(argv[1]);return 0;}
    if (argc==4 && std::string_view(argv[2])=="--line-replay") {LineReplay(argv[1],argv[3]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--line") {LineRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--summit") {SummitRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--terms") {TermsRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--clash") {ClashRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--bend") {BendRuns(argv[1]);BendTrace(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--finale") {FinaleInputRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--desk") {DeskRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--pardon") {PardonRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--landing") {LandingRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--rotor") {RotorRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--rocco") {RoccoRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--roof") {RoofRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--grace") {GraceRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--price") {PriceRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--wharf") {WharfRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--gift") {GiftRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--reel") {ReelRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--halt") {HaltRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--offer") {OfferChoices(argv[1]);OfferPlaybackRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--spool") {SpoolRuns(argv[1]);SpoolReplyRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--lot") {LotRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--silence") {SilenceRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--backwater") {BackwaterRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--apron") {ApronRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--airlift") {AirliftRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--score") {ScoreRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--heir") {HeirRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--signal-trial") {CheckSignalTrial(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--apron-trial") {CheckApronTrial(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--cinema-trial") {CheckCinemaTrial(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--cinema") {CinemaRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--solo") {SoloRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--tour") {TourRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--suite") {SuiteRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--fund") {FundRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--advance") {AdvanceRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--studio") {StudioRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--window") {WindowRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--contract") {ContractRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--openair") {OpenAirRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--spare") {SpareRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--latch") {LatchRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--wall") {WallRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--letter") {LetterRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--duet") {DuetRuns(argv[1]);return 0;}
    if (argc==3 && std::string_view(argv[2])=="--chapter-probe") {CheckChapterStart(argv[1]);return 0;}
    assert(argc==2);
    const fs::path Root(argv[1]);
    FPaths::Root=(Root/"disk").string();
    Disk();
    CheckChapterWrite(Root);
    CheckChapterStart(Root);
    CheckFirstShift(Root,10);
    CheckTwoMics(Root);
    CheckFirstShift(Root,15);
    CheckFirstShift(Root,19);
    CheckFirstShift(Root,23);
    CheckFirstShift(Root,28);
    CheckFirstShift(Root,31);
    CheckFirstShift(Root,34);
    CheckFirstShift(Root,37);
    CheckFirstShift(Root,40);
    CheckFirstShift(Root,43);
    CheckFirstShift(Root,46);
    CheckFirstShift(Root,49);
    CheckFirstShift(Root,52);
    CheckFirstShift(Root,55);
    CheckFirstShift(Root,60);
    CheckFirstShift(Root,64);
    CheckFirstShift(Root,69);
    CheckFirstShift(Root,85);
    CheckAirfieldReader();
    CheckShiftMap(Root);
    CorruptTrip();
    VoiceTrip(Root);
    VoiceTrip(Root,true);
    CheckFreight(Root);
    CheckDitch(Root);
    CheckGate(Root);
    CheckBoxes(Root);
    CheckRow(Root);
    CheckRiver(Root);
    RiverFrames(Root);
    BeatDriveRuns(Root);
    BeatRoad(Root);
    SmokeRuns(Root);
    WardRuns(Root);
    WestRuns(Root);
    StarletRuns(Root);
    BulletinRuns(Root);
    ShiftRuns(Root);
    BillRuns(Root);
    DawnRuns(Root);
    StepsRuns(Root);
    DelightsRuns(Root);
    FairRuns(Root);
    FamiliarRuns(Root);
    CheckoutRuns(Root);
    HomeRuns(Root);
    DeliveryRuns(Root);
    SpotRuns(Root);
    WarmRuns(Root);
    AppraisalRuns(Root);
    ProofRuns(Root);
    DuetRuns(Root);
    SidingRuns(Root);
    ConvoyRuns(Root);
    SpareRuns(Root);
    OpenAirRuns(Root);
    AdvanceRuns(Root);
    FundRuns(Root);
    CylinderRuns(Root);
    TourRuns(Root);
    CheckCinemaTrial(Root);
    CheckApronTrial(Root);
    CheckSignalTrial(Root);
    CinemaRuns(Root);
    HeirRuns(Root);
    MeetRuns(Root);
    LeftRuns(Root);
    AirliftRuns(Root);
    MidnightRuns(Root);
    RelayRuns(Root);
    CargoRuns(Root);
    BackwaterRuns(Root);
    PierRuns(Root);
    SpoolRuns(Root);
    SpoolReplyRuns(Root);
    OfferPlaybackRuns(Root);
    LineRuns(Root);
    DeskRuns(Root);
    FinaleInputRuns(Root);
    BendRuns(Root);
    ClashRuns(Root);
    TermsRuns(Root);
    SummitRuns(Root);
    PardonRuns(Root);
    LandingRuns(Root);
    RotorRuns(Root);
    RoccoRuns(Root);
    RoofRuns(Root);
    GraceRuns(Root);
    PriceRuns(Root);
    WharfRuns(Root);
    GiftRuns(Root);
    ReelRuns(Root);
    HaltRuns(Root);
    LotRuns(Root);
    SilenceRuns(Root);
    ApronRuns(Root);
    LifebuoyRuns(Root);
    PlayoutRuns(Root);
    ScoreRuns(Root);
    SoloRuns(Root);
    SuiteRuns(Root);
    EightRuns(Root);
    EscapeRuns(Root);
    BraceRuns(Root);
    CourtesyRuns(Root);
    BusStopRuns(Root);
    BankYardRuns(Root);
    StudioRuns(Root);
    WindowRuns(Root);
    ContractRuns(Root);
    LatchRuns(Root);
    WallRuns(Root);
    LetterRuns(Root);
    MarketRuns(Root);
    int Jobs=0;
    for (int Hz:{30,60,120}) for (int Intro:{1,2,3})
        for (int First:{1,2,3}) for (int Second:{1,2,3})
        {
            FPaths::Root=(Root/("jobs-"+std::to_string(++Jobs))).string();
            EarlyJobs(Hz,Intro,First,Second);
        }
    std::printf("Debt: %d pairs, interruptions, receipt, backup, garage and Kasper effects OK\n",Jobs);
    int Count=0;
    for (int Hz:{30,60,120}) for (int Pick:{1,2,3})
        for (bool Hit:{false,true}) for (bool Paid:{false,true}) for (bool Kasper:{false,true})
        {
            FPaths::Root=(Root/("window-"+std::to_string(++Count))).string();
            CafeTake(Hz,Pick,Hit,Paid,Kasper);
        }
    std::printf("Cafe: %d paired visits, route saves, wrong drivers, boundaries, retries and fallback OK\n",Count);
    for (int Hz:{30,60,120}) for (int Which=0;Which<8;++Which)
    {
        FPaths::Root=(Root/(std::to_string(Hz)+"-"+std::to_string(Which))).string();
        Stage(Hz,Which);
    }
    std::puts("ChapterMode mock OK: driver, map, 45 m, journal conflict, 4 corrupt files, move failure, 24 takes and returns to #68");
}
