// Жизненный цикл звука в настоящих методах главы. AudioComponent и очередь заменены.
#include "PosadkaCafe.h"
#include "PosadkaPlayout.h"
#include "PosadkaDebt.h"
#include "PosadkaCafeFoley.h"
#include "PosadkaCafeStart.h"
#include "PosadkaDebtSound.h"
#include "PosadkaVerse.h"
#include "PosadkaVerseSound.h"
#include "PosadkaDitchSound.h"
#include "PosadkaGate.h"
#include "PosadkaSoundcheck.h"
#include "PosadkaRow.h"
#include "PosadkaRowSound.h"
#include "PosadkaRiverSound.h"
#include "PosadkaBeatDrive.h"
#include "PosadkaBeatSound.h"
#include "PosadkaSmokeSound.h"
#include "PosadkaWardSound.h"
#include "PosadkaWestSound.h"
#include "PosadkaStarletSound.h"
#include "PosadkaBulletinSound.h"
#include "PosadkaShiftSound.h"
#include "PosadkaBillSound.h"
#include "PosadkaDawnSound.h"
#include "PosadkaStepsSound.h"
#include "PosadkaDelightsSound.h"
#include "PosadkaFairSound.h"
#include "PosadkaFair.h"
#include "PosadkaFamiliarMix.h"
#include "PosadkaCheckoutSound.h"
#include "PosadkaHomeSound.h"
#include "PosadkaHomeRun.h"
#include "PosadkaDeliverySound.h"
#include "PosadkaSpotSound.h"
#include "PosadkaSoundcheckSound.h"
#include "ConvoyDub.h"
#include "PosadkaConvoy.h"
#include "PosadkaChapterSpeech.h"
#include "PosadkaSidingSound.h"
#include "PosadkaStory.h"
#include "PosadkaCylinderLines.h"
#include "PosadkaEscapeLines.h"
#include "PosadkaTourLines.h"
#include "PosadkaSoloLines.h"
#include "PosadkaCinemaLines.h"
#include "PosadkaBackwaterLines.h"
#include "PosadkaLotLines.h"
#include "PosadkaLineLines.h"
#include "PosadkaPriceLines.h"
#include "PosadkaGraceLines.h"
#include "PosadkaRoofLines.h"
#include "PosadkaRoccoLines.h"
#include "PosadkaBendSound.h"
#include "PosadkaClashSound.h"
#include "PosadkaSummitLines.h"
#include "PosadkaTermsLines.h"
#include "PosadkaDeskLines.h"
#include "PosadkaPardonLines.h"
#include "PosadkaLandingLines.h"
#include "PosadkaRotorLines.h"
#include "PosadkaWharfLines.h"
#include "PosadkaGiftLines.h"
#include "PosadkaReelLines.h"
#include "PosadkaHaltLines.h"
#include "PosadkaSpoolLines.h"
#include "PosadkaSilenceLines.h"
#include "PosadkaPierLines.h"
#include "PosadkaApronLines.h"
#include "PosadkaCargoLines.h"
#include "PosadkaRelayLines.h"
#include "PosadkaMidnightLines.h"
#include "PosadkaAirliftLines.h"
#include "PosadkaLeftLines.h"
#include "PosadkaMeetLines.h"
#include "PosadkaScoreLines.h"
#include "PosadkaHeirLines.h"
#include "PosadkaSuiteLines.h"
#include "PosadkaFundLines.h"
#include "PosadkaFundHorn.h"
#include "PosadkaBankYardLines.h"
#include "PosadkaEightLines.h"
#include "PosadkaBraceLines.h"
#include "PosadkaCourtesyLines.h"
#include "PosadkaBusStopLines.h"
#include "PosadkaAdvanceLines.h"
#include "PosadkaStudioLines.h"
#include "PosadkaWindowLines.h"
#include "PosadkaContractLines.h"
#include "PosadkaOpenAirLines.h"
#include "PosadkaSpareSound.h"
#include "PosadkaLatchSound.h"
#include "PosadkaWallSound.h"
#include "PosadkaLetterRun.h"
#include "PosadkaLetterSound.h"
#include "PosadkaDuetRun.h"
#include "PosadkaDuetSound.h"
#include "PosadkaProofSound.h"
#include "PosadkaAppraisalSound.h"
#include "PosadkaMarketSound.h"
#include "PosadkaWarmLines.h"
#include <deque>
#include <fstream>
#include <limits>
#include "PosadkaBoxRide.h"
#include "PosadkaGateSound.h"
#include <cassert>
#include <cstdio>
#include <cstring>

using int16=int16_t;
using int32=int32_t;
using uint8=uint8_t;
constexpr int NM_DedicatedServer=1;
constexpr float INDEFINITELY_LOOPING_DURATION=10000.f;
struct FVector
{
    double X=0.,Y=0.,Z=0.;
};
enum class EAttenuationShape { Invalid,Sphere };
struct USoundWaveProcedural
{
    int NumChannels=0;
    float Duration=0;
    std::vector<int16> Queued;
    int32 Read=0;
    void SetSampleRate(int Hz,bool) {assert(Hz==48000);}
    int32 GetAvailableAudioByteCount() const {return 2*(int32(Queued.size())-Read);}
    void QueueAudio(const uint8* Bytes,int32 Count)
    {
        assert(Count>0 && (NumChannels==1 || NumChannels==2) && Count%(2*NumChannels)==0);
        assert(Duration==INDEFINITELY_LOOPING_DURATION);
        const auto Begin=Queued.size();
        Queued.resize(Begin+Count/2);
        std::memcpy(Queued.data()+Begin,Bytes,Count);
    }
} Stream;

struct UAudioComponent
{
    bool bAutoActivate=true,bAutoDestroy=true,bAllowSpatialization=false,bIsUISound=true;
    bool bOverrideAttenuation=false,Destroyed=false,Registered=false;
    USoundWaveProcedural* Wave=nullptr;
    FVector Location;
    struct Settings
    {
        bool bAttenuate=false,bSpatialize=false;
        EAttenuationShape AttenuationShape=EAttenuationShape::Invalid;
        FVector AttenuationShapeExtents;
        float FalloffDistance=0;
    } AttenuationOverrides;
    float Gain=1.f;
    void SetVolumeMultiplier(float G){Gain=G;}
    void Stop() {Playing=false;}
    void RegisterComponent() {assert(!bAutoActivate);Registered=true;}
    void SetWorldLocation(FVector P) {assert(Registered && !Destroyed);Location=P;}
    void DestroyComponent() {assert(!Playing && !Destroyed);Destroyed=true;}
    void SetSound(USoundWaveProcedural* S) {Wave=S;}
    bool Playing=false;
    bool IsPlaying() const {return Playing;}
    int Starts=0,Stops=0,Fades=0;
    float Duration=0.;
    void Play() {++Starts;Playing=true;}
    void StopDelayed(float Seconds) {Duration=Seconds; ++Stops;}
    void FadeOut(float Seconds,float Final) {assert(Seconds>0 && Seconds<.02f && Final==0); ++Fades;}
} Device;

template<typename T> bool IsValid(T* P){return P!=nullptr;}
bool IsValid(UAudioComponent* P){return P && !P->Destroyed;}
struct APosadkaMode;
template<typename T> struct TWeakObjectPtr
{
    T* P=nullptr;
    bool IsValid() const {return ::IsValid(P);}
    void operator=(T* Value) {P=Value;}
    T* operator->() {assert(IsValid());return P;}
};
template<typename T> T* NewObject(APosadkaMode*)
{
    static std::deque<T> Pool;
    return &Pool.emplace_back();
}
struct UGameplayStatics
{
    static inline bool Muted=false,Paused=false;
    // В №57 счёт и ответ игроку звучат одновременно.
    static inline UAudioComponent* Output=&Device;
    // №85. Комната и катушки запускаются в одном вызове GraceSound.
    static inline UAudioComponent* Following=nullptr;
    static bool IsGamePaused(APosadkaMode*) {return Paused;}
    static UAudioComponent* CreateSound2D(APosadkaMode*,USoundWaveProcedural* Wave)
    {
        assert(Wave && Wave->NumChannels==2);
        Output->SetSound(Wave);
        Stream=*Wave;
        Output->bIsUISound=true;
        auto* Current=Output;
        if (Following) {Output=Following;Following=nullptr;}
        return Muted ? nullptr:Current;
    }
};
struct APosadkaMode
{
    PosadkaPlayout::Tail VoiceTail;
    TWeakObjectPtr<UAudioComponent> FairNotice;
    PosadkaSiding::Take Siding;
    struct
    {
        PosadkaDuet::Take Showcase;
        PosadkaMothersYard::Take Visit;
        PosadkaHome::Scene Home;
        PosadkaWall::Take Dub;
        PosadkaLatch::Take Knock;
        PosadkaSpare::Take Change;
        PosadkaOpenAir::Take Concert;
        PosadkaContract::Take Contract;
        PosadkaWindow::Take Window;
        PosadkaEight::Take Eight;
        PosadkaBrace::Take Brace;
        PosadkaCourtesy::Take Courtesy;
        PosadkaBusStop::Take BusStop;
        PosadkaAdvance::Take Fund;
        PosadkaTour::Take Tour;
        PosadkaSolo::Take Solo;
        PosadkaCinema::Take Cinema;
        PosadkaBackwater::Take Backwater;
        PosadkaLot::Take Lot;
        PosadkaPrice::Take Price;
        PosadkaGrace::Take Grace;
        PosadkaRoof::Take Roof;
        PosadkaRocco::Take Rocco;
        PosadkaSummit::Take Summit;
        PosadkaTerms::Take Terms;
        PosadkaDesk::Take Desk;
        PosadkaPardon::Take Pardon;
        PosadkaLanding::Take Landing;
        PosadkaRotor::Take Rotor;
        PosadkaWharf::Take Wharf;
        PosadkaGift::Take Gift;
        PosadkaReel::Take Reel;
        PosadkaHalt::Take Halt;
        PosadkaSpool::Take Spool;
        PosadkaSilence::Take Silence;
        PosadkaPier::Take Pier;
        PosadkaApron::Take Apron;
        PosadkaCargo::Take Cargo;
        PosadkaRelay::Take Relay;
        PosadkaMidnight::Take Midnight;
        PosadkaAirlift::Take Airlift;
        PosadkaLeft::Take Left;
        PosadkaMeet::Take Meet;
        PosadkaScore::Take Score;
        PosadkaHeir::Take Heir;
        PosadkaSuite::Take Suite;
        PosadkaFund::Take Pool;
        PosadkaStudio::Take Studio;
        PosadkaWarm::Take Warm;
    } Motel;
    PosadkaStory::Campaign Story;
    TWeakObjectPtr<UAudioComponent> CylinderNotice;
    void CylinderSound(PosadkaCylinder::Event);
    void StopCylinderSound();
    TWeakObjectPtr<UAudioComponent> BackwaterNotice,BackwaterClick;
    void BackwaterSound();
    void BackwaterBelt();
    void StopBackwaterSound();
    TWeakObjectPtr<UAudioComponent> LotNotice,SpoolNotice,HaltNotice;
    TWeakObjectPtr<UAudioComponent> SilenceNotice,SilenceClick;
    TWeakObjectPtr<UAudioComponent> PierNotice,PierClick;
    TWeakObjectPtr<UAudioComponent> LineNotice,LineTap;
    void LineSignal(int Kind);
    void LineSound(PosadkaLine::Beat Part,int Pick);
    void StopLineSound();
    TWeakObjectPtr<UAudioComponent> PriceNotice,PriceEcho;
    void PriceSound();
    void PriceClick();
    void StopPriceSound();
    TWeakObjectPtr<UAudioComponent> GraceNotice,GraceEcho;
    void GraceSound();
    void GraceClick();
    void StopGraceSound();
    TWeakObjectPtr<UAudioComponent> RoofNotice,RoofEcho;
    void RoofSound();
    void RoofClick();
    void StopRoofSound();
    TWeakObjectPtr<UAudioComponent> RoccoNotice,RoccoEcho;
    void RoccoSound();
    void RoccoCue(int);
    void StopRoccoSound();
    TWeakObjectPtr<UAudioComponent> BendTruck,BendLatch,ClashRoad;
    TWeakObjectPtr<UAudioComponent> DeskNotice;
    TWeakObjectPtr<UAudioComponent> PardonNotice;
    TWeakObjectPtr<UAudioComponent> LandingNotice;
    TWeakObjectPtr<UAudioComponent> RotorNotice,RotorEcho;
    TWeakObjectPtr<UAudioComponent> SummitTrack;
    void SummitSound();
    void StopSummitSound();
    void TermsSound();
    void BendSound(int Cue);
    void StopBendSound();
    void DeskSound();
    void PardonSound();
    void OfferPlayback();
    void LandingSound();
    void RotorSound();
    void RotorCue();
    void StopDeskSound();
    void StopPardonSound();
    void StopLandingSound();
    void StopRotorSound();
    TWeakObjectPtr<UAudioComponent> WharfNotice,WharfEcho;
    void WharfSound();
    void WharfClick();
    void StopWharfSound();
    TWeakObjectPtr<UAudioComponent> GiftNotice,GiftEcho;
    void GiftSound();
    void GiftClick();
    void StopGiftSound();
    TWeakObjectPtr<UAudioComponent> ReelNotice,ReelSnap;
    void ReelSound();
    void ReelClick();
    void StopReelSound();
    void HaltSound();
    void SpoolSound();
    void LotSound();
    void LotCompareSound();
    void SilenceSound();
    void PierSound();
    void SilenceReject();
    void LotGain(float Gain);
    void SilenceGain(float Gain);
    void PierWater(bool Landing);
    void SpoolKnockSound(int Cue);
    void StopHaltSound();
    void StopSpoolSound();
    void StopLotSound();
    void StopSilenceSound();
    void StopPierSound();
    TWeakObjectPtr<UAudioComponent> ApronNotice;
    void ApronSound();
    void StopApronSound();
    TWeakObjectPtr<UAudioComponent> CargoNotice;
    void CargoSound();
    void StopCargoSound();
    TWeakObjectPtr<UAudioComponent> RelayNotice;
    void RelaySound();
    void StopRelaySound();
    TWeakObjectPtr<UAudioComponent> MidnightNotice;
    void MidnightSound();
    void StopMidnightSound();
    TWeakObjectPtr<UAudioComponent> AirliftNotice;
    void AirliftSound();
    void StopAirliftSound();
    TWeakObjectPtr<UAudioComponent> LeftNotice;
    void LeftSound();
    void StopLeftSound();
    TWeakObjectPtr<UAudioComponent> MeetNotice;
    TWeakObjectPtr<UAudioComponent> ScoreNotice;
    TWeakObjectPtr<UAudioComponent> HeirNotice;
    void MeetSound();
    void ScoreSound();
    void HeirSound();
    void StopMeetSound();
    void StopScoreSound();
    void StopHeirSound();
    TWeakObjectPtr<UAudioComponent> CinemaNotice;
    void CinemaSound();
    void StopCinemaSound();
    TWeakObjectPtr<UAudioComponent> SoloNotice;
    void SoloSound();
    void StopSoloSound();
    TWeakObjectPtr<UAudioComponent> TourNotice;
    TWeakObjectPtr<UAudioComponent> SuiteNotice;
    void TourSound();
    void SuiteSound();
    void StopTourSound();
    void StopSuiteSound();
    TWeakObjectPtr<UAudioComponent> FundNotice;
    void FundHorn(int);
    void FundSound();
    void StopFundSound();
    TWeakObjectPtr<UAudioComponent> EscapeNotice;
    void EscapeSound(PosadkaEscape::Event);
    void StopEscapeSound();
    TWeakObjectPtr<UAudioComponent> BankYardNotice;
    void BankYardSound(PosadkaBankYard::Event);
    void StopBankYardSound();
    TWeakObjectPtr<UAudioComponent> EightNotice,EightEcho;
    void EightSound();
    void EightTap(int I,bool Hit);
    void StopEightSound();
    TWeakObjectPtr<UAudioComponent> BraceNotice;
    TWeakObjectPtr<UAudioComponent> CourtesyNotice;
    TWeakObjectPtr<UAudioComponent> BusStopNotice;
    TWeakObjectPtr<UAudioComponent> AdvanceNotice;
    TWeakObjectPtr<UAudioComponent> StudioNotice;
    TWeakObjectPtr<UAudioComponent> WindowNotice;
    void BraceSound();
    void BraceRatchet(int Quarter);
    void CourtesySound();
    void BusStopSound();
    void AdvanceSound();
    void StudioSound();
    void WindowSound();
    void StopBraceSound();
    void StopCourtesySound();
    void StopBusStopSound();
    void StopAdvanceSound();
    void StopStudioSound();
    void StopWindowSound();
    TWeakObjectPtr<UAudioComponent> ContractNotice;
    void ContractSound();
    void StopContractSound();
    TWeakObjectPtr<UAudioComponent> ConcertNotice;
    void OpenAirSound();
    void StopOpenAirSound();
    TWeakObjectPtr<UAudioComponent> ConvoyNotice;
    void ConvoySound(PosadkaSoundcheck::Foley::Event);
    void StopConvoySound();
    PosadkaConvoy::Trip Convoy;
    PosadkaConvoy::Order ConvoyOrder{PosadkaConvoy::Leg::First,1,0};
    TWeakObjectPtr<UAudioComponent> SidingNotice;
    void SidingSound(PosadkaSiding::Foley::Event);
    void StopSidingSound();
    TWeakObjectPtr<UAudioComponent> SpareNotice;
    void SpareSound(PosadkaSpare::Foley::Event,bool);
    void StopSpareSound();
    TWeakObjectPtr<UAudioComponent> LatchNotice;
    void LatchSound(PosadkaLatch::Foley::Event,bool);
    void StopLatchSound();
    TWeakObjectPtr<UAudioComponent> WallNotice;
    void WallSound(PosadkaWall::Foley::Event);
    void StopWallSound();
    TWeakObjectPtr<UAudioComponent> LetterNotice;
    void LetterSound(PosadkaMothersYard::Event);
    void StopLetterSound();
    TWeakObjectPtr<UAudioComponent> DuetNotice;
    void DuetSound(PosadkaDuet::Event);
    void StopDuetSound();
    TWeakObjectPtr<UAudioComponent> ProofNotice;
    TWeakObjectPtr<UAudioComponent> AppraisalNotice;
    void ProofSound(PosadkaProof::Event);
    void AppraisalSound(PosadkaAppraisal::Event);
    void StopProofSound();
    void StopAppraisalSound();
    TWeakObjectPtr<UAudioComponent> MarketNotice;
    void MarketSound(PosadkaMarket::Event);
    void StopMarketSound();
    TWeakObjectPtr<UAudioComponent> WarmNotice;
    void WarmSound(PosadkaWarm::Event);
    void StopWarmSound();
    TWeakObjectPtr<UAudioComponent> SpotNotice;
    void SpotSound(PosadkaSpot::Foley::Event);
    void StopSpotSound();
    TWeakObjectPtr<UAudioComponent> DeliveryNotice;
    void DeliverySound(PosadkaDelivery::Foley::Event);
    void StopDeliverySound();
    TWeakObjectPtr<UAudioComponent> HomeNotice;
    void HomeSound(PosadkaHome::Foley::Event);
    void StopHomeSound();
    TWeakObjectPtr<UAudioComponent> CheckoutNotice;
    TWeakObjectPtr<UAudioComponent> CheckoutSignal;
    void CheckoutSound(PosadkaCheckout::Foley::Event);
    void StopCheckoutSound();
    PosadkaFamiliar::Call Familiar;
    TWeakObjectPtr<UAudioComponent> FamiliarNotice;
    void FamiliarSound();
    void StopFamiliarSound();
    PosadkaFair::Trip Fair;
    void FairSound(PosadkaFair::Foley::Event);
    void StopFairSound();
    TWeakObjectPtr<UAudioComponent> DelightsNotice;
    void DelightsSound(PosadkaDelights::Foley::Event,unsigned=0);
    void StopDelightsSound();
    TWeakObjectPtr<UAudioComponent> StepsNotice;
    void StepsSound(PosadkaSteps::Foley::Event,unsigned=0);
    void StopStepsSound();
    TWeakObjectPtr<UAudioComponent> DawnNotice;
    void DawnSound(PosadkaDawn::Foley::Event);
    void StopDawnSound();
    TWeakObjectPtr<UAudioComponent> BillNotice;
    void BillSound(PosadkaBill::Foley::Event);
    void StopBillSound();
    TWeakObjectPtr<UAudioComponent> ShiftNotice;
    void ShiftSound(PosadkaShift::Foley::Event);
    void StopShiftSound();
    TWeakObjectPtr<UAudioComponent> BulletinNotice;
    void BulletinSound(PosadkaBulletin::Foley::Event,int Offset=0);
    void StopBulletinSound();
    TWeakObjectPtr<UAudioComponent> StarletNotice;
    void StarletSound(PosadkaStarlet::Foley::Event);
    void StopStarletSound();
    PosadkaWest::Cabin WestAudio;
    UAudioComponent* WestEngine=nullptr;
    USoundWaveProcedural* WestLoop=nullptr;
    TWeakObjectPtr<UAudioComponent> WestNotice;
    void LoadWestSound();
    void WestMotor(double,bool);
    void WestAnswer(int);
    void StopWestSound();
    USoundWaveProcedural* WardReel=nullptr;
    void WardSound(bool,bool);
    UAudioComponent* SmokeFire=nullptr;
    USoundWaveProcedural* SmokeLoop=nullptr;
    TWeakObjectPtr<UAudioComponent> SmokeAlert;
    FVector SmokeSource;
    void SmokeSound(PosadkaSmoke::Cue);
    void SmokeAmbience(bool,float,float);
    PosadkaBeat::Drive BeatRide;
    PosadkaDebt::Session Debt;
    PosadkaCafe::Take Cafe;
    PosadkaCafe::Ignition Starter;
    TWeakObjectPtr<UAudioComponent> ChapterSignal;
    int Mode=0;
    int GetNetMode() const {return Mode;}
    void ChapterReply(bool);
    void CafeSound();
    void StarterSound(PosadkaCafe::Ignition::Event);
    PosadkaSound::Master StoryMaster;
    PosadkaVerse::Recording Verse;
    int MasterRequests=0;
    void LoadStoryMaster() {++MasterRequests;}
    void BeginPull();
    void StopPull();
    PosadkaBox::Run BoxRun;
    bool bBoxMenu=false;
    PosadkaSoundcheck::Set CheckSet;
    PosadkaGate::Visit Gate;
    void GateSound();
    void BoxContact(double Side,double Kmh);
    void PlayCheck(int32 I);
    PosadkaRow::Visit RowScene;
    void RiverSound(PosadkaRiver::Cue);
    struct {PosadkaChapters::Reading Book;} Chapters;
    void BeatSound(bool);
    void RowSound(bool);
    void StopRowSound();
    void StopCheck();
    void GateReply();
    TWeakObjectPtr<UAudioComponent> GateEcho;
    void StopBeacon() {}
    void PlayVerse();
    void StopVerseSound();
    void PlayDebt();
    void PlayIdent(int);
    void CloseDebt();
};
// Проверяем неизменность сцены, пока новые дубли ещё не установлены.
namespace PosadkaChapterSpeech
{
bool Read(Stereo&,const Cue&){return false;}
}
namespace PosadkaCylinder::Dialogue
{
std::vector<int16_t> Play(Event E){return Foley::Sound(E);}
}
namespace PosadkaSuite::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaCargo::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaRelay::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaMidnight::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaAirlift::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaBackwater::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaLine::Dialogue
{
std::vector<int16_t> Play(Beat Part,const PosadkaChapters::Reading& B,int Pick)
{
    return Render(Part,B,Pick,[](auto&,const auto&){return false;});
}
}
namespace PosadkaPrice::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaGrace::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaRoof::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaRocco::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaSummit::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const Line&,int){return false;});
}
}

namespace PosadkaTerms::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const Line&,int){return false;});
}
}
namespace PosadkaDesk::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaPardon::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaLanding::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaRotor::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaWharf::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaGift::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaReel::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaHalt::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaSpool::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaLot::Dialogue
{
std::vector<int16_t> Compare()
{
    return Compare([](auto&,const auto&){return false;});
}
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}

namespace PosadkaSilence::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}

namespace PosadkaPier::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaApron::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Source)
{
    return Render(V,Source,[](auto&,const auto&){return false;});
}
}
namespace PosadkaLeft::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Source)
{
    return Render(V,Source,[](auto&,const auto&){return false;});
}
}
namespace PosadkaMeet::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaScore::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaHeir::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaCinema::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master)
{
    return Render(V,Master,[](auto&,const auto&){return false;});
}
}
namespace PosadkaSolo::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master)
{
    return Foley::Sound(V,Master);
}
}
namespace PosadkaTour::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaFund::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaEscape::Dialogue
{
std::vector<int16_t> Play(Event E,bool UtugDrives){return Foley::Sound(E,UtugDrives);}
}
namespace PosadkaBankYard::Dialogue
{
std::vector<int16_t> Play(Event E){return Foley::Sound(E);}
}
namespace PosadkaEight::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaBrace::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaCourtesy::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaBusStop::Dialogue
{
std::vector<int16_t> Play(const Take& V){return Foley::Sound(V);}
}
namespace PosadkaAdvance::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master)
{
    return Foley::Sound(V,Master);
}
}
namespace PosadkaStudio::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master)
{
    return Foley::Sound(V,Master);
}
}
namespace PosadkaWindow::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaContract::Dialogue
{
std::vector<int16_t> Play(const Take& V)
{
    return Render(V,[](auto&,const auto&){return false;});
}
}
namespace PosadkaOpenAir::Dialogue
{
std::vector<int16_t> Play(const Take& V,const PosadkaSound::Master* Master)
{
    return Render(V,Master,[](auto&,const auto&){return false;});
}
}
namespace PosadkaWarm::Dialogue
{
Stereo Play(const Take& V,Event Cue,const PosadkaSound::Master* Master)
{
    return Render(V,Cue,Master,[](auto&,const auto&){return false;});
}
}
#include "ChapterAudio.inl"


void CheckConvoyAudio()
{
    namespace A=PosadkaSoundcheck::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Fades=Device.Fades,Stops=Device.Stops;
    M.Mode=NM_DedicatedServer;M.ConvoySound(A::Event::Start);M.Mode=0;
    UGameplayStatics::Paused=true;M.ConvoySound(A::Event::Solo);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.ConvoyNotice.IsValid());
    for (int I=0;I<=int(A::Event::Finish);++I)
    {
        const auto E=A::Event(I);
        M.ConvoySound(E);
        assert(M.ConvoyNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==PosadkaConvoy::Dialogue::Play(E) && Device.Fades==Fades+I);
        const double Seconds=double(Device.Wave->Queued.size())/96000.;
        assert(std::abs(Device.Duration-Seconds-.08)<.0001);
        assert(Device.Starts==Before+I+1 && Device.Stops==Stops+I+1);
    }
    M.StopConvoySound();M.StopConvoySound();
    assert(!M.ConvoyNotice.IsValid() && !Device.Playing && Device.Starts==Before+8);
    assert(!M.WallNotice.IsValid() && !M.LetterNotice.IsValid() && M.MasterRequests==0);
}
void CheckSidingAudio()
{
    namespace A=PosadkaSiding::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Fades=Device.Fades,Stops=Device.Stops;
    M.Mode=NM_DedicatedServer;M.SidingSound(A::Event::Call);M.Mode=0;
    UGameplayStatics::Paused=true;M.SidingSound(A::Event::Keep);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.SidingNotice.IsValid());
    for (int I=0;I<=int(A::Event::Gap);++I)
    {
        const auto E=A::Event(I);
        M.SidingSound(E);
        assert(M.SidingNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Sound(E) && Device.Fades==Fades+I);
        const double Seconds=double(Device.Wave->Queued.size())/96000.;
        assert(std::abs(Device.Duration-Seconds-.08)<.0001);
        assert(Device.Starts==Before+I+1 && Device.Stops==Stops+I+1);
    }
    M.StopSidingSound();M.StopSidingSound();
    assert(!M.SidingNotice.IsValid() && !Device.Playing && Device.Starts==Before+8);
    assert(!M.WallNotice.IsValid() && !M.LetterNotice.IsValid() && M.MasterRequests==0);
}

void CheckSpareAudio()
{
    namespace A=PosadkaSpare::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Fades=Device.Fades,Stops=Device.Stops;
    M.Mode=NM_DedicatedServer;M.SpareSound(A::Event::Arrival,false);M.Mode=0;
    UGameplayStatics::Paused=true;M.SpareSound(A::Event::Miss,false);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.SpareNotice.IsValid());
    for (int I=0;I<13;++I)
    {
        const auto E=I==12 ? A::Event::Return:A::Event(I);
        M.SpareSound(E,I==12);
        assert(M.SpareNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Sound(E,I==12) && Device.Fades==Fades+I);
        const double Seconds=double(Device.Wave->Queued.size())/96000.;
        assert(std::abs(Device.Duration-Seconds-.08)<.0001);
        assert(Device.Starts==Before+I+1 && Device.Stops==Stops+I+1);
    }
    M.StopSpareSound();M.StopSpareSound();
    assert(!M.SpareNotice.IsValid() && !Device.Playing && Device.Starts==Before+13);
    assert(!M.WallNotice.IsValid() && !M.LetterNotice.IsValid() && M.MasterRequests==0);
}

void CheckLatchAudio()
{
    namespace A=PosadkaLatch::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Fades=Device.Fades,Stops=Device.Stops;
    M.Mode=NM_DedicatedServer;M.LatchSound(A::Event::Arrival,false);M.Mode=0;
    UGameplayStatics::Paused=true;M.LatchSound(A::Event::Miss,false);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.LatchNotice.IsValid());
    for (int I=0;I<9;++I)
    {
        const auto E=I==8 ? A::Event::Proof:A::Event(I);
        M.LatchSound(E,I==8);
        assert(M.LatchNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Sound(E,I==8) && Device.Fades==Fades+I);
        const double Seconds=double(Device.Wave->Queued.size())/96000.;
        assert(std::abs(Device.Duration-Seconds-.08)<.0001);
        assert(Device.Starts==Before+I+1 && Device.Stops==Stops+I+1);
    }
    M.StopLatchSound();M.StopLatchSound();
    assert(!M.LatchNotice.IsValid() && !Device.Playing && Device.Starts==Before+9);
    assert(!M.WallNotice.IsValid() && !M.LetterNotice.IsValid() && M.MasterRequests==0);
}

void CheckWallAudio()
{
    namespace A=PosadkaWall::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Fades=Device.Fades,Stops=Device.Stops;
    M.Mode=NM_DedicatedServer;M.WallSound(A::Event::Arrival);M.Mode=0;
    UGameplayStatics::Paused=true;M.WallSound(A::Event::Miss);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.WallNotice.IsValid());
    for (int I=0;I<=int(A::Event::Walk);++I)
    {
        const auto E=A::Event(I);
        M.WallSound(E);
        assert(M.WallNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Sound(E) && Device.Fades==Fades+I);
        const double Seconds=double(Device.Wave->Queued.size())/96000.;
        assert(std::abs(Device.Duration-Seconds-.08)<.0001);
        assert(Device.Starts==Before+I+1 && Device.Stops==Stops+I+1);
    }
    M.StopWallSound();M.StopWallSound();
    assert(!M.WallNotice.IsValid() && !Device.Playing && Device.Starts==Before+9);
    assert(!M.LetterNotice.IsValid() && M.MasterRequests==0);
}

void CheckLetterAudio()
{
    namespace A=PosadkaMothersYard;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.LetterSound(A::Event::Arrival);M.Mode=0;
    UGameplayStatics::Paused=true;M.LetterSound(A::Event::Miss);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.LetterNotice.IsValid());
    for (int I=0;I<=int(A::Event::Leave);++I)
    {
        M.LetterSound(A::Event(I));
        assert(M.LetterNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Foley::Sound(A::Event(I)));
    }
    M.StopLetterSound();M.StopLetterSound();
    assert(!M.LetterNotice.IsValid() && !Device.Playing && Device.Starts==Before+11);
    assert(M.MasterRequests==0);
}

void CheckDuetAudio()
{
    namespace A=PosadkaDuet;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.DuetSound(A::Event::Arrival);M.Mode=0;
    UGameplayStatics::Paused=true;M.DuetSound(A::Event::Miss);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.DuetNotice.IsValid());
    for (int I=0;I<=int(A::Event::Close);++I)
    {
        M.DuetSound(A::Event(I));
        assert(M.DuetNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Foley::Sound(A::Event(I)));
    }
    M.StopDuetSound();M.StopDuetSound();
    assert(!M.DuetNotice.IsValid() && !Device.Playing && Device.Starts==Before+12);
    assert(M.MasterRequests==2);
}

void CheckProofAudio()
{
    namespace A=PosadkaProof;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.ProofSound(A::Event::Hall);M.Mode=0;
    UGameplayStatics::Paused=true;M.ProofSound(A::Event::Lock);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.ProofNotice.IsValid());
    for (int I=0;I<=int(A::Event::Close);++I)
    {
        M.ProofSound(A::Event(I));
        assert(M.ProofNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Foley::Sound(A::Event(I)));
    }
    M.StopProofSound();M.StopProofSound();
    assert(!M.ProofNotice.IsValid() && !Device.Playing && Device.Starts==Before+11);
}

void CheckAppraisalAudio()
{
    namespace A=PosadkaAppraisal;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.AppraisalSound(A::Event::Shop);M.Mode=0;
    UGameplayStatics::Paused=true;M.AppraisalSound(A::Event::Lift);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.AppraisalNotice.IsValid());
    for (int I=0;I<=int(A::Event::Close);++I)
    {
        M.AppraisalSound(A::Event(I));
        assert(M.AppraisalNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==A::Foley::Sound(A::Event(I)));
    }
    M.StopAppraisalSound();M.StopAppraisalSound();
    assert(!M.AppraisalNotice.IsValid() && !Device.Playing && Device.Starts==Before+12);
}

void CheckMarketAudio()
{
    using PosadkaMarket::Event;using PosadkaMarket::Foley::Sound;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.MarketSound(Event::Thermos);M.Mode=0;
    UGameplayStatics::Paused=true;M.MarketSound(Event::Bus);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.MarketNotice.IsValid());
    for (auto Cue:{Event::Market,Event::Thermos,Event::Till,Event::Bus,Event::Fish,Event::Bird,
                  Event::Anchor,Event::Wrong,Event::Buzzer,Event::Knock,Event::Line,Event::Stamp,Event::Promise,Event::Ident})
    {
        M.MarketSound(Cue);
        assert(M.MarketNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==Sound(Cue,&M.StoryMaster));
    }
    M.StopMarketSound();M.StopMarketSound();
    assert(!M.MarketNotice.IsValid() && !Device.Playing && Device.Starts==Before+14);
}

void CheckWarmAudio()
{
    using PosadkaWarm::Event;using PosadkaWarm::Foley::Sound;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.WarmSound(Event::Tea);M.Mode=0;
    UGameplayStatics::Paused=true;M.WarmSound(Event::Beat);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.WarmNotice.IsValid());
    for (auto Cue:{Event::Train,Event::Tea,Event::Cancel,Event::Beat,Event::Miss,Event::Pen,Event::Paper,Event::Reveal})
    {
        M.WarmSound(Cue);
        assert(M.WarmNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==Sound(Cue,&M.StoryMaster));
    }
    M.StopWarmSound();M.StopWarmSound();
    assert(!M.WarmNotice.IsValid() && !Device.Playing && Device.Starts==Before+8);
    using PosadkaWarm::Phase;
    auto& V=M.Motel.Warm;
    for (const auto Scene:{Phase::Greeting,Phase::Unbox,Phase::Ponder,Phase::Vow,Phase::Call,
                           Phase::Squint,Phase::Edit,Phase::TakeOne,Phase::Watch})
    {
        V.Cut(Scene);
        V.Draft=Scene>=Phase::TakeOne ? 1:0;
        const int Started=Device.Starts;
        M.WarmSound(V.Sound());
        if (Scene==Phase::Ponder || Scene==Phase::Edit)
            assert(Device.Starts==Started && !M.WarmNotice.IsValid());
        else
        {
            assert(M.WarmNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Starts==Started+1 && Device.Wave->Queued==Sound(V.Sound(),&M.StoryMaster));
            assert(std::abs(Device.Duration-V.Duration(Scene)-.08)<.0001);
        }
        M.StopWarmSound();
    }
}

void CheckSpotAudio()
{
    using namespace PosadkaSpot::Foley;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.SpotSound(Event::Guest);M.Mode=0;
    UGameplayStatics::Paused=true;M.SpotSound(Event::Owner);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.SpotNotice.IsValid());
    for (auto Cue:{Event::Arrival,Event::Run,Event::Miss,Event::Guest,Event::Owner})
    {
        M.SpotSound(Cue);
        assert(M.SpotNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==Sound(Cue,&M.StoryMaster));
    }
    M.StopSpotSound();M.StopSpotSound();
    assert(!M.SpotNotice.IsValid() && !Device.Playing && Device.Starts==Before+5);
}

void CheckDeliveryAudio()
{
    using namespace PosadkaDelivery::Foley;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.DeliverySound(Event::Load);M.Mode=0;
    UGameplayStatics::Paused=true;M.DeliverySound(Event::Loose);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.DeliveryNotice.IsValid());
    for (auto Cue:{Event::Load,Event::Loose,Event::Repair,Event::Shop,Event::Garage,Event::Pickup})
    {
        M.DeliverySound(Cue);
        assert(M.DeliveryNotice.IsValid() && Device.Playing && !Device.bIsUISound && Device.Wave->Queued==Sound(Cue));
    }
    M.StopDeliverySound();M.StopDeliverySound();
    assert(!M.DeliveryNotice.IsValid() && !Device.Playing && Device.Starts==Before+6);
}

void CheckHomeAudio()
{
    using namespace PosadkaHome::Foley;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.HomeSound(Event::Demo);M.Mode=0;
    UGameplayStatics::Paused=true;M.HomeSound(Event::Start);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.HomeNotice.IsValid());
    for (int I=0;I<=int(Event::Sofa);++I)
    {
        const Event Cue=Event(I);
        M.HomeSound(Cue);
        assert(M.HomeNotice.IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==Sound(Cue,&M.StoryMaster));
    }
    M.Motel.Home.Pair=true;
    M.HomeSound(Event::Keys);
    assert(Device.Wave->Queued==Sound(Event::Keys,&M.StoryMaster,true));
    assert(Device.Wave->Queued!=Sound(Event::Keys,&M.StoryMaster,false));
    M.StopHomeSound();M.StopHomeSound();
    assert(!M.HomeNotice.IsValid() && !Device.Playing && Device.Starts==Before+9);
}

void CheckCheckoutAudio()
{
    using namespace PosadkaCheckout::Foley;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.CheckoutSound(Event::Alarm);M.Mode=0;
    UGameplayStatics::Paused=true;M.CheckoutSound(Event::Shutter);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before && !M.CheckoutNotice.IsValid());
    for (int I=0;I<=int(Event::Home);++I)
    {
        const Event Cue=Event(I);
        M.CheckoutSound(Cue);
        assert((CueMs(Cue) ? M.CheckoutSignal:M.CheckoutNotice).IsValid() && Device.Playing && !Device.bIsUISound);
        assert(Device.Wave->Queued==Sound(Cue));
        assert(Device.Duration==float(Device.Wave->Queued.size())/96000.f+.08f);
    }
    M.StopCheckoutSound();M.StopCheckoutSound();
    assert(!M.CheckoutSignal.IsValid() && !M.CheckoutNotice.IsValid() && !Device.Playing && Device.Starts==Before+12);
}

void CheckFamiliarAudio()
{
    using namespace PosadkaFamiliar;
    APosadkaMode M;
    auto& B=M.Chapters.Book;
    while (B.Page<32) assert(B.Record(1,true));
    auto& V=M.Familiar;
    const int Start=Device.Starts;
    V.Cut(Phase::Listen);
    M.Mode=NM_DedicatedServer;M.FamiliarSound();M.Mode=0;
    UGameplayStatics::Paused=true;M.FamiliarSound();UGameplayStatics::Paused=false;
    assert(!M.MasterRequests && Device.Starts==Start);
    std::ifstream Song("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (Song)
    {
        std::vector<uint8> Bytes(M.StoryMaster.Bytes);
        assert(Song.read(reinterpret_cast<char*>(Bytes.data()),M.StoryMaster.Bytes));
        assert(Song.peek()==EOF && M.StoryMaster.Load(Bytes.data(),M.StoryMaster.Bytes));
    }
    const auto Bare=Receiver(B,nullptr);
    for (int I=0;I<=int(Phase::Reply);++I)
    {
        V.Cut(Phase(I));V.Pick=1;M.FamiliarSound();
        assert(M.FamiliarNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Signal(V,B,&M.StoryMaster);
        assert(!Clip.empty() && Device.Wave->Queued==Clip);
        if (V.Now==Phase::Listen)
        {
            assert((Clip!=Bare)==M.StoryMaster.Ready());
            assert(Clip.size()==4*96000);
            const auto End=96*(PosadkaSteps::FootMs(3,0)-220);
            assert(std::all_of(Clip.begin()+End,Clip.end(),[](auto X){return !X;}));
            B.StepsLate=8;
            const auto Shifted=Receiver(B,&M.StoryMaster);
            assert(Shifted!=Clip && std::all_of(Shifted.begin()+End+96*165,Shifted.end(),[](auto X){return !X;}));
        }
    }
    V.Cut(Phase::Decide);
    const auto Skip=Signal(V,B);
    V.Relay=true;
    const auto Answer=Signal(V,B);
    assert(Answer!=Skip && Skip==Foley::Sound(Foley::Event::Lift));
    V.First=2;
    assert(Signal(V,B)!=Answer);
    assert(M.MasterRequests==1 && Device.Starts==Start+8 && Device.Stops==Device.Starts);
    M.StopFamiliarSound();M.StopFamiliarSound();
    assert(!M.FamiliarNotice.IsValid() && !Device.Playing);
}

void CheckFairAudio()
{
    using namespace PosadkaFair::Foley;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;M.FairSound(Event::Arrival);M.Mode=0;
    UGameplayStatics::Paused=true;M.FairSound(Event::Door);UGameplayStatics::Paused=false;
    assert(Device.Starts==Before);
    for (int I=0;I<=int(Event::Motel);++I)
    {
        M.FairSound(Event(I));
        assert(M.FairNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        assert(Device.Wave->Queued==Sound(Event(I)));
    }
    M.Fair.Now=PosadkaFair::Phase::Call;
    for (int Pilot:{1,2}) for (int Route:{1,2,3,4})
    {
        M.Fair.Pilot=Pilot;M.Fair.Route=Route;
        M.FairSound(M.Fair.Patient() ? Event::Stretcher:Event::Bag);
        assert(Device.Wave->Queued==Handoff(M.Fair.Patient(),Pilot,M.Fair.Cue()));
    }
    M.StopFairSound();
    M.StopFairSound();
    assert(!M.FairNotice.IsValid() && !Device.Playing && Device.Starts==Before+17);
}

void CheckDelightsAudio()
{
    using namespace PosadkaDelights::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.DelightsSound(Event::Duet,25);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.DelightsSound(Event::Count);
    UGameplayStatics::Paused=false;
    M.DelightsSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.DelightsSound(Event::Doors);
    UGameplayStatics::Muted=false;
    assert(!M.MasterRequests && Device.Starts==Before && !M.DelightsNotice.IsValid());
    std::ifstream Song("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (Song)
    {
        std::vector<uint8> Data(M.StoryMaster.Bytes);
        assert(Song.read(reinterpret_cast<char*>(Data.data()),M.StoryMaster.Bytes));
        assert(Song.peek()==EOF && M.StoryMaster.Load(Data.data(),M.StoryMaster.Bytes));
    }
    for (int I=0;I<=int(Event::Miss);++I)
    {
        M.DelightsSound(Event(I),25);
        assert(M.DelightsNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I),&M.StoryMaster,25);
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I && M.MasterRequests==std::clamp(I-1,0,3));
    }
    M.DelightsSound(Event::Duet,25);
    auto* First=Device.Wave;
    UGameplayStatics::Paused=true;
    M.DelightsSound(Event::Clean);
    assert(Device.Wave==First && M.MasterRequests==4);
    UGameplayStatics::Paused=false;
    M.DelightsSound(Event::Duet,25);
    assert(Device.Wave!=First && Device.Wave->Queued==First->Queued && Device.Duration==6.08f);
    assert(Device.Starts==Before+13 && Device.Stops==Device.Starts && Device.Fades==Previous+12);
    UGameplayStatics::Paused=true;
    M.StopDelightsSound();
    M.StopDelightsSound();
    UGameplayStatics::Paused=false;
    assert(!M.DelightsNotice.IsValid() && !Device.Playing);
}

void CheckStepsAudio()
{
    using namespace PosadkaSteps::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.StepsSound(Event::Voice);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.StepsSound(Event::Duet);
    UGameplayStatics::Paused=false;
    M.StepsSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.StepsSound(Event::Left);
    UGameplayStatics::Muted=false;
    assert(!M.MasterRequests && Device.Starts==Before && !M.StepsNotice.IsValid());
    // Старый стенд запускается и без папки Content. Если запись есть,
    // проверяем очередь на настоящих отсчётах мастер-файла.
    std::ifstream Song("Content/PosadkaStory/Music/r02.mp3",std::ios::binary);
    if (Song)
    {
        std::vector<uint8> Data(M.StoryMaster.Bytes);
        assert(Song.read(reinterpret_cast<char*>(Data.data()),M.StoryMaster.Bytes));
        assert(Song.peek()==EOF && M.StoryMaster.Load(Data.data(),M.StoryMaster.Bytes));
    }
    for (int I=0;I<=int(Event::HelpRight);++I)
    {
        M.StepsSound(Event(I));
        assert(M.StepsNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I),&M.StoryMaster);
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I && M.MasterRequests==std::clamp(I-6,0,3));
    }
    M.StepsSound(Event::Duet);
    auto* First=Device.Wave;
    M.StepsSound(Event::Duet);
    assert(Device.Wave!=First && Device.Wave->Queued==First->Queued && Device.Duration==6.08f);
    UGameplayStatics::Paused=true;
    M.StepsSound(Event::Clean);
    assert(Device.Starts==Before+14 && Device.Stops==Device.Starts && Device.Fades==Previous+13);
    assert(M.MasterRequests==5 && Device.Playing);
    M.StopStepsSound();
    M.StopStepsSound();
    UGameplayStatics::Paused=false;
    assert(!M.StepsNotice.IsValid() && !Device.Playing);
}

void CheckDawnAudio()
{
    using namespace PosadkaDawn::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.DawnSound(Event::Paper);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.DawnSound(Event::Fare);
    UGameplayStatics::Paused=false;
    M.DawnSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.DawnSound(Event::Knock);
    UGameplayStatics::Muted=false;
    assert(Device.Starts==Before && !M.DawnNotice.IsValid());
    for (int I=0;I<=int(Event::Answer);++I)
    {
        M.DawnSound(Event(I));
        assert(M.DawnNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I));
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I);
    }
    assert(Device.Starts==Before+8 && Device.Starts==Device.Stops);
    UGameplayStatics::Paused=true;
    M.StopDawnSound();
    M.StopDawnSound();
    UGameplayStatics::Paused=false;
    assert(!M.DawnNotice.IsValid() && !Device.Playing);
}

void CheckBillAudio()
{
    using namespace PosadkaBill::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.BillSound(Event::Shots);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.BillSound(Event::Bump);
    UGameplayStatics::Paused=false;
    M.BillSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.BillSound(Event::Entry);
    UGameplayStatics::Muted=false;
    assert(Device.Starts==Before && !M.BillNotice.IsValid());
    for (int I=0;I<=int(Event::Return);++I)
    {
        M.BillSound(Event(I));
        assert(M.BillNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I));
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I);
    }
    assert(Device.Starts==Before+8 && Device.Starts==Device.Stops);
    UGameplayStatics::Paused=true;
    M.StopBillSound();
    M.StopBillSound();
    UGameplayStatics::Paused=false;
    assert(!M.BillNotice.IsValid() && !Device.Playing);
}

void CheckShiftAudio()
{
    using namespace PosadkaShift::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.ShiftSound(Event::Paper);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.ShiftSound(Event::Slide);
    UGameplayStatics::Paused=false;
    M.ShiftSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.ShiftSound(Event::Service);
    UGameplayStatics::Muted=false;
    assert(Device.Starts==Before && !M.ShiftNotice.IsValid());
    for (int I=0;I<=int(Event::Latch);++I)
    {
        M.ShiftSound(Event(I));
        assert(M.ShiftNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I));
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I);
    }
    assert(Device.Starts==Before+10 && Device.Starts==Device.Stops);
    UGameplayStatics::Paused=true;
    M.StopShiftSound();
    M.StopShiftSound();
    UGameplayStatics::Paused=false;
    assert(!M.ShiftNotice.IsValid() && !Device.Playing);
}

void CheckBulletinAudio()
{
    using namespace PosadkaBulletin::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.BulletinSound(Event::Names);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.BulletinSound(Event::Align);
    UGameplayStatics::Paused=false;
    M.BulletinSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.BulletinSound(Event::Air);
    UGameplayStatics::Muted=false;
    assert(Device.Starts==Before && !M.BulletinNotice.IsValid());
    for (int I=0;I<=int(Event::Mix);++I)
    {
        M.BulletinSound(Event(I));
        assert(M.BulletinNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I));
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I);
    }
    for (int D=-6;D<=6;++D)
    {
        M.BulletinSound(Event::Align,D);
        assert(Device.Wave->Queued==Sound(Event::Align,D) && !Device.bIsUISound);
        assert(Device.Fades==Previous+9+D+6);
    }
    assert(Device.Starts==Before+22 && Device.Starts==Device.Stops);
    UGameplayStatics::Paused=true;
    M.StopBulletinSound();
    M.StopBulletinSound();
    UGameplayStatics::Paused=false;
    assert(!M.BulletinNotice.IsValid() && !Device.Playing);
}

void CheckStarletAudio()
{
    using namespace PosadkaStarlet::Foley;
    APosadkaMode M;
    const int Before=Device.Starts,Previous=Device.Fades;
    M.Mode=NM_DedicatedServer;
    M.StarletSound(Event::Key);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.StarletSound(Event::Repair);
    UGameplayStatics::Paused=false;
    M.StarletSound(Event(-1));
    UGameplayStatics::Muted=true;
    M.StarletSound(Event::Bell);
    UGameplayStatics::Muted=false;
    assert(Device.Starts==Before && !M.StarletNotice.IsValid());
    for (int I=0;I<=int(Event::Hush);++I)
    {
        M.StarletSound(Event(I));
        assert(M.StarletNotice.IsValid() && !Device.bIsUISound && Device.Playing);
        const auto Clip=Sound(Event(I));
        assert(Device.Wave->Queued==Clip && Device.Duration==float(Clip.size())/96000.f+.08f);
        assert(Device.Fades==Previous+I);
    }
    assert(Device.Starts==Before+11 && Device.Starts==Device.Stops);
    UGameplayStatics::Paused=true;
    M.StopStarletSound();
    M.StopStarletSound();
    UGameplayStatics::Paused=false;
    assert(!M.StarletNotice.IsValid() && !Device.Playing);
}

void CheckWestAudio()
{
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;
    M.LoadWestSound();
    M.WestMotor(8.,true);
    M.WestAnswer(3);
    assert(Device.Starts==Before && !M.WestNotice.IsValid() && !M.WestEngine && !M.WestLoop);
    M.Mode=0;
    M.WestAnswer(4);
    M.WestAnswer(0);
    assert(Device.Starts==Before);
    M.LoadWestSound();
    assert(M.WestNotice.IsValid() && !Device.bIsUISound && Device.Playing);
    assert(Device.Wave->Queued==PosadkaWest::Loading() && Device.Duration==7.08f);
    M.StopWestSound();
    assert(!M.WestNotice.IsValid() && !Device.Playing);
    std::vector<int16> Reference;
    for (const int Hz:{30,60,120})
    {
        for (int I=0;I<=6*Hz;++I)
        {
            M.WestMotor(13.,I>=Hz && I<4*Hz);
            auto* Sound=M.WestEngine;
            auto* Wave=M.WestLoop;
            assert(IsValid(Sound) && IsValid(Wave) && Sound->Registered && !Sound->bAutoActivate);
            assert(!Sound->bIsUISound && !Sound->bAllowSpatialization && !Sound->bAutoDestroy);
            assert(Sound->Wave==Wave && Sound->Starts==1 && Sound->Playing && !Sound->Stops);
            const int Bytes=Wave->GetAvailableAudioByteCount();
            assert(Bytes>=15360 && Bytes<23040);
            if (I==2*Hz)
            {
                UGameplayStatics::Paused=true;
                M.WestMotor(0.,false);
                assert(M.WestLoop==Wave && M.WestEngine==Sound && Bytes==Wave->GetAvailableAudioByteCount());
                UGameplayStatics::Paused=false;
            }
            if (I==3*Hz)
            {
                for (int Pick:{1,2,3})
                {
                    M.WestAnswer(Pick);
                    assert(Device.Wave->Queued==PosadkaWest::Answer(Pick) && M.WestNotice.IsValid());
                    assert(!Device.bIsUISound && std::abs(Device.Duration-.78f)<.001f);
                    assert(Sound->Starts==1 && Sound->Playing && Sound->Wave==Wave);
                }
            }
            Wave->Read+=96000/Hz;
        }
        if (Hz==30) Reference=M.WestLoop->Queued;
        else assert(M.WestLoop->Queued==Reference);
        auto* Last=M.WestEngine;
        M.StopWestSound();
        M.StopWestSound();
        assert(!Last->Wave && !Last->Playing && Last->Destroyed);
        assert(!M.WestEngine && !M.WestLoop && !M.WestNotice.IsValid() && !M.WestAudio.Index);
        M.WestMotor(13.,false);
        auto* Restart=M.WestLoop;
        assert(std::equal(Restart->Queued.begin(),Restart->Queued.end(),Reference.begin()));
        M.WestEngine->Stop();
        M.WestEngine->DestroyComponent(); // устройство потеряно
        M.WestMotor(13.,false);
        assert(M.WestLoop!=Restart && M.WestLoop->Queued==Restart->Queued);
        M.WestMotor(std::numeric_limits<double>::quiet_NaN(),false);
        assert(!M.WestLoop && !M.WestEngine);
    }
    assert(Device.Starts==Before+10 && Device.Starts==Device.Stops);
    std::puts("West: 7s loading, 3 answers, pause, reset and identical 6s queue at 30/60/120 Hz OK");
}

void CheckWardAudio()
{
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;
    M.WardSound(true,false);
    assert(!M.WardReel);
    M.Mode=0;
    UGameplayStatics::Paused=true;
    M.WardSound(true,false);
    UGameplayStatics::Paused=false;
    UGameplayStatics::Muted=true;
    M.WardSound(true,false);
    UGameplayStatics::Muted=false;
    assert(!M.WardReel && Device.Starts==Before);
    M.WardSound(true,false);
    auto* Cancel=M.WardReel;
    assert(Cancel && Device.Wave==Cancel && Cancel->Queued.size()==480000);
    M.StopRowSound();
    M.WardSound(false,true);
    assert(!M.WardReel && !Device.Playing && Cancel->Queued.size()==480000);
    for (const bool Hit:{false,true})
    {
        const auto Reference=PosadkaWard::Sound(Hit);
        for (const int Hz:{30,60,120,0})
        {
            M.WardSound(true,false);
            auto* Wave=M.WardReel;
            assert(Wave && Wave!=Cancel && Wave==Device.Wave && !Device.bIsUISound && Device.Playing);
            assert(Wave->Queued.size()==480000 && std::abs(Device.Duration-7.08f)<.0001f);
            assert(std::equal(Wave->Queued.begin(),Wave->Queued.end(),Reference.begin()));
            // На неравномерном шаге допускаем до 100 мс между кадрами.
            constexpr int Jitter[]={800,3200,2496,1472,9600};
            for (int I=0;Wave->Read<460800;++I) Wave->Read+=Hz ? 96000/Hz:Jitter[I%5];
            assert(Wave->GetAvailableAudioByteCount()>=19200);
            const int32 Remaining=Wave->GetAvailableAudioByteCount();
            M.WardSound(false,Hit);
            M.WardSound(false,!Hit);
            assert(!M.WardReel && Device.Playing && Device.Wave==Wave && Wave->Queued==Reference);
            assert(Wave->GetAvailableAudioByteCount()==Remaining+384000);
            M.StopRowSound();
        }
    }
    assert(Device.Starts==Before+9 && Device.Stops==Device.Starts);
}

// Точка пожара постоянна, кашель и стук следуют за соседкой. Истечение
// очереди моделируется по числу реально потреблённых моносэмплов.
void CheckSmokeAudio()
{
    using PosadkaSmoke::Cue;
    APosadkaMode M;
    const int Before=Device.Starts;
    M.Mode=NM_DedicatedServer;
    M.SmokeSound(Cue::Ring);
    M.SmokeAmbience(true,220.f,539.f);
    assert(!M.SmokeLoop && !M.SmokeFire && Device.Starts==Before);
    M.Mode=0;
    for (Cue C:{Cue::Ring,Cue::Roma,Cue::Neighbours,Cue::Bag,Cue::Safe,Cue::Ward})
    {
        M.SmokeSound(C);
        assert(Device.Playing && !Device.bIsUISound && Stream.Queued==PosadkaSmoke::Sound(C));
        assert(std::abs(Device.Duration-.08f-float(Stream.Queued.size())/96000.f)<.0001f);
        M.SmokeAmbience(false,0.f,0.f);
        assert(Device.Playing);
        M.StopRowSound();
        assert(!Device.Playing);
    }
    assert(Device.Starts==Device.Stops && Device.Starts==Before+6);
    const auto CheckWorld=[](const UAudioComponent* Sound,bool Transient)
    {
        const auto& A=Sound->AttenuationOverrides;
        assert(Sound->Playing && Sound->Registered && Sound->bAutoDestroy==Transient);
        assert(Sound->bAllowSpatialization && !Sound->bIsUISound && Sound->bOverrideAttenuation);
        assert(A.bAttenuate && A.bSpatialize && A.AttenuationShape==EAttenuationShape::Sphere);
        assert(A.AttenuationShapeExtents.X>0. && A.FalloffDistance>2000.);
        assert(Sound->Wave && Sound->Wave->NumChannels==1);
    };
    {
        APosadkaMode Run;
        Run.Mode=NM_DedicatedServer;Run.FundHorn(2);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.FundHorn(3);UGameplayStatics::Paused=false;
        Run.FundHorn(-1);Run.FundHorn(4);
        assert(!Run.FundNotice.IsValid());
        UAudioComponent* Last=nullptr;
        for (int Reply:{1,0,2,3})
        {
            Run.FundHorn(Reply);
            auto* Active=Run.FundNotice.P;
            CheckWorld(Active,true);
            assert(!Last || !Last->Playing);
            assert(Active->Wave->Queued==PosadkaFund::Foley::Horn(Reply));
            assert(Active->Location.X==PosadkaFund::Stadium.X*100. && Active->Location.Y==PosadkaFund::Stadium.Y*100.);
            assert(std::abs(Active->Duration-.08f-float(Active->Wave->Queued.size())/48000.f)<.0001f);
            Last=Active;
        }
        Run.StopFundSound();Run.StopFundSound();
        assert(!Last->Playing && !Run.FundNotice.IsValid());
    }
    const auto Loop=SmokeMono(Cue::Fire);
    assert(Loop.size()==192000);
    for (int Hz:{30,60,120})
    {
        M.SmokeSound(Cue::Cough);
        assert(!M.SmokeAlert.IsValid());
        M.SmokeAmbience(true,219.f,544.f);
        auto* Fire=M.SmokeFire;
        auto* Wave=M.SmokeLoop;
        CheckWorld(Fire,false);
        assert(Fire->Location.X==21428.1261 && Fire->Location.Y==54670.3725 && Fire->Location.Z==205.);
        assert(Fire->Wave==Wave && Wave->Queued==Loop && !Fire->Stops);
        for (int I=0;I<9*Hz;++I)
        {
            Wave->Read+=48000/Hz;
            assert(Wave->GetAvailableAudioByteCount()>=0);
            M.SmokeAmbience(true,219.f,544.f);
            assert(Fire==M.SmokeFire && Fire->Starts==1 && Wave==M.SmokeLoop);
            assert(Wave->GetAvailableAudioByteCount()<=408000);
        }
        assert(Wave->Queued.size()==3*Loop.size());
        for (int I:{1,2}) assert(std::equal(Loop.begin(),Loop.end(),Wave->Queued.begin()+I*Loop.size()));
        M.SmokeSound(Cue::Signal);
        auto* Knock=M.SmokeAlert.P;
        CheckWorld(Knock,true);
        assert(Knock->Location.X==21900. && Knock->Location.Y==54400. && Knock->Location.Z==130.);
        assert(Knock->Wave->Queued==SmokeMono(Cue::Signal) && std::abs(Knock->Duration-.73f)<.0001f);
        M.SmokeSound(Cue::Cough);
        auto* Cough=M.SmokeAlert.P;
        CheckWorld(Cough,true);
        assert(!Knock->Playing && Cough->Wave->Queued==SmokeMono(Cue::Cough));
        M.SmokeAmbience(true,219.5f,543.f);
        assert(Cough->Location.X==21950. && Cough->Location.Y==54300.);
        assert(std::abs(Cough->Duration-1.28f)<.0001f);
        M.StopRowSound();
        assert(!Cough->Playing);
        M.SmokeSound(Cue::Cough);
        Cough=M.SmokeAlert.P;
        UGameplayStatics::Paused=true;
        M.SmokeAmbience(true,219.f,544.f);
        M.SmokeSound(Cue::Ring);
        assert(!M.SmokeLoop && !M.SmokeFire && Fire->Destroyed && !Fire->Wave && !Cough->Playing && !Device.Playing);
        UGameplayStatics::Paused=false;
        M.SmokeAmbience(true,219.f,544.f);
        assert(M.SmokeFire!=Fire && M.SmokeLoop->Queued==Loop);
        M.SmokeAmbience(false,0.f,0.f);
        M.SmokeAmbience(false,0.f,0.f);
        assert(!M.SmokeFire && !M.SmokeLoop);
    }
    std::puts("Smoke: 6 timed stereo cues, two spatial alerts, 9 s at 30/60/120 Hz, pause and cleanup OK");
}

int main()
{
    APosadkaMode M;
    using Turn=PosadkaCafe::Ignition::Event;
    M.Mode=NM_DedicatedServer;
    M.PlayDebt();
    M.PlayIdent(5);
    M.StarterSound(Turn::Crank);
    M.CafeSound();
    M.ChapterReply(false);
    assert(Device.Starts==0 && Stream.Queued.empty());
    M.Mode=0;
    UGameplayStatics::Muted=true;
    M.Debt.Replay();
    M.PlayDebt();
    assert(!Device.Starts && *std::max_element(M.Debt.Peaks.begin(),M.Debt.Peaks.end())==1.f);
    M.CloseDebt();
    UGameplayStatics::Muted=false;
    for (bool Kiosk:{false,true})
    {
        M.Debt.Kiosk=Kiosk;
        M.Debt.Replay();
        M.PlayDebt();
        assert(Stream.Queued==(Kiosk ? PosadkaDebt::Station():PosadkaDebt::Garage()));
        assert(std::abs(Device.Duration-6.08f)<.0001f);
        int Before=Device.Fades;
        M.PlayDebt();
        M.CloseDebt();
        assert(!M.Debt.Active() && Device.Fades==Before+2);
    }
    for (int Mask:{3,5,6,7})
    {
        M.PlayIdent(Mask);
        assert(Stream.Queued==PosadkaDebt::Ident(Mask));
    }
    M.Cafe={true,false,false,false,1,3.625};
    M.CafeSound();
    const auto Voice=PosadkaCafe::Foley(false,2,false);
    assert(Stream.Queued.size()==Voice.size()-348000);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Voice.begin()+348000));
    for (bool Warm:{false,true})
    {
        M.Starter.Paid=Warm;
        M.StarterSound(Turn::Crank);
        assert(Stream.Queued==PosadkaCafe::Crank(Warm));
        int Before=Device.Fades;
        M.StarterSound(Turn::Release);
        assert(Device.Fades==Before+1);
        M.StarterSound(Turn::Started);
        assert(Stream.Queued==PosadkaCafe::Running());
    }
    M.ChapterReply(true);
    assert(Stream.Queued==PosadkaChapters::RoofReply(true));
    M.Verse.Start(true,false,true);
    M.PlayVerse();
    assert(Stream.Queued==PosadkaVerse::TakeAudio(nullptr,true,false));
    assert(std::abs(Device.Duration-8.08f)<.0001f);
    const int Fades=Device.Fades;
    M.StopVerseSound();
    assert(Device.Fades==Fades+1);
    M.BeginPull();
    assert(Stream.Queued==PosadkaDitch::RescueAudio() && std::abs(Device.Duration-4.08f)<.0001f);
    M.StopPull();
    M.GateSound();
    assert(Stream.Queued==PosadkaGate::Ambience());
    M.Gate.Scene.T=3.25;
    M.GateReply();
    assert(Stream.Queued.size()==2*84000);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),PosadkaGate::Reply().begin()+312000));
    M.GateSound();
    assert(Device.Starts==Device.Stops && Device.Starts==19);
    for (bool Tape:{false,true})
    {
        M.bBoxMenu=true;
        M.CheckSet.Start(Tape);
        M.PlayCheck(-1);
        assert(Stream.Queued==PosadkaSoundcheck::Bed(nullptr,Tape));
        for (int I=0;I<3;++I)
        {
            M.CheckSet.T=M.CheckSet.At(I)+.71;
            M.CheckSet.Hits=I==1 ? 1:7;
            M.PlayCheck(I);
            const auto Answer=PosadkaSoundcheck::Answer(nullptr,M.CheckSet,I);
            const size_t Begin=2*size_t(M.CheckSet.T*48000.);
            assert(Answer.size()==Stream.Queued.size()+Begin &&
                   std::equal(Stream.Queued.begin(),Stream.Queued.end(),Answer.begin()+Begin));
        }
        const int Last=Device.Fades;
        M.StopCheck();
        assert(Device.Fades==Last+2 && !M.bBoxMenu && !M.CheckSet.Active);
    }
    assert(Device.Starts==Device.Stops && Device.Stops==27);
    const auto Energy=[&](double B,double Speed)
    {
        M.BoxContact(B,Speed);
        assert(Stream.Queued.size()==530*48*2);
        double L=0.,R=0.;
        for (size_t N=0;N<Stream.Queued.size();N+=2)
        {
            const int Left=Stream.Queued[N],Right=Stream.Queued[N+1];
            assert(std::abs(Left)<32767 && std::abs(Right)<32767);
            L+=Left*Left;
            R+=Right*Right;
        }
        assert((B>0. && R>2.*L) || (B<0. && L>2.*R) || (B==0. && R==L));
        return L+R;
    };
    const double RightHit=Energy(.69,8.);
    assert(RightHit==Energy(-.69,8.) && RightHit>2.*Energy(.69,2.));
    assert(Energy(0.,12.)>RightHit && Device.Starts==Device.Stops && Device.Stops==31);
    for (auto C:{PosadkaRiver::Cue::Start,PosadkaRiver::Cue::Warning,PosadkaRiver::Cue::Tap,PosadkaRiver::Cue::Ambush})
    {
        M.RiverSound(C);
        assert(Stream.Queued==PosadkaRiver::Sound(C));
    }
    M.BeatRide.Line=1;
    M.Chapters.Book.Choice[13]=1;
    M.BeatSound(false);
    assert(Stream.Queued==PosadkaBeat::Phrase(nullptr,1,1));
    for (bool Hit:{false,true})
    {
        M.BeatRide.Hit=Hit;
        M.BeatRide.T=Hit ? 3.:4.22;
        M.BeatSound(true);
        const double At=Hit ? 3.:4.2;
        const auto Audio=PosadkaBeat::Echo(nullptr,1,1,Hit,At);
        assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Audio.begin()+2*size_t(At*48000.),Audio.end()));
    }
    M.RowScene.Start(false,1,false,false);
    M.RowSound(false);
    assert(Stream.Queued==PosadkaRow::Front(nullptr,1,false));
    M.RowScene.Scene.T=7.10;
    M.RowSound(true);
    const auto Reply=PosadkaRow::Handoff(1);
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Reply.begin()+2*size_t(7.10*48000.),Reply.end()));
    M.RowScene.Start(true,3,false,false);
    M.RowSound(false);
    assert(Stream.Queued==PosadkaRow::Call(3));
    M.RowScene.Scene.T=6.70;
    M.RowSound(true);
    const auto Recording=PosadkaRow::Capture();
    assert(std::equal(Stream.Queued.begin(),Stream.Queued.end(),Recording.begin()+2*size_t(6.70*48000.),Recording.end()));
    M.StopRowSound();
    assert(Device.Starts==Device.Stops && Device.Stops==43);
    CheckSmokeAudio();
    CheckWardAudio();
    CheckWestAudio();
    CheckStarletAudio();
    CheckBulletinAudio();
    CheckShiftAudio();
    CheckBillAudio();
    CheckDawnAudio();
    CheckStepsAudio();
    CheckDelightsAudio();
    CheckFairAudio();
    CheckFamiliarAudio();
    CheckCheckoutAudio();
    CheckHomeAudio();
    CheckDeliveryAudio();
    CheckSpotAudio();
    {
        using E=PosadkaCylinder::Event;
        APosadkaMode Run;
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.CylinderSound(E::Own);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.CylinderSound(E::Rent);UGameplayStatics::Paused=false;
        assert(!Run.CylinderNotice.IsValid() && Device.Starts==Starts);
        for (int I=1;I<=int(E::Bad);++I)
        {
            Run.CylinderSound(E(I));
            assert(Run.VoiceTail.End==((E(I)==E::Kept || E(I)==E::Missed) ? 0.:2.8));
            assert(Device.Playing && !Device.bIsUISound && Run.CylinderNotice.IsValid());
            assert(Device.Wave->Queued==PosadkaCylinder::Foley::Sound(E(I)));
        }
        Run.CylinderSound(E::None);
        assert(!Device.Playing && !Run.CylinderNotice.IsValid() && Device.Starts==Starts+11);
        Run.StopCylinderSound();Run.StopCylinderSound();
        assert(!Run.MasterRequests && !Device.Playing && !Run.CylinderNotice.IsValid() && !Run.VoiceTail.End);
    }
    {
        using P=PosadkaBackwater::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Backwater;
        UAudioComponent Buckle;
        V.Side=V.Pick=1;V.Cut(P::Brace);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.BackwaterSound();Run.BackwaterBelt();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.BackwaterSound();Run.BackwaterBelt();UGameplayStatics::Paused=false;
        assert(!Run.BackwaterNotice.IsValid() && !Run.BackwaterClick.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.BackwaterSound();
            assert(Run.BackwaterNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==V.Audible());
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaBackwater::Foley::Sound(V));
                if (V.Audible()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Brace)
            {
                auto* Main=Device.Wave;
                UGameplayStatics::Output=&Buckle;Run.BackwaterBelt();UGameplayStatics::Output=&Device;
                assert(Run.BackwaterClick.IsValid() && Buckle.Wave->Queued==PosadkaBackwater::Foley::Belt());
                assert(Buckle.Playing && !Buckle.bIsUISound && Main==Device.Wave && Device.Playing);
            }
            if (V.Now==P::Splash) assert(Run.BackwaterClick.IsValid() && Buckle.Playing);
        }
        Run.StopBackwaterSound();Run.StopBackwaterSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests);
        assert(Buckle.Starts==1 && !Buckle.Playing);
        assert(!Run.BackwaterNotice.IsValid() && !Run.BackwaterClick.IsValid());
    }
    {
        namespace X=PosadkaLine;
        using P=X::Beat;
        APosadkaMode Run;
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.LineSound(P::Call,1);Run.LineSignal(3);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.LineSound(P::Call,2);Run.LineSignal(1);UGameplayStatics::Paused=false;
        assert(!Run.LineNotice.IsValid() && Device.Starts==Starts);
        for (auto Part:{P::None,P::Start,P::Highway,P::Yard,P::Garage,P::Lost,P::Call})
        {
            Run.LineSound(Part,3);
            assert(Run.LineNotice.IsValid()==(Part!=P::None));
            assert(Run.VoiceTail.End==X::Parts(Part)*X::SlotSeconds);
            if (Part!=P::None)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(Part));
        }
        assert(Run.VoiceTail.End==12.);
        UAudioComponent GateSound;
        const auto* Queue=Device.Wave;
        UGameplayStatics::Output=&GateSound;
        for (int Kind:{1,2,3,4})
        {
            Run.LineSignal(Kind);
            assert(Run.LineTap.IsValid() && GateSound.Wave->Queued==X::Foley::Signal(Kind));
            assert(GateSound.Playing && !GateSound.bIsUISound && Queue==Device.Wave && Device.Playing);
            assert(Run.VoiceTail.End==12.);
        }
        Run.LineSignal(0);Run.LineSignal(5);
        Run.LineSignal(3);
        const auto* Pair=GateSound.Wave;
        UGameplayStatics::Output=&Device;
        Run.LineSound(P::None,3);
        assert(!Run.LineNotice.IsValid() && !Device.Playing && !Run.VoiceTail.End);
        assert(GateSound.Playing && Run.LineTap.IsValid() && Pair==GateSound.Wave);
        Run.LineSound(P::Lost,3);
        assert(Device.Playing && Pair==GateSound.Wave && GateSound.Playing && Pair->Queued==X::Foley::Signal(3));
        Run.StopLineSound();Run.StopLineSound();
        assert(GateSound.Starts==5 && !GateSound.Playing && !Run.LineTap.IsValid());
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.LineNotice.IsValid());
        assert(!Run.VoiceTail.End);
    }
    {
        APosadkaMode Test;
        const int First=Device.Starts;
        Test.Mode=NM_DedicatedServer;Test.BendSound(1);Test.Mode=0;
        UGameplayStatics::Paused=true;Test.BendSound(2);UGameplayStatics::Paused=false;
        Test.BendSound(0);
        assert(Device.Starts==First && !Test.BendTruck.IsValid() && !Test.BendLatch.IsValid());
        for (int I:{1,2,3,5,4,6})
        {
            Test.BendSound(I);
            assert(Test.BendTruck.IsValid());
            if (I>=3) assert(Test.BendLatch.IsValid());
        }
        Test.StopBendSound();Test.StopBendSound();
        assert(!Test.BendTruck.IsValid() && !Test.BendLatch.IsValid() && Device.Starts==First+6);
    }
    {
        APosadkaMode Run;
        auto& Q=Run.Motel.Terms;
        using S=PosadkaTerms::Scene;
        const int First=Device.Starts;
        Run.BendSound(7);assert(Run.ClashRoad.IsValid());
        Q.Cut(S::Walk);
        Run.Mode=NM_DedicatedServer;Run.TermsSound();Run.Mode=0;
        assert(!Run.ClashRoad.IsValid() && !Run.VoiceTail.End);
        UGameplayStatics::Paused=true;Run.TermsSound();UGameplayStatics::Paused=false;
        assert(Device.Starts==First+1);
        for (int Pick:{0,1,2})
        {
            Q.Cut(Pick ? S::Result:S::Walk);Q.Pick=Pick;
            Run.TermsSound();
            assert(Run.ClashRoad.IsValid() && Device.Playing && Run.VoiceTail.End==7.);
            assert(Device.Wave->Queued.size()==7*96000);
            Q.Cut(S::Offer);Run.TermsSound();
            assert(!Run.ClashRoad.IsValid() && !Run.VoiceTail.End && !Device.Playing);
        }
        assert(Device.Starts==First+4);
    }
    {
        namespace X=PosadkaDesk;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Desk;
        const int Starts=Device.Starts;
        V.Cut(P::Entry);
        UGameplayStatics::Paused=true;Run.DeskSound();UGameplayStatics::Paused=false;
        Run.Mode=NM_DedicatedServer;Run.DeskSound();Run.Mode=0;
        assert(!Run.DeskNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.CopyHeld=V.Called=true;V.Cut(P(I));
            if (V.Now>=P::Answer) V.Pick=3;
            Run.DeskSound();
            assert(Run.DeskNotice.IsValid()==V.HasSound());
            assert(Run.VoiceTail.End==V.Parts()*X::Seconds);
            if (!V.HasSound()) continue;
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
            if (V.Waiting())
            {
                V.T=V.Clock=X::Take::WashSeconds;
                Run.DeskSound();
                assert(!Run.VoiceTail.End && Device.Wave->Queued==X::Foley::Sound(V));
            }
        }
        Run.StopDeskSound();Run.StopDeskSound();
        assert(Device.Starts==Starts+10 && !Device.Playing && !Run.MasterRequests && !Run.DeskNotice.IsValid());
    }
    {
        namespace X=PosadkaPardon;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Pardon;
        V.Rescue=3;V.Cut(P::Call);
        const int Starts=Device.Starts;
        UGameplayStatics::Paused=true;Run.PardonSound();UGameplayStatics::Paused=false;
        assert(!Run.PardonNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));V.Clock=0.;
            if (V.Now>=P::Message) V.Pick=1;
            V.Heard=V.Now>=P::Clue;
            Run.PardonSound();
            assert(Run.PardonNotice.IsValid()==V.HasSound());
            assert(*std::max_element(V.Peaks.begin(),V.Peaks.end())==(V.Now==P::Scan ? 1.f:0.f));
            assert(Run.VoiceTail.End==V.Parts()*X::Seconds);
            if (!V.HasSound()) continue;
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
            if (V.Waiting())
            {
                V.T=V.Clock=X::Take::WashSeconds;
                Run.PardonSound();
                assert(!Run.VoiceTail.End && Device.Wave->Queued==X::Foley::Sound(V));
            }
        }
        Run.StopPardonSound();Run.StopPardonSound();
        assert(Device.Starts==Starts+15 && !Device.Playing && !Run.MasterRequests && !Run.PardonNotice.IsValid());
        Run.Mode=NM_DedicatedServer;Run.OfferPlayback();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.OfferPlayback();UGameplayStatics::Paused=false;
        Run.OfferPlayback();
        assert(Device.Starts==Starts+16 && Run.PardonNotice.IsValid() && !Device.bIsUISound && !Run.VoiceTail.End);
        assert(Device.Wave->Queued.size()==9*2*48000);
        for (int Rescue=1;Rescue<=4;++Rescue)
        {
            V.Rescue=Rescue;V.Cut(P::Call);
            const auto All=X::Foley::Sound(V);
            assert(std::equal(Device.Wave->Queued.begin(),Device.Wave->Queued.end(),All.begin()+9*2*48000,All.end()));
        }
        Run.StopPardonSound();
    }
    {
        namespace X=PosadkaLanding;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Landing;
        V.Signal=3;V.Cut(P::Entry);
        const int Starts=Device.Starts;
        UGameplayStatics::Paused=true;Run.LandingSound();UGameplayStatics::Paused=false;
        assert(!Run.LandingNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));V.Clock=0.;
            if (V.Now>=P::Aim) V.Pick=3;
            Run.LandingSound();
            assert(Run.LandingNotice.IsValid()==V.HasSound());
            assert(Run.VoiceTail.End==V.Parts()*X::Seconds);
            if (!V.HasSound()) continue;
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
            if (V.Waiting())
            {
                V.T=V.Clock=X::Take::WashSeconds;
                Run.LandingSound();
                assert(!Run.VoiceTail.End && Device.Wave->Queued==X::Foley::Sound(V));
            }
        }
        Run.StopLandingSound();Run.StopLandingSound();
        assert(Device.Starts==Starts+14 && !Device.Playing && !Run.MasterRequests && !Run.LandingNotice.IsValid());
    }
    {
        namespace X=PosadkaRotor;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Radio;
        auto& V=Run.Motel.Rotor;
        V.Signal=3;V.Cut(P::Call);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.RotorSound();Run.RotorCue();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.RotorSound();Run.RotorCue();UGameplayStatics::Paused=false;
        assert(!Run.RotorNotice.IsValid() && !Run.RotorEcho.IsValid() && Device.Starts==Starts);
        for (bool Smooth:{false,true})
        {
            for (int I=0;I<=int(P::Review);++I)
            {
                V.Cut(P(I));V.Clock=0.;
                if (V.Now==P::Call) V.Smooth=Smooth;
                if (V.Now==P::After) V.Pick=Smooth ? 1:2;
                Run.RotorSound();
                assert(Run.RotorNotice.IsValid()==V.HasSound() && !Run.RotorEcho.IsValid() && !Radio.Playing);
                assert(Run.VoiceTail.End==V.Parts()*X::Seconds);
                if (!V.HasSound()) continue;
                const auto* Main=Device.Wave;
                assert(Device.Playing && !Device.bIsUISound && Main->Queued==X::Foley::Sound(V));
                const int Count=Radio.Starts;
                UGameplayStatics::Output=&Radio;Run.RotorCue();UGameplayStatics::Output=&Device;
                assert(Main==Device.Wave && Device.Playing && Run.VoiceTail.End==V.Parts()*X::Seconds);
                assert(Radio.Starts==Count+int(V.Now==P::Call));
                if (V.Now==P::Call)
                {
                    assert(Run.RotorEcho.IsValid() && Radio.Playing && !Radio.bIsUISound);
                    assert(Radio.Wave->Queued==X::Foley::Response(Smooth));
                }
                if (V.Waiting())
                {
                    V.T=V.Clock=X::Take::WashSeconds;
                    Run.RotorSound();
                    assert(Main->Queued!=Device.Wave->Queued && Device.Wave->Queued==X::Foley::Sound(V));
                    assert(!Run.VoiceTail.End);
                }
            }
        }
        Run.StopRotorSound();Run.StopRotorSound();
        assert(Device.Starts==Starts+22 && !Device.Playing && !Run.MasterRequests && !Run.RotorNotice.IsValid());
        assert(Radio.Starts==2 && !Radio.Playing && !Run.RotorEcho.IsValid());
    }
    {
        namespace X=PosadkaRocco;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Effect;
        auto& V=Run.Motel.Rocco;
        V.Signal=7;V.Pick=3;V.Cut(P::Listen);V.Hit=2.6;
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.RoccoSound();Run.RoccoCue(1);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.RoccoSound();Run.RoccoCue(1);UGameplayStatics::Paused=false;
        assert(!Run.RoccoNotice.IsValid() && !Run.RoccoEcho.IsValid() && Device.Starts==Starts);
        for (int Pick:{1,2,3})
        {
            V.Pick=Pick;
            for (int I=0;I<=int(P::Review);++I)
            {
                V.Cut(P(I));Run.RoccoSound();
                assert(Run.RoccoNotice.IsValid()==V.HasSound());
                assert(!Run.RoccoEcho.IsValid() && !Effect.Playing);
                assert(Run.VoiceTail.End==V.Parts()*X::Seconds);
                if (!V.HasSound()) continue;
                const auto* Main=Device.Wave;
                assert(Device.Playing && !Device.bIsUISound && Main->Queued==X::Foley::Sound(V));
                UGameplayStatics::Output=&Effect;
                const int Count=Effect.Starts;
                Run.RoccoCue(1);Run.RoccoCue(2);
                assert(Effect.Starts==Count);
                if (V.Now==P::Listen)
                {
                    for (int N=1;N<=(V.Pair() ? 2:1);++N)
                    {
                        V.T=N==1 ? 2.6:3.7;
                        V.Advance(1./60.,0,true);
                        Run.RoccoCue(N);
                        assert(Run.RoccoEcho.IsValid() && Effect.Playing && !Effect.bIsUISound);
                        assert(Effect.Starts==Count+N && Effect.Wave->Queued==X::Foley::Response(Pick,N));
                        assert(Main==Device.Wave && Device.Playing && !Run.VoiceTail.End);
                    }
                    assert(V.Matched && Main->Queued==X::Foley::Sound(V));
                }
                UGameplayStatics::Output=&Device;
            }
        }
        Run.StopRoccoSound();Run.StopRoccoSound();
        assert(Device.Starts==Starts+18 && !Device.Playing && !Run.MasterRequests && !Run.RoccoNotice.IsValid());
        assert(Effect.Starts==4 && Effect.Fades==1 && !Effect.Playing && !Run.RoccoEcho.IsValid());
    }
    {
        namespace X=PosadkaRoof;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Hatch;
        auto& V=Run.Motel.Roof;
        V.Pick=3;V.Signal=1;V.Matched=true;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.RoofSound();Run.RoofClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.RoofSound();Run.RoofClick();UGameplayStatics::Paused=false;
        assert(!Run.RoofNotice.IsValid() && !Run.RoofEcho.IsValid() && Device.Starts==Starts);
        V.Matched=false;
        const auto Start=[&]()
        {
            if (V.Now==P::Listen) UGameplayStatics::Following=&Hatch;
            Run.RoofSound();
            assert(!UGameplayStatics::Following);
            UGameplayStatics::Output=&Device;
            assert(Run.RoofNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Hatch.Playing && !Hatch.bIsUISound && Run.RoofEcho.IsValid());
                assert(Hatch.Wave->Queued==X::Foley::Latch() && Device.Wave->Queued.size()==5400*96);
            }
            else assert(!Run.RoofEcho.IsValid() && !Hatch.Playing);
        };
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Start();
            if (V.Now==P::Listen) for (double T:{3.,3.7})
            {
                V.T=T;V.Advance(1./60.,0,true);
                assert(V.Hit==T && V.Matched==(T>3.) && V.Now==P::Listen);
                const auto* Main=Device.Wave;
                UGameplayStatics::Output=&Hatch;Run.RoofClick();UGameplayStatics::Output=&Device;
                assert(Hatch.Playing && !Run.VoiceTail.End);
                if (V.Matched) assert(Hatch.Wave->Queued==X::Foley::Click());
                else assert(Hatch.Wave->Queued==X::Foley::Latch() && !Hatch.Fades);
                assert(Main==Device.Wave && Device.Playing && Main->Queued==X::Foley::Sound(V));
                if (!V.Matched)
                {
                    V.Advance(1./60.,0,false,true);
                    assert(!V.T && V.Hit<0. && V.Retried);
                    Start();
                }
            }
        }
        Run.StopRoofSound();Run.StopRoofSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.RoofNotice.IsValid());
        assert(Hatch.Starts==3 && Hatch.Fades==1 && !Hatch.Playing && !Run.RoofEcho.IsValid());
    }
    {
        namespace X=PosadkaGrace;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Deck;
        auto& V=Run.Motel.Grace;
        V.Pick=1;V.Signal=3;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.GraceSound();Run.GraceClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.GraceSound();Run.GraceClick();UGameplayStatics::Paused=false;
        assert(!Run.GraceNotice.IsValid() && !Run.GraceEcho.IsValid() && Device.Starts==Starts);
        const auto Start=[&]()
        {
            if (V.Now==P::Listen) UGameplayStatics::Following=&Deck;
            Run.GraceSound();
            assert(!UGameplayStatics::Following);
            UGameplayStatics::Output=&Device;
            assert(Run.GraceNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Deck.Playing && !Deck.bIsUISound && Run.GraceEcho.IsValid());
                assert(Deck.Wave->Queued==X::Foley::Reels(V.Pick) && Device.Wave->Queued.size()==5400*96);
            }
            else assert(!Run.GraceEcho.IsValid() && !Deck.Playing);
        };
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Start();
            if (V.Now==P::Listen) for (double T:{3.,3.8})
            {
                V.T=T;V.Advance(1./60.,0,true);
                assert(V.Hit==T && V.Matched==(T>3.) && V.Now==P::Listen);
                const auto* Main=Device.Wave;
                UGameplayStatics::Output=&Deck;Run.GraceClick();UGameplayStatics::Output=&Device;
                assert(Deck.Wave->Queued==X::Foley::Click() && Deck.Playing && !Run.VoiceTail.End);
                assert(Main==Device.Wave && Device.Playing && Main->Queued==X::Foley::Sound(V));
                if (!V.Matched)
                {
                    V.Advance(1./60.,0,false,true);
                    assert(!V.T && V.Hit<0. && V.Retried);
                    Start();
                }
            }
        }
        Run.StopGraceSound();Run.StopGraceSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.GraceNotice.IsValid());
        assert(Deck.Starts==4 && Deck.Fades==2 && !Deck.Playing && !Run.GraceEcho.IsValid());
    }
    {
        namespace X=PosadkaPrice;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Switch;
        auto& V=Run.Motel.Price;
        V.Pick=1;V.Signal=2;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.PriceSound();Run.PriceClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.PriceSound();Run.PriceClick();UGameplayStatics::Paused=false;
        assert(!Run.PriceNotice.IsValid() && !Run.PriceEcho.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.PriceSound();
            assert(Run.PriceNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Device.Wave->Queued.size()==5400*96);
                V.T=3.45;V.Advance(1./60.,0,true);
                assert(V.Matched && V.Now==P(I) && Device.Wave->Queued==X::Foley::Sound(V));
                assert(V.Hit==3.45);
                const auto* Main=Device.Wave;
                UGameplayStatics::Output=&Switch;Run.PriceClick();UGameplayStatics::Output=&Device;
                assert(Run.PriceEcho.IsValid() && Switch.Wave->Queued==X::Foley::Click());
                assert(Switch.Playing && !Switch.bIsUISound && Main==Device.Wave && Device.Playing);
                assert(!Run.VoiceTail.End);
            }
        }
        Run.StopPriceSound();Run.StopPriceSound();
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.MasterRequests && !Run.PriceNotice.IsValid());
        assert(Switch.Starts==1 && !Switch.Playing && !Run.PriceEcho.IsValid());
    }
    {
        namespace X=PosadkaWharf;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Cloth;
        auto& V=Run.Motel.Wharf;
        V.Pick=3;V.Tape=true;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.WharfSound();Run.WharfClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.WharfSound();Run.WharfClick();UGameplayStatics::Paused=false;
        assert(!Run.WharfNotice.IsValid() && !Run.WharfEcho.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.WharfSound();
            assert(Run.WharfNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Device.Wave->Queued.size()==5400*96);
                V.T=1.2;V.Advance(1./60.,0,false,true);
                assert(V.Passed && !V.Matched);
                V.T=3.1;V.Advance(1./60.,0,true);
                assert(V.Matched && V.Now==P(I) && Device.Wave->Queued==X::Foley::Sound(V));
                assert(V.Hit==3.1);
                const auto* Main=Device.Wave;
                UGameplayStatics::Output=&Cloth;Run.WharfClick();UGameplayStatics::Output=&Device;
                assert(Run.WharfEcho.IsValid() && Cloth.Wave->Queued==X::Foley::Click());
                assert(Cloth.Playing && !Cloth.bIsUISound && Main==Device.Wave && Device.Playing);
                assert(!Run.VoiceTail.End);
            }
        }
        Run.StopWharfSound();Run.StopWharfSound();
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.MasterRequests && !Run.WharfNotice.IsValid());
        assert(Cloth.Starts==1 && !Cloth.Playing && !Run.WharfEcho.IsValid());
    }
    {
        namespace X=PosadkaGift;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Button;
        auto& V=Run.Motel.Gift;
        V.Pick=3;V.Tape=true;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.GiftSound();Run.GiftClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.GiftSound();Run.GiftClick();UGameplayStatics::Paused=false;
        assert(!Run.GiftNotice.IsValid() && !Run.GiftEcho.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.GiftSound();
            assert(Run.GiftNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Device.Wave->Queued.size()==5400*96);
                V.T=3.8;V.Advance(1./60.,0,true);
                assert(V.Matched && V.Now==P(I) && Device.Wave->Queued==X::Foley::Sound(V));
                assert(V.Hit==3.8);
                const auto* Main=Device.Wave;
                UGameplayStatics::Output=&Button;Run.GiftClick();UGameplayStatics::Output=&Device;
                assert(Run.GiftEcho.IsValid() && Button.Wave->Queued==X::Foley::Click());
                assert(Button.Playing && !Button.bIsUISound && Main==Device.Wave && Device.Playing);
                assert(!Run.VoiceTail.End);
            }
        }
        Run.StopGiftSound();Run.StopGiftSound();
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.MasterRequests && !Run.GiftNotice.IsValid());
        assert(Button.Starts==1 && !Button.Playing && !Run.GiftEcho.IsValid());
    }
    {
        namespace X=PosadkaReel;
        using P=X::Phase;
        APosadkaMode Run;
        UAudioComponent Camera;
        auto& V=Run.Motel.Reel;
        V.Pick=3;V.Stub=true;V.Cut(P::Flash);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.ReelSound();Run.ReelClick();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.ReelSound();Run.ReelClick();UGameplayStatics::Paused=false;
        assert(!Run.ReelNotice.IsValid() && !Run.ReelSnap.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.ReelSound();
            assert(Run.ReelNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Search || V.Now==P::Flash)
            {
                assert(Device.Wave->Queued.size()==3600*96);
                V.T=1.5;V.Advance(1./60.,0,true);
                assert(V.Caught && V.Now==P(I) && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Now==P::Flash)
                {
                    assert(V.Shot);
                    const auto* Main=Device.Wave;
                    UGameplayStatics::Output=&Camera;Run.ReelClick();UGameplayStatics::Output=&Device;
                    assert(Run.ReelSnap.IsValid() && Camera.Wave->Queued==X::Foley::Click());
                    assert(Camera.Playing && !Camera.bIsUISound && Main==Device.Wave && Device.Playing);
                    assert(!Run.VoiceTail.End);
                }
            }
        }
        Run.StopReelSound();Run.StopReelSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.ReelNotice.IsValid());
        assert(Camera.Starts==1 && !Camera.Playing && !Run.ReelSnap.IsValid());
    }
    {
        namespace X=PosadkaHalt;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Halt;
        V.Pick=3;V.Called=true;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.HaltSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.HaltSound();UGameplayStatics::Paused=false;
        assert(!Run.HaltNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.HaltSound();
            assert(Run.HaltNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Lift)
            {
                assert(Device.Wave->Queued.size()==3600*96);
                V.T=1.5;V.Advance(1./60.,0,true);
                assert(V.Caught && V.Now==P::Lift && Device.Wave->Queued==X::Foley::Sound(V));
            }
        }
        Run.StopHaltSound();Run.StopHaltSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.HaltNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Pick=1;V.Done=true;V.Cut(P::Source);
            Run.HaltSound();
            auto Expected=X::Foley::Sound(V);
            assert(Expected.size()==9000*96 && !Run.VoiceTail.End);
            for (int I=0;I<9*Hz;++I)
            {
                const float Dt=Run.VoiceTail.Step(V.T,1.f/Hz);
                assert(Dt==1.f/Hz);
                V.Advance(Dt,0,false);
            }
            assert(V.Now==P::Listen && V.T<.000001);
            const auto Rest=X::Foley::Sound(V);
            assert(Rest.size()==6500*96);
            Expected.insert(Expected.end(),Rest.begin(),Rest.end());
            assert(Device.Playing && Device.Wave->Queued==Expected);
            Run.StopHaltSound();
            assert(!Device.Playing && !Run.HaltNotice.IsValid());
        }
        V.Cut(P::Source);V.T=8.99;V.Advance(.041,0,false);
        assert(V.Now==P::Listen && std::abs(V.T-.031)<1.e-6);
    }
    {
        namespace X=PosadkaSpool;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Spool;
        V.Pick=3;V.Engineer=true;V.Cut(P::Listen);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.SpoolSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.SpoolSound();UGameplayStatics::Paused=false;
        assert(!Run.SpoolNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.SpoolSound();
            assert(Run.SpoolNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                assert(Device.Wave->Queued.size()==4000*96);
                V.T=1.5;V.Advance(1./60.,0,true);
                assert(V.Caught && V.Now==P::Listen && Device.Wave->Queued==X::Foley::Sound(V));
            }
        }
        Run.StopSpoolSound();Run.StopSpoolSound();
        Run.Mode=NM_DedicatedServer;Run.SpoolKnockSound(1);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.SpoolKnockSound(1);UGameplayStatics::Paused=false;
        Run.SpoolKnockSound(0);
        assert(!Run.SpoolNotice.IsValid() && Device.Starts==Starts+6);
        for (int CueIndex:{1,2,3,4})
        {
            Run.SpoolKnockSound(CueIndex);
            assert(Run.SpoolNotice.IsValid() && Device.Playing && !Device.bIsUISound && !Run.VoiceTail.End);
            assert(Device.Wave->Queued==X::Foley::Knock(CueIndex));
            const double Length=double(Device.Wave->Queued.size())/96000.;
            assert(std::abs(Device.Duration-Length-PosadkaPlayout::Margin)<1.e-6);
            const int Count=Device.Starts;
            Run.SpoolKnockSound(5);
            assert(Device.Starts==Count && Run.SpoolNotice.IsValid() && Device.Playing);
        }
        Run.StopSpoolSound();Run.StopSpoolSound();
        assert(Device.Starts==Starts+10 && !Device.Playing && !Run.MasterRequests && !Run.SpoolNotice.IsValid());
    }
    {
        namespace X=PosadkaLot;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Lot;
        V.Pick=2;V.Cut(P::Buzz);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.LotSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.LotSound();UGameplayStatics::Paused=false;
        assert(!Run.LotNotice.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.LotSound();
            assert(Run.LotNotice.IsValid()==V.HasSound());
            if (V.HasSound()) assert(Device.Gain==1.f);
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0 && V.Now!=P::Buzz));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts() && V.Now!=P::Buzz) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Buzz)
            {
                const int Count=Device.Starts;
                V.T=1.25;V.Advance(1./60.,0,true);
                assert(V.Muted);
                Run.LotGain(.04f);
                assert(Device.Gain==.04f && Device.Starts==Count);
            }
        }
        Run.LotCompareSound();
        assert(Run.LotNotice.IsValid() && !Run.VoiceTail.End && !Device.bIsUISound);
        assert(Device.Wave->Queued==X::Dialogue::Compare() && Device.Wave->Queued.size()==4000*96);
        Run.StopLotSound();Run.StopLotSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests && !Run.LotNotice.IsValid());
    }
    {
        namespace X=PosadkaSilence;
        using P=X::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Silence;
        UAudioComponent Error;
        V.Pick=2;V.Cut(P::Quiet);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.SilenceSound();Run.SilenceReject();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.SilenceSound();Run.SilenceReject();UGameplayStatics::Paused=false;
        assert(!Run.SilenceNotice.IsValid() && !Run.SilenceClick.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.SilenceSound();
            assert(Run.SilenceNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==(V.Parts()>0));
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==X::Foley::Sound(V));
                if (V.Parts()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Listen)
            {
                UGameplayStatics::Output=&Error;
                Run.SilenceReject();
                assert(Run.SilenceClick.IsValid() && Error.Wave->Queued==X::Foley::Reject());
                assert(Error.Playing && !Error.bIsUISound && Device.Playing);
                UGameplayStatics::Output=&Device;
                V.Advance(.05,V.Motor,false);
                const int Count=Device.Starts;
                for (int J=0;J<17;++J)
                {
                    const auto Prev=Device.Gain;
                    V.Advance(.05,0,true);
                    Run.SilenceGain(V.Gain());
                    assert(Device.Gain>0.f && Device.Gain<Prev);
                }
                assert(Device.Starts==Count);
                Run.SilenceGain(1.f);
            }
        }
        Run.StopSilenceSound();Run.StopSilenceSound();
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.MasterRequests);
        assert(!Error.Playing && !Run.SilenceNotice.IsValid() && !Run.SilenceClick.IsValid());
    }
    {
        using P=PosadkaPier::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Pier;
        UAudioComponent Water;
        V.Hurt=true;V.Pick=1;V.Cut(P::Grip);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.PierSound();Run.PierWater(false);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.PierSound();Run.PierWater(false);UGameplayStatics::Paused=false;
        assert(!Run.PierNotice.IsValid() && !Run.PierClick.IsValid() && Device.Starts==Starts);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.PierSound();
            assert(Run.PierNotice.IsValid()==V.HasSound());
            assert((Run.VoiceTail.End>0.)==V.Audible());
            if (V.HasSound())
            {
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaPier::Foley::Sound(V));
                if (V.Audible()) assert(Run.VoiceTail.End==double(Device.Wave->Queued.size())/96000.);
            }
            if (V.Now==P::Cast)
            {
                UGameplayStatics::Output=&Water;
                Run.PierWater(false);
                assert(Run.PierClick.IsValid() && Water.Wave->Queued==PosadkaPier::Foley::Throw());
                Run.PierWater(true);
                assert(Run.PierClick.IsValid() && Water.Wave->Queued==PosadkaPier::Foley::Splash());
                assert(Water.Playing && !Water.bIsUISound && Device.Playing);
                UGameplayStatics::Output=&Device;
            }
            if (V.Now==P::Grip) assert(Run.PierClick.IsValid() && Water.Playing);
        }
        Run.StopPierSound();Run.StopPierSound();
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.MasterRequests);
        assert(Water.Starts==2 && !Water.Playing);
        assert(!Run.PierNotice.IsValid() && !Run.PierClick.IsValid());
    }
    {
        using P=PosadkaApron::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Apron;
        V.Pick=V.Mute=V.Side=1;V.Cut(P::Signal);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.ApronSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.ApronSound();UGameplayStatics::Paused=false;
        assert(!Run.ApronNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            const int Before=Run.MasterRequests;
            V.Cut(P(I));Run.ApronSound();
            assert(Run.ApronNotice.IsValid()==V.HasSound());
            assert(Run.MasterRequests==Before+int(V.Now==P::Signal));
            if (V.HasSound())
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaApron::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.ApronNotice.IsValid());
        for (int Hz:{30,60,120}) for (bool Press:{false,true})
        {
            V={};V.Cut(P::Standby);
            V.Advance(1./Hz,0,true);
            Run.ApronSound();
            const int Before=Run.MasterRequests,PreviousFades=Device.Fades;
            for (int I=0;V.Now==P::Signal && I<3*Hz;++I)
                V.Advance(1./Hz,0,Press && I==Hz);
            assert(V.Now==P::Cut && V.Mute==(Press ? 1:2));
            Run.ApronSound();
            // Очередь сигнала сменяется дорожкой нажатия без удвоения,
            // нового запроса мастера или проигрывания с начала.
            assert((V.RunoutSeconds>0.)==Press);
            if (Press)
            {
                assert(PosadkaApron::Foley::Runout(V));
                V.RunoutSeconds=0.; // Повторный вход из сохранения.
                Run.ApronSound();
                assert(!PosadkaApron::Foley::Runout(V));
            }
            assert(Device.Fades==PreviousFades && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaApron::Foley::Sound(V) && Run.MasterRequests==Before);
            Run.StopApronSound();Run.StopApronSound();
            assert(!Device.Playing && !Run.ApronNotice.IsValid());
        }
    }
    {
        using P=PosadkaCargo::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Cargo;
        V.Pick=V.Strap=V.Side=1;V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.CargoSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.CargoSound();UGameplayStatics::Paused=false;
        assert(!Run.CargoNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.CargoSound();
            const bool Queued=V.Parts() || V.Now==P::Call || V.Now==P::Latch;
            assert(Run.CargoNotice.IsValid()==Queued);
            if (Queued)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaCargo::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.CargoNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Strap=1;V.Mask=3;V.Cut(P::Call);
            Run.CargoSound();
            const int BeforeSwitch=Device.Fades;
            for (int I=0;I<4*Hz/5;++I) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);
            assert(V.Now==P::After && V.Pick==1);
            Run.CargoSound();
            assert(Device.Fades==BeforeSwitch+1 && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaCargo::Foley::Sound(V));
            Run.StopCargoSound();Run.StopCargoSound();
            assert(!Device.Playing && !Run.CargoNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaRelay::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Relay;
        V.Pick=V.Band=V.Code=1;V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.RelaySound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.RelaySound();UGameplayStatics::Paused=false;
        assert(!Run.RelayNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.RelaySound();
            const bool Queued=V.Parts() || V.Now==P::Listen;
            assert(Run.RelayNotice.IsValid()==Queued);
            if (Queued)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaRelay::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+5 && !Device.Playing && !Run.RelayNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Band=V.Code=1;V.Cut(P::Listen);
            Run.RelaySound();
            const int BeforeSwitch=Device.Fades;
            for (int I=0;I<17*Hz/10;++I) V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,0,true);
            assert(V.Now==P::Find);
            Run.RelaySound();
            assert(Device.Fades==BeforeSwitch+1 && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaRelay::Foley::Sound(V));
            Run.StopRelaySound();Run.StopRelaySound();
            assert(!Device.Playing && !Run.RelayNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaMidnight::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Midnight;
        V.Pick=V.Sent=V.Item=1;V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.MidnightSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.MidnightSound();UGameplayStatics::Paused=false;
        assert(!Run.MidnightNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.MidnightSound();
            const bool Queued=V.Parts() || V.Now==P::Count;
            assert(Run.MidnightNotice.IsValid()==Queued);
            if (Queued)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaMidnight::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.MidnightNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Tsarev=true;V.Pick=1;V.Cut(P::Count);
            Run.MidnightSound();
            const int BeforeSwitch=Device.Fades;
            V.Advance(1./Hz,0,false,true);
            assert(V.Now==P::Broadcast && V.Sent==3);
            Run.MidnightSound();
            assert(Device.Fades==BeforeSwitch+1 && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaMidnight::Foley::Sound(V));
            Run.StopMidnightSound();Run.StopMidnightSound();
            assert(!Device.Playing && !Run.MidnightNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaAirlift::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Airlift;
        V.Pick=1;V.Cut(P::Board);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.AirliftSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.AirliftSound();UGameplayStatics::Paused=false;
        assert(!Run.AirliftNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.AirliftSound();
            const bool Queued=V.Parts() || V.Now==P::Sweep;
            assert(Run.AirliftNotice.IsValid()==Queued);
            if (Queued)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaAirlift::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.AirliftNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Cut(P::Sweep);V.Code=2;
            Run.AirliftSound();
            const int BeforeSwitch=Device.Fades;
            V.Advance(1./Hz,0,true);
            assert(V.Now==P::Miss);
            Run.AirliftSound();
            assert(Device.Fades==BeforeSwitch+1 && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaAirlift::Foley::Sound(V));
            Run.StopAirliftSound();Run.StopAirliftSound();
            assert(!Device.Playing && !Run.AirliftNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaLeft::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Left;
        V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.LeftSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.LeftSound();UGameplayStatics::Paused=false;
        assert(!Run.LeftNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int Pick:{1,2,3})
        {
            V.Pick=Pick;V.Bell=Pick==3;V.Playing=V.Match;
            for (int I=0;I<=int(P::Review);++I)
            {
                const auto Stage=P(I);
                if (Pick==2 && Stage==P::Beat) continue;
                V.Cut(Stage);
                const int Loads=Run.MasterRequests;
                Run.LeftSound();
                const bool Queued=V.Parts() || Stage==P::Beat;
                assert(Run.LeftNotice.IsValid()==Queued);
                assert(Run.MasterRequests==Loads+int(Pick!=2 && (Stage==P::Verse || Stage==P::Beat)));
                if (Queued) assert(Device.Playing && !Device.bIsUISound &&
                    Device.Wave->Queued==PosadkaLeft::Foley::Sound(V));
                else assert(!Device.Playing);
            }
        }
        assert(Device.Starts==Starts+14 && !Run.LeftNotice.IsValid() && Run.MasterRequests==4);
        for (int Hz:{30,60,120})
        {
            V={};V.Pick=1;V.Cut(P::Beat);
            Run.LeftSound();
            const auto Original=Device.Wave->Queued;
            const int PriorFades=Device.Fades;
            for (int I=0;I<12*Hz/5;++I) V.Advance(1./Hz,0,false);
            assert(V.Missed && V.Now==P::Beat && V.T==0.);
            Run.LeftSound();
            assert(Device.Fades==PriorFades+1 && Device.Wave->Queued==Original);
            Run.StopLeftSound();Run.StopLeftSound();
            assert(!Run.LeftNotice.IsValid() && !Device.Playing);
        }
    }
    {
        using P=PosadkaMeet::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Meet;
        V.Pick=1;V.Error=1;
        V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.MeetSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.MeetSound();UGameplayStatics::Paused=false;
        assert(!Run.MeetNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.MeetSound();
            assert(Run.MeetNotice.IsValid()==bool(V.Parts()));
            if (V.Parts())
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaMeet::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+5 && !Device.Playing && !Run.MeetNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Cut(P::Dial);
            V.Advance(1./Hz,1,false);
            Run.MeetSound();
            assert(Run.MeetNotice.IsValid() && Device.Wave->Queued==PosadkaMeet::Foley::Sound(V));
            const int BeforeSwitch=Device.Fades;
            V.Advance(1./Hz,0,false);
            V.Advance(1./Hz,2,false);
            Run.MeetSound();
            assert(Device.Fades==BeforeSwitch+1 && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaMeet::Foley::Sound(V));
            Run.StopMeetSound();Run.StopMeetSound();
            assert(!Device.Playing && !Run.MeetNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaScore::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Score;
        V.Pick=2;
        V.Cut(P::Sweep);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.ScoreSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.ScoreSound();UGameplayStatics::Paused=false;
        assert(!Run.ScoreNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.ScoreSound();
            const bool Has=V.Parts() || V.Now==P::Sweep;
            assert(Run.ScoreNotice.IsValid()==Has);
            if (Has)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaScore::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.ScoreNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Cut(P::Sweep);
            Run.ScoreSound();
            const int BeforeSwitch=Device.Fades;
            V.T=2.4-1./Hz;
            V.Advance(1./Hz,0,true);
            assert(V.Hit);
            Run.ScoreSound();
            const auto Full=PosadkaScore::Foley::Sound(V);
            const auto& Tail=Device.Wave->Queued;
            const auto Offset=2*std::llround(V.T*48000.);
            assert(Tail.size()+Offset==Full.size() && Device.Fades==BeforeSwitch+1);
            assert(!Tail[0] && !Tail[1] && !Device.bIsUISound && Device.Playing);
            assert(std::equal(Tail.begin()+768,Tail.end(),Full.begin()+Offset+768));
            Run.StopScoreSound();Run.StopScoreSound();
            assert(!Device.Playing && !Run.ScoreNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaHeir::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Heir;
        V.Pick=2;
        V.Cut(P::Play);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.HeirSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.HeirSound();UGameplayStatics::Paused=false;
        assert(!Run.HeirNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.HeirSound();
            const bool Has=V.Parts() || V.Now==P::Play;
            assert(Run.HeirNotice.IsValid()==Has);
            if (Has)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaHeir::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+6 && !Device.Playing && !Run.HeirNotice.IsValid());
        for (int Hz:{30,60,120})
        {
            V={};V.Cut(P::Play);
            Run.HeirSound();
            const int BeforeSwitch=Device.Fades;
            V.T=2.4-1./Hz;
            V.Advance(1./Hz,0,true);
            assert(V.Hit);
            Run.HeirSound();
            const auto Full=PosadkaHeir::Foley::Sound(V);
            const auto& Tail=Device.Wave->Queued;
            const auto Offset=2*std::llround(V.T*48000.);
            assert(Tail.size()+Offset==Full.size() && Device.Fades==BeforeSwitch+1);
            assert(!Tail[0] && !Tail[1] && !Device.bIsUISound && Device.Playing);
            assert(std::equal(Tail.begin()+768,Tail.end(),Full.begin()+Offset+768));
            Run.StopHeirSound();Run.StopHeirSound();
            assert(!Device.Playing && !Run.HeirNotice.IsValid() && !Run.MasterRequests);
        }
    }
    {
        using P=PosadkaCinema::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Cinema;
        V.Pick=2;
        V.Cut(P::Play);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.CinemaSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.CinemaSound();UGameplayStatics::Paused=false;
        assert(!Run.CinemaNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.CinemaSound();
            assert(Run.CinemaNotice.IsValid()==(V.Parts()!=0));
            if (V.Parts())
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaCinema::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+5 && !Device.Playing && !Run.CinemaNotice.IsValid() && Run.MasterRequests==1);
        for (bool Friend:{false,true}) for (int Seen:{0,1}) for (int Hz:{30,60,120})
        {
            V={};V.Friend=Friend;V.Seen=Seen;V.Cut(P::Play);
            const int Requests=Run.MasterRequests;
            Run.CinemaSound();
            const int BeforeSwitch=Device.Fades;
            V.T=V.Beat()-1./Hz;
            V.Advance(1./Hz,0,true);
            assert(V.Hit);
            Run.CinemaSound();
            const auto Full=PosadkaCinema::Foley::Sound(V);
            const auto& Tail=Device.Wave->Queued;
            const auto Offset=2*std::llround(V.T*48000.);
            assert(Tail.size()+Offset==Full.size() && Device.Fades==BeforeSwitch+1);
            assert(!Tail[0] && !Tail[1] && !Device.bIsUISound && Device.Playing);
            assert(std::equal(Tail.begin()+768,Tail.end(),Full.begin()+Offset+768));
            assert(Run.MasterRequests==Requests+int(!Friend || !Seen));
            Run.StopCinemaSound();Run.StopCinemaSound();
            assert(!Device.Playing && !Run.CinemaNotice.IsValid());
        }
    }
    {
        using P=PosadkaSolo::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Solo;
        V.Pick=3;V.Stub=V.Told=true;
        V.Cut(P::Live);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.SoloSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.SoloSound();UGameplayStatics::Paused=false;
        assert(!Run.SoloNotice.IsValid() && Device.Starts==Starts && !Run.MasterRequests);
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.SoloSound();
            const bool Has=V.Audible() || V.Now==P::Live;
            assert(Run.SoloNotice.IsValid()==Has);
            assert(Run.MasterRequests==int(I>=int(P::Live)));
            if (Has)
                assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaSolo::Foley::Sound(V));
        }
        assert(Device.Starts==Starts+7 && !Device.Playing && !Run.SoloNotice.IsValid());
        V.Cut(P::Live);Run.SoloSound();
        Run.StopSoloSound();Run.StopSoloSound();
        assert(Run.MasterRequests==2 && !Device.Playing && !Run.SoloNotice.IsValid());
    }
    {
        using P=PosadkaTour::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Tour;
        V.Cut(P::Entry);
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.TourSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.TourSound();UGameplayStatics::Paused=false;
        assert(!Run.TourNotice.IsValid() && Device.Starts==Starts);
        int Heard=0;
        for (int I=0;I<=int(P::Review);++I)
        {
            V.Cut(P(I));Run.TourSound();
            const bool Has=V.Audible() || V.Now==P::Stamp;
            assert(Run.TourNotice.IsValid()==Has);
            if (!Has) continue;
            ++Heard;
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaTour::Foley::Sound(V));
        }
        Run.StopTourSound();Run.StopTourSound();
        assert(Device.Starts==Starts+Heard && !Run.MasterRequests && !Device.Playing && !Run.TourNotice.IsValid());
    }
    {
        using P=PosadkaSuite::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Suite;
        const int Starts=Device.Starts;
        V.Now=P::Entry;
        Run.Mode=NM_DedicatedServer;Run.SuiteSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.SuiteSound();UGameplayStatics::Paused=false;
        assert(!Run.SuiteNotice.IsValid() && Device.Starts==Starts);
        for (auto Part:{P::Entry,P::Desk,P::Wrong,P::Card,P::Choose,P::Answer,P::Night,
                        P::Signal,P::Support,P::Review,P::Idle})
        {
            V.Now=Part;
            V.Club=3;V.Pick=2;V.Helped=true;
            Run.SuiteSound();
            assert(Run.SuiteNotice.IsValid()==(V.Parts()!=0));
            if (!V.Parts()) {assert(!Device.Playing);continue;}
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaSuite::Foley::Sound(V));
        }
        Run.StopSuiteSound();Run.StopSuiteSound();
        assert(Device.Starts==Starts+7 && !Run.MasterRequests && !Device.Playing && !Run.SuiteNotice.IsValid());
    }
    {
        using P=PosadkaFund::Phase;
        APosadkaMode Run;
        auto& V=Run.Motel.Pool;
        const int Starts=Device.Starts;
        V.Now=P::Entry;
        Run.Mode=NM_DedicatedServer;Run.FundSound();Run.Mode=0;
        UGameplayStatics::Paused=true;Run.FundSound();UGameplayStatics::Paused=false;
        assert(!Run.FundNotice.IsValid() && Device.Starts==Starts);
        for (auto Part:{P::Entry,P::Bench,P::Inspect,P::Choose,P::Answer,P::Review,P::Idle})
        {
            V.Now=Part;
            V.Item=1;V.Pick=2;
            Run.FundSound();
            assert(Run.FundNotice.IsValid()==(V.Parts()!=0));
            if (!V.Parts()) {assert(!Device.Playing);continue;}
            assert(Device.Playing && !Device.bIsUISound && Device.Wave->Queued==PosadkaFund::Foley::Sound(V));
        }
        Run.StopFundSound();Run.StopFundSound();
        assert(Device.Starts==Starts+4 && !Run.MasterRequests && !Device.Playing && !Run.FundNotice.IsValid());
    }
    {
        using Scene=PosadkaEscape::Event;
        APosadkaMode Run;
        const int Starts=Device.Starts;
        Run.Mode=NM_DedicatedServer;Run.EscapeSound(Scene::Start);Run.Mode=0;
        UGameplayStatics::Paused=true;Run.EscapeSound(Scene::Keys);UGameplayStatics::Paused=false;
        assert(!Run.EscapeNotice.IsValid() && Device.Starts==Starts);
        for (bool Utug:{false,true})
        {
            Run.Story.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
            for (int I=1;I<=int(Scene::Arrive);++I)
            {
                Run.EscapeSound(Scene(I));
                assert(Device.Playing && !Device.bIsUISound && Run.EscapeNotice.IsValid());
                assert(Device.Wave->Queued==PosadkaEscape::Foley::Sound(Scene(I),Utug));
            }
        }
        Run.EscapeSound(Scene::None);
        assert(!Device.Playing && !Run.EscapeNotice.IsValid() && Device.Starts==Starts+28);
        Run.StopEscapeSound();Run.StopEscapeSound();
        assert(!Run.MasterRequests && !Device.Playing && !Run.EscapeNotice.IsValid());
    }
    {
        using P=PosadkaEight::Phase;
        APosadkaMode Bank;
        auto& V=Bank.Motel.Eight;
        V.Cut(P::Count);
        const int Starts=Device.Starts;
        Bank.Mode=NM_DedicatedServer;Bank.EightSound();Bank.EightTap(0,true);Bank.Mode=0;
        UGameplayStatics::Paused=true;Bank.EightSound();Bank.EightTap(0,true);UGameplayStatics::Paused=false;
        assert(!Bank.EightNotice.IsValid() && !Bank.EightEcho.IsValid() && Device.Starts==Starts);
        Bank.EightSound();
        auto* Count=Device.Wave;
        assert(!Bank.VoiceTail.End);
        const int CountFades=Device.Fades;
        assert(Bank.EightNotice.P==&Device && Device.Playing && !Device.bIsUISound);
        assert(Count->Queued==PosadkaEight::Foley::Sound(V));
        UAudioComponent Echo;
        UGameplayStatics::Output=&Echo;
        for (int I=0;I<8;++I)
        {
            Bank.EightTap(I,I!=2);
            assert(Bank.EightEcho.P==&Echo && Echo.Playing && !Echo.bIsUISound);
            assert(Echo.Wave->Queued==PosadkaEight::Foley::Tap(I,I!=2));
            assert(Device.Wave==Count && Device.Playing && Device.Fades==CountFades && Device.Starts==Starts+1);
        }
        assert(Echo.Starts==8 && Echo.Fades==7);
        Bank.EightTap(8,false);
        assert(Echo.Starts==8 && Echo.Fades==7);
        UGameplayStatics::Output=&Device;
        V.Misses=2;Bank.EightSound();
        assert(!Device.Playing && !Bank.EightNotice.IsValid() && Echo.Playing);
        V.Cut(P::Reply);Bank.EightSound();
        assert(Bank.VoiceTail.End==6.);
        assert(Device.Playing && Echo.Playing && Echo.Fades==7);
        assert(Device.Wave->Queued==PosadkaEight::Foley::Sound(V));
        Bank.StopEightSound();Bank.StopEightSound();
        assert(!Bank.VoiceTail.End);
        assert(!Bank.EightEcho.IsValid() && !Bank.EightNotice.IsValid() && !Device.Playing && !Echo.Playing);
    }
    {
        APosadkaMode Bank;
        const int Starts=Device.Starts;
        Bank.Mode=NM_DedicatedServer;Bank.BraceRatchet(1);Bank.Mode=0;
        UGameplayStatics::Paused=true;Bank.BraceRatchet(1);UGameplayStatics::Paused=false;
        assert(!Bank.BraceNotice.IsValid());
        for (int I=1;I<=4;++I)
        {
            Bank.BraceRatchet(I);
            assert(Bank.BraceNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaBrace::Foley::Ratchet(I));
        }
        Bank.StopBraceSound();Bank.StopBraceSound();
        assert(!Device.Playing && !Bank.BraceNotice.IsValid() && Device.Starts==Starts+4);
    }
    {
        using P=PosadkaOpenAir::Phase;
        APosadkaMode Show;
        auto& V=Show.Motel.Concert;
        V.Now=P::Check;
        Show.Mode=NM_DedicatedServer;Show.OpenAirSound();Show.Mode=0;
        UGameplayStatics::Paused=true;Show.OpenAirSound();UGameplayStatics::Paused=false;
        assert(!Show.MasterRequests && !Show.ConcertNotice.IsValid());
        const int Starts=Device.Starts;
        for (P Phase:{P::Entrance,P::Check,P::Drop,P::Answer,P::Miss,P::Play,P::Offer})
        {
            V.Now=Phase;
            Show.OpenAirSound();
            assert(Show.ConcertNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaOpenAir::Foley::Sound(V,&Show.StoryMaster));
        }
        V.Now=P::Review;V.Deal=1;Show.OpenAirSound();
        assert(!Device.Playing && !Show.ConcertNotice.IsValid());
        Show.StopOpenAirSound();Show.StopOpenAirSound();
        assert(!Device.Playing && !Show.ConcertNotice.IsValid() && Device.Starts==Starts+7 && Show.MasterRequests==1);
    }
    {
        namespace Y=PosadkaBankYard;
        APosadkaMode Show;
        for (int I=1;I<=int(Y::Event::Arrive);++I)
        {
            Show.BankYardSound(Y::Event(I));
            assert(Show.BankYardNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Show.VoiceTail.End==.001*Y::DurationMs && Device.Wave->Queued.size()==96*Y::DurationMs);
            Show.StopBankYardSound();
            assert(!Show.VoiceTail.End && !Device.Playing);
        }
    }
    {
        using P=PosadkaAdvance::Phase;
        APosadkaMode Show;
        auto& V=Show.Motel.Fund;
        V.Source=PosadkaAdvance::Feed::Box;V.Pick=3;
        for (int Gain:{1,2,3})
        {
            V.Gain=Gain;V.Cut(P::Trial);Show.AdvanceSound();
            assert(Show.AdvanceNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Show.VoiceTail.End==4. && Device.Wave->Queued.size()==4*96000);
            assert(Show.VoiceTail.Step(3.9999,1.f/60.f)<.001f && Show.VoiceTail.Held>0.);
            Show.StopAdvanceSound();
            assert(!Show.VoiceTail.End && !Show.VoiceTail.Held && !Device.Playing);
        }
    }
    {
        using P=PosadkaBusStop::Phase;
        APosadkaMode Show;
        auto& V=Show.Motel.BusStop;
        V.Pick=2;
        for (P Phase:{P::Entry,P::Check,P::Answer,P::Miss,P::Depart})
        {
            V.Cut(Phase);Show.BusStopSound();
            assert(Show.BusStopNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Show.VoiceTail.End==V.DurationMs()*.001);
            assert(Device.Wave->Queued.size()==size_t(V.DurationMs())*96);
            Show.StopBusStopSound();assert(!Show.VoiceTail.End && !Device.Playing);
        }
        V.Cut(P::Signal);Show.BusStopSound();
        assert(!Show.VoiceTail.End && !Show.BusStopNotice.IsValid());
    }
    {
        using P=PosadkaStudio::Phase;
        APosadkaMode Show;
        auto& V=Show.Motel.Studio;
        V.Now=P::Entry;
        Show.Mode=NM_DedicatedServer;Show.StudioSound();Show.Mode=0;
        UGameplayStatics::Paused=true;Show.StudioSound();UGameplayStatics::Paused=false;
        assert(!Show.StudioNotice.IsValid());
        const int Starts=Device.Starts;
        for (P Phase:{P::Entry,P::Listen,P::Cue,P::Miss,P::Mix,P::Answer,P::Review})
        {
            V.Now=Phase;V.Pick=1;Show.StudioSound();
            assert(Show.StudioNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaStudio::Dialogue::Play(V,&Show.StoryMaster));
        }
        Show.StopStudioSound();Show.StopStudioSound();
        assert(!Device.Playing && !Show.StudioNotice.IsValid() && Device.Starts==Starts+7 && Show.MasterRequests==2);
        for (bool Friend:{false,true})
        {
            V={};V.Friend=Friend;V.Cut(P::Desk);V.Pass();V.Clock=.15;
            Show.StudioSound();
            const auto Transfer=PosadkaStudio::Foley::Transfer(Friend);
            const auto& Q=Device.Wave->Queued;
            assert(Device.Playing && !Device.bIsUISound && !Show.VoiceTail.End);
            assert(Q.size()+14400==Transfer.size() && std::equal(Q.begin(),Q.end(),Transfer.begin()+14400));
            Show.StopStudioSound();assert(!Device.Playing);
        }
        assert(Device.Starts==Starts+9 && Show.MasterRequests==2);
    }
    {
        using P=PosadkaWindow::Phase;
        APosadkaMode Deal;
        auto& V=Deal.Motel.Window;
        V.Now=P::Entry;
        Deal.Mode=NM_DedicatedServer;Deal.WindowSound();Deal.Mode=0;
        UGameplayStatics::Paused=true;Deal.WindowSound();UGameplayStatics::Paused=false;
        assert(!Deal.WindowNotice.IsValid());
        const int Starts=Device.Starts;
        for (P Phase:{P::Entry,P::Ticket,P::Scan,P::Wrong,P::Proof,P::Answer,P::Review})
        {
            V.Now=Phase;V.Pick=3;Deal.WindowSound();
            assert(Deal.WindowNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaWindow::Dialogue::Play(V));
        }
        Deal.StopWindowSound();Deal.StopWindowSound();
        assert(!Device.Playing && !Deal.WindowNotice.IsValid() && Device.Starts==Starts+7 && !Deal.MasterRequests);
    }
    {
        using P=PosadkaContract::Phase;
        APosadkaMode Deal;
        auto& V=Deal.Motel.Contract;
        V.Now=P::Entry;
        Deal.Mode=NM_DedicatedServer;Deal.ContractSound();Deal.Mode=0;
        UGameplayStatics::Paused=true;Deal.ContractSound();UGameplayStatics::Paused=false;
        assert(!Deal.ContractNotice.IsValid());
        const int Starts=Device.Starts;
        for (P Phase:{P::Entry,P::Read,P::Case,P::Tape,P::Stamp,P::Miss,P::Seal,P::Answer,P::Review})
        {
            V.Now=Phase;V.Pick=3;Deal.ContractSound();
            assert(Deal.ContractNotice.IsValid() && Device.Playing && !Device.bIsUISound);
            assert(Device.Wave->Queued==PosadkaContract::Dialogue::Play(V));
        }
        Deal.StopContractSound();Deal.StopContractSound();
        assert(!Device.Playing && !Deal.ContractNotice.IsValid() && Device.Starts==Starts+9 && !Deal.MasterRequests);
    }
    CheckConvoyAudio();
    CheckSidingAudio();
    CheckSpareAudio();
    CheckLatchAudio();
    CheckWallAudio();
    CheckLetterAudio();
    CheckDuetAudio();
    CheckProofAudio();
    CheckAppraisalAudio();
    CheckMarketAudio();
    CheckWarmAudio();
    std::printf("Chapter audio mock OK, %d scheduled stops, silent HUD and alternate takes\n",Device.Stops);
}
