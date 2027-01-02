// bash Tests/DawnDirections.sh Saved/DawnDirections
// Исполняем DawnDirection, TickDawn, CanPassKey и проекцию маркера DrawMap.
// Здесь проверяем команды рисования. Шрифт и работу Canvas проверяют в UE.
#include "PosadkaEarlyChoice.h"
#include "PosadkaDawnRoad.h"
#include "PosadkaReelRoad.h"
#include "PosadkaFundGuide.h"
#include "PosadkaFair.h"
#ifdef P35_FAMILIAR_DIRECTIONS
#include "PosadkaFamiliar.h"
#include "PosadkaWeather.h"
#endif
#include "PosadkaDawnDisplay.h"
#include "PosadkaDawnCues.h"
#include "PosadkaBankYard.h"
#include "PosadkaEscape.h"
#include "PosadkaLineRun.h"
#include "PosadkaWharfRoad.h"
#include "PosadkaGraceRoad.h"
#include "PosadkaPardonGuide.h"
#include "PosadkaLandingGuide.h"
#include "PosadkaRotorGuide.h"
#include "PosadkaRoccoRoad.h"
#include "PosadkaConvoy.h"
#include "PosadkaSidingRun.h"
#include "PosadkaCylinderRun.h"
#include "PosadkaCylinderCues.h"
#include "PosadkaStarlet.h"
#include "PosadkaDeliveryRun.h"
#include "PosadkaSmoke.h"
#include "PosadkaWard.h"
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <numbers>
#include <utility>
#include <vector>

using uint8=unsigned char;
#include "DawnText.inl"
static const char* operator*(const FString& S){return S.c_str();}
namespace PosadkaLineup {constexpr int Torp=3;}
namespace PosadkaStory {enum class Phase{Travel,Finished};enum class Hero{Tsarev,Utyug};}
namespace FMath
{
double Abs(double X){return std::abs(X);}
double Clamp(double X,double A,double B){return std::clamp(X,A,B);}
double Min(double X,double Y){return std::min(X,Y);}
double Max(double X,double Y){return std::max(X,Y);}
}
struct FColor{uint8 R,G,B;};
struct FLinearColor
{
    unsigned RGB;
    static FLinearColor FromSRGBColor(FColor C){return {unsigned((C.R<<16)|(C.G<<8)|C.B)};}
};
struct FVector
{
    double X=0.,Y=0.,Z=0.;
    double Size() const{return std::hypot(X,Y,Z);}
};
struct FVector2D
{
    double X,Y;
    FVector2D operator+(FVector2D P) const{return {X+P.X,Y+P.Y};}
    FVector2D operator-(FVector2D P) const{return {X-P.X,Y-P.Y};}
    FVector2D operator*(double S) const{return {X*S,Y*S};}
};
#include "DawnAxes.inl"
struct Vehicle
{
    bool bGrounded=true,Overturned=false,Parked=false;
    struct {double Height=170.;double Clearance() const{return Height;}} Ride;
    int* Pilot=nullptr;
    FVector Location,Forward{1.,0.,0.},Up{0.,0.,1.},Speed;
    struct {double YawRate=0.;} Drive;
    FVector GetActorLocation() const{return Location;}
    FVector GetActorForwardVector() const{return Forward;}
    FVector GetActorUpVector() const{return Up;}
    FVector GetVelocity() const{return Speed;}
    const Vehicle& TyreState() const{return *this;}
    bool IsParked() const{return Parked;}
};
enum class EKeys {None,One,Two,Three,E,I,BackSpace,R,Tab,M,F,F6,PageDown,G,Enter};
using FKey=EKeys;
struct Controller
{
    Vehicle* Target=nullptr;
    FKey Key=FKey::None;
    bool WasInputKeyJustPressed(FKey K) const{return Key==K;}
    bool HasAuthority() const{return true;}
    Vehicle* GetPawn() const{return Target;}
    Vehicle* GetViewTarget() const{return Target;}
};
struct Pedestrian
{
    FVector Location{},Forward{1.,0.,0.};
    FVector GetActorLocation() const{return Location;}
    FVector GetActorForwardVector() const{return Forward;}
    bool HoldsCar(Vehicle*) const{return true;}
    bool CanHandOver(int,Controller*) const{return true;}
};
template<class T> bool IsValid(T* P){return P!=nullptr;}

struct APosadkaMode
{
    bool RightHero=true,bStory=false,bFreeDuo=true,bChapters=true,bMap=false,bGarage=false;
    int Variant=PosadkaLineup::Torp,Companion=0;
    PosadkaStarlet::Night Motel;
    PosadkaMarket::Order MarketOrder;
    PosadkaProof::Order ProofOrder;
    PosadkaDuet::Order DuetOrder;
    PosadkaConvoy::Trip Convoy;
    PosadkaConvoy::Order ConvoyOrder;
    bool ConvoyPresent() const {return true;}
    PosadkaSiding::Order SidingOrder;
    PosadkaSiding::Take Siding;
    PosadkaLine::Order LineOrder;
    PosadkaLine::Run LineRun;
    PosadkaEscape::Order EscapeOrder;
    PosadkaEscape::Run EscapeRun;
    PosadkaBankYard::Order YardOrder;
    PosadkaBankYard::Run BankYard;
    PosadkaEight::Order EightOrder;
    PosadkaBrace::Order BraceOrder;
    PosadkaCourtesy::Order CourtesyOrder;
    PosadkaBusStop::Order BusStopOrder;
    PosadkaCylinder::Order CylinderOrder;
    PosadkaCylinder::Run CylinderRun;
    Vehicle* CylinderOwn=nullptr;
    PosadkaHeir::Approach HeirBump;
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
    PosadkaScore::Order ScoreOrder;
    PosadkaHeir::Order HeirOrder;
    bool bMeetMissing=false;
    bool bBackwaterMissing=false;
    bool bPierMissing=false;
    bool bSummitMissing=false;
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
    bool bScoreMissing=false;
    bool bHeirMissing=false;
    PosadkaCinema::Order CinemaOrder;
    PosadkaSolo::Order SoloOrder;
    PosadkaTour::Order TourOrder;
    PosadkaSuite::Order SuiteOrder;
    bool bCinemaMissing=false;
    bool bSoloMissing=false;
    bool bTourMissing=false;
    bool bSuiteMissing=false;
    PosadkaFund::Order FundOrder;
    PosadkaFund::Signal FundSignal;
    bool bFundMissing=false;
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
    PosadkaContract::Order ContractOrder;
    bool bContractMissing=false;
    PosadkaOpenAir::Order ConcertOrder;
    bool bConcertMissing=false;
    PosadkaSpare::Order SpareOrder;
    PosadkaLatch::Order LatchOrder;
    PosadkaWall::Order WallOrder;
    PosadkaMothersYard::Order LetterOrder;
    PosadkaAppraisal::Order AppraisalOrder;
    bool bMarketMissing=false;
    bool bProofMissing=false;
    bool bDuetMissing=false;
    bool bSpareMissing=false;
    bool bLatchMissing=false;
    bool bWallMissing=false;
    bool bLetterMissing=false;
    bool bAppraisalMissing=false;
    PosadkaWarm::Order WarmOrder;
    bool bWarmMissing=false;
    PosadkaSpot::Order SpotOrder;
    bool bSpotMissing=false;
    PosadkaDelivery::Trip Delivery;
    PosadkaHome::Drive ReturnRide;
    PosadkaCheckout::Journey Evac;
    PosadkaFair::Trip Fair;
#ifdef P35_FAMILIAR_DIRECTIONS
    PosadkaFamiliar::Call Familiar;
    PosadkaWeather::Climate Weather;
#endif
    PosadkaChapters::Rehearsal Chapters;
    PosadkaSmoke::Yard AshYard;
    PosadkaBeat::Drive BeatRide;
    struct
    {
        PosadkaStory::Phase Mode=PosadkaStory::Phase::Travel;
        PosadkaStory::Hero Lead=PosadkaStory::Hero::Tsarev;
    } Story;
    struct {int Stars=0;bool InSight=false;double Lost=0.;} Pursuit;
    Vehicle Auto;
    Vehicle* Car=&Auto;
    Controller Input{Car};
    Controller* Driver=&Input;
    Pedestrian Foot,*Walker=nullptr;
    FString ChapterWarning;
    explicit APosadkaMode(int Path)
    {
        Auto.Pilot=&Companion;
        auto& B=Chapters.Book;
        B.Page=28;
        B.Choice[21]=B.Choice[22]=1;
        B.Choice[24]=Path==4 ? 3:1;
        if (Path==3) { B.ShiftHelp=true; B.Choice[25]=B.Choice[26]=3; B.Choice[27]=2; }
        if (Path==4) B.WestPass=15;
    }
    bool CanPassKey() const;
    bool AtRestForKey() const;
    bool CanEnterStarlet() const{return Walker || CanPassKey();}
    bool ChapterRole() const{return RightHero;}
    void LeaveDawn();
    bool TickDawn(float Dt);
    bool Tap(FKey K,int Hz){Input.Key=K;return TickDawn(1.f/Hz);}
    void SaveChapters(){}
    void StopDawnSound(){}
    void DawnSound(PosadkaDawn::Foley::Event){}
    bool StartStarlet(){return Motel.Trip.Inside();}
    bool UpdateStarlet(){return true;}
    void StopStarlet(){Motel={};}
};
#include "LiveDawnDrive.inl"

struct APosadkaHud
{
    struct Segment {FVector2D A,B;};
    struct Rect {double X,Y,W,H;};
    std::vector<FString> Messages;
    std::vector<Segment> Lines;
    std::vector<Rect> Boxes;
    struct Reserved
    {
        std::vector<Rect> Areas;
        void Emplace(FVector2D A,FVector2D B){Areas.push_back({A.X,A.Y,B.X-A.X,B.Y-A.Y});}
        bool Intersects(FVector2D P,FVector2D Half) const
        {
            for (const auto& A:Areas)
                if (A.X<=P.X+Half.X && A.X+A.W>=P.X-Half.X &&
                    A.Y<=P.Y+Half.Y && A.Y+A.H>=P.Y-Half.Y) return true;
            return false;
        }
    } Occupied;
    float W0,H0;
    explicit APosadkaHud(float Width,float Height):W0(Width),H0(Height){}
    void Reset(){Messages.clear();Lines.clear();Boxes.clear();}
    bool Has(const char* Word) const
    {
        return std::any_of(Messages.begin(),Messages.end(),[&](auto& S){return S.find(Word)!=S.npos;});
    }
    void Point(double X,double Y) const {assert(X>=0. && X<=W0 && Y>=0. && Y<=H0);}
    void Line(FVector2D A,FVector2D B,FLinearColor C,float Size)
    {
        assert(C.RGB && Size>0.f);
        Point(A.X,A.Y);Point(B.X,B.Y);
        Lines.push_back({A,B});
    }
    void Box(float X,float Y,float W,float H,FLinearColor C)
    {
        assert(C.RGB && W>0 && H>0);
        Point(X,Y);Point(X+W,Y+H);
        Boxes.push_back({X,Y,W,H});
#ifdef P35_FAMILIAR_DIRECTIONS
        Trace("box",X,Y,W,H,C.RGB,0,"");
#endif
    }
    void Label(const FString& Text,float X,float Y,float Size,FLinearColor C,float Width,bool Center=false)
    {
        assert(C.RGB && !Text.empty() && Width>0 && Size>0);
        const double Left=Center ? X-.5*Width:X;
        Point(Left,Y-Size*.5);Point(Left+Width,Y+Size*.5);
        Messages.push_back(Text);
#ifdef P35_FAMILIAR_DIRECTIONS
        Trace("text",Left,Y,Width,Size,C.RGB,Size,Text.c_str());
#endif
    }
    void FairDirection(const APosadkaMode&,float);
    void MarketDirection(const APosadkaMode&,float,float,float);
    void ProofDirection(const APosadkaMode&,float,float,float);
    void DuetDirection(const APosadkaMode&,float,float,float);
    void ConvoyDirection(const APosadkaMode&,float);
    void SidingDirection(const APosadkaMode& Mode,float Top);
    void LineDirection(const APosadkaMode& Mode,float Top);
    void EscapeDirection(const APosadkaMode&,float);
    void BankYardDirection(const APosadkaMode&,float);
    void EightDirection(const APosadkaMode&,float,float,float);
    void BraceDirection(const APosadkaMode&,float,float,float);
    void CourtesyDirection(const APosadkaMode&,float,float,float);
    void BusStopDirection(const APosadkaMode&,float,float,float);
    void CylinderDirection(const APosadkaMode&,float);
    void MeetDirection(const APosadkaMode&,float,float,float);
    void BackwaterDirection(const APosadkaMode&,float,float,float);
    void PierDirection(const APosadkaMode&,float,float,float);
    void SummitDirection(const APosadkaMode&,float,float,float);
    void ClashDirection(const APosadkaMode&,float,float,float);
    void DeskDirection(const APosadkaMode&,float,float,float);
    void PardonDirection(const APosadkaMode&,float,float,float);
    void LandingDirection(const APosadkaMode&,float,float,float);
    void RotorDirection(const APosadkaMode&,float,float,float);
    void RoccoDirection(const APosadkaMode&,float,float,float);
    void RoofDirection(const APosadkaMode&,float,float,float);
    void GraceDirection(const APosadkaMode&,float,float,float);
    void PriceDirection(const APosadkaMode&,float,float,float);
    void WharfDirection(const APosadkaMode&,float,float,float);
    void GiftDirection(const APosadkaMode&,float,float,float);
    void ReelDirection(const APosadkaMode&,float,float,float);
    void HaltDirection(const APosadkaMode&,float,float,float);
    void SpoolDirection(const APosadkaMode&,float,float,float);
    void LotDirection(const APosadkaMode&,float,float,float);
    void SilenceDirection(const APosadkaMode&,float,float,float);
    void ApronDirection(const APosadkaMode&,float,float,float);
    void CargoDirection(const APosadkaMode&,float,float,float);
    void RelayDirection(const APosadkaMode&,float,float,float);
    void MidnightDirection(const APosadkaMode&,float,float,float);
    void AirliftDirection(const APosadkaMode&,float,float,float);
    void LeftDirection(const APosadkaMode&,float,float,float);
    void ScoreDirection(const APosadkaMode&,float,float,float);
    void HeirDirection(const APosadkaMode&,float,float,float);
    void CinemaDirection(const APosadkaMode&,float,float,float);
    void SoloDirection(const APosadkaMode&,float,float,float);
    void TourDirection(const APosadkaMode&,float,float,float);
    void SuiteDirection(const APosadkaMode&,float,float,float);
    void FundDirection(const APosadkaMode&,float,float,float);
    void AdvanceDirection(const APosadkaMode&,float,float,float);
    void StudioDirection(const APosadkaMode&,float,float,float);
    void WindowDirection(const APosadkaMode&,float,float,float);
    void ContractDirection(const APosadkaMode&,float,float,float);
    void OpenAirDirection(const APosadkaMode&,float,float,float);
    void SpareDirection(const APosadkaMode&,float,float,float);
    void LatchDirection(const APosadkaMode&,float,float,float);
    void WallDirection(const APosadkaMode&,float,float,float);
    void LetterDirection(const APosadkaMode&,float,float,float);
    void AppraisalDirection(const APosadkaMode&,float,float,float);
    void WarmDirection(const APosadkaMode&,float,float,float);
    void SpotDirection(const APosadkaMode&,float,float,float);
    void DeliveryDirection(const APosadkaMode&,float);
    void HomeDirection(const APosadkaMode&,float,float,float);
    void CheckoutDirection(const APosadkaMode&,float,float,float);
    void FamiliarDirection(const APosadkaMode&,float);
    void DawnDirection(const APosadkaMode&,float,float,float);
    void Paint(const APosadkaMode& M)
    {
        Reset();
        DawnDirection(M,M.ChapterWarning.IsEmpty() ? 145.f:176.f,W0,H0);
    }
    // Полные границы roads и poi stock world.json, см. EastSouth.
    void Map(const APosadkaMode& Mode,float W,float H)
    {
        Reset();
        struct
        {
            FVector2D GetSize() const{return {356080.,291230.};}
            FVector2D GetCenter() const{return {-19200.,-12115.};}
        } Bounds;
        Occupied.Areas.clear();
        const FLinearColor Amber{0xffc672},Cyan{0x7deadd},Ink{0x0b1621};
#include "DawnMap.inl"
    }
};
#include "DawnHud.inl"

using namespace PosadkaDawn;
namespace D=PosadkaDawn::Road;
#ifndef P35_FAMILIAR_DIRECTIONS
[[maybe_unused]] static bool Near(FVector2D A,FVector2D B)
{
    return std::hypot(A.X-B.X,A.Y-B.Y)<.0001;
}
#endif

#if !defined(P35_CLASH_DIRECTIONS) && !defined(P35_DESK_DIRECTIONS) && !defined(P35_PARDON_DIRECTIONS) && !defined(P35_LANDING_DIRECTIONS) && !defined(P35_ROTOR_DIRECTIONS) && !defined(P35_ROCCO_DIRECTIONS) && !defined(P35_ROOF_DIRECTIONS) && !defined(P35_GRACE_DIRECTIONS) && !defined(P35_PRICE_DIRECTIONS) && !defined(P35_WHARF_DIRECTIONS) && !defined(P35_GIFT_DIRECTIONS) && !defined(P35_LINE_DIRECTIONS) && !defined(P35_FAIR_DIRECTIONS) && !defined(P35_FAMILIAR_DIRECTIONS) && !defined(P35_CHECKOUT_DIRECTIONS) && !defined(P35_HOME_DIRECTIONS) && !defined(P35_DELIVERY_DIRECTIONS) && !defined(P35_SPOT_DIRECTIONS) && !defined(P35_WARM_DIRECTIONS) && !defined(P35_MARKET_DIRECTIONS) && !defined(P35_APPRAISAL_DIRECTIONS) && !defined(P35_PROOF_DIRECTIONS) && !defined(P35_DUET_DIRECTIONS) && !defined(P35_LETTER_DIRECTIONS) && !defined(P35_WALL_DIRECTIONS) && !defined(P35_LATCH_DIRECTIONS) && !defined(P35_SPARE_DIRECTIONS) && !defined(P35_SIDING_DIRECTIONS) && !defined(P35_CONVOY_DIRECTIONS) && !defined(P35_OPENAIR_DIRECTIONS) && !defined(P35_CONTRACT_DIRECTIONS) && !defined(P35_STUDIO_DIRECTIONS) && !defined(P35_WINDOW_DIRECTIONS) && !defined(P35_CYLINDER_DIRECTIONS) && !defined(P35_MIDNIGHT_DIRECTIONS) && !defined(P35_RELAY_DIRECTIONS) && !defined(P35_CARGO_DIRECTIONS) && !defined(P35_BACKWATER_DIRECTIONS) && !defined(P35_PIER_DIRECTIONS) && !defined(P35_REEL_DIRECTIONS) && !defined(P35_HALT_DIRECTIONS) && !defined(P35_SPOOL_DIRECTIONS) && !defined(P35_LOT_DIRECTIONS) && !defined(P35_SILENCE_DIRECTIONS) && !defined(P35_APRON_DIRECTIONS) && !defined(P35_AIRLIFT_DIRECTIONS) && !defined(P35_LEFT_DIRECTIONS) && !defined(P35_MEET_DIRECTIONS) && !defined(P35_SCORE_DIRECTIONS) && !defined(P35_HEIR_DIRECTIONS) && !defined(P35_CINEMA_DIRECTIONS) && !defined(P35_SOLO_DIRECTIONS) && !defined(P35_TOUR_DIRECTIONS) && !defined(P35_SUITE_DIRECTIONS) && !defined(P35_FUND_DIRECTIONS) && !defined(P35_ADVANCE_DIRECTIONS) && !defined(P35_BANKYARD_DIRECTIONS) && !defined(P35_BUSSTOP_DIRECTIONS) && !defined(P35_ESCAPE_DIRECTIONS) && !defined(P35_EIGHT_DIRECTIONS) && !defined(P35_BRACE_DIRECTIONS) && !defined(P35_COURTESY_DIRECTIONS)
static void Pin(APosadkaMode& M,APosadkaHud& H)
{
    M.bMap=true;
    H.Map(M,H.W0,H.H0);
    const auto& V=M.Motel.Trip;
    assert(H.Messages.size()==1 && H.Messages.front()==V.Address() && H.Lines.size()==1);
    assert(H.Boxes.size()==2 && H.Boxes[0].W==8.);
    const auto Goal=D::Target(V.Destination());
    const double Z=std::min((H.W0-438.)/356080.,(H.H0-192.)/291230.);
    const FVector2D Expected{(H.W0-314.)*.5+(19200.-Goal.Y*100.)*Z,
                            (H.H0+8.)*.5+(12115.+Goal.X*100.)*Z};
    assert(Near(H.Lines[0].A,Expected));
    assert(Near({H.Boxes[0].X+4.,H.Boxes[0].Y+4.},Expected));
    for (double DX:{-4.,4.}) for (double DY:{-4.,4.})
        assert(H.Occupied.Intersects(Expected+FVector2D{DX,DY},{0.,0.}));
    if (V.Destination()==3)
    {
        // world.json, точка «леспром». Номер перекрыл бы метку проходной.
        const auto Pin=Expected+EastSouth(-51991.313274-Goal.X*100.,28449.199323-Goal.Y*100.)*Z;
        assert(std::hypot(Pin.X-Expected.X,Pin.Y-Expected.Y)<4.);
        assert(H.Occupied.Intersects(Pin,{14.,12.}));
    }
    M.bMap=false;
}

static int Bearings(APosadkaMode& M,APosadkaHud& H)
{
    auto& Car=*M.Car;
    const auto& V=M.Motel.Trip;
    const auto Goal=D::Target(V.Destination());
    int Angles=0;
    for (double Yaw:{0.,.72,-1.56,2.9}) for (int I=0;I<8;++I)
    {
        const double A=I*std::numbers::pi/4.,X=std::cos(Yaw+A),Y=std::sin(Yaw+A);
        Car.Location={100.*Goal.X-X*4000.,100.*Goal.Y-Y*4000.,0.};
        Car.Forward={std::cos(Yaw)*.99,std::sin(Yaw)*.99,.14};
        H.Paint(M);
        assert(H.Lines.size()==3 && H.Has(V.Address()) && H.Has("40.0 м") && H.Has("Карта"));
        const FVector2D Dir{std::sin(A),-std::cos(A)},Wing{-Dir.Y,Dir.X};
        const FVector2D Origin{459.,M.ChapterWarning.IsEmpty() ? 168.:199.};
        assert(Near(H.Lines[0].A,Origin-Dir*12.) && Near(H.Lines[0].B,Origin+Dir*14.));
        for (int J:{1,2})
        {
            assert(Near(H.Lines[J].A,H.Lines[0].B));
            assert(Near(H.Lines[J].B,Origin+Dir*3.+Wing*(J==1 ? -7.:7.)));
        }
        ++Angles;
    }
    return Angles;
}

static void Park(APosadkaMode& M,APosadkaHud& H,int Hz)
{
    auto& Car=*M.Car;
    const auto& V=M.Motel.Trip;
    const auto Goal=D::Target(V.Destination());
    const auto Was=V.Now;
    Car.Location={100.*Goal.X+100.*D::Radius+.01,100.*Goal.Y,0.};
    H.Paint(M);
    assert(H.Lines.size()==3 && H.Has("Подъедь ближе") && !M.Tap(EKeys::E,Hz) && Was==V.Now);
    Car.Location.X-=.02;
    M.Walker=&M.Foot;
    H.Paint(M);
    assert(H.Lines.empty() && H.Has("Садись") && !M.Tap(EKeys::E,Hz));
    M.Walker=nullptr;
    for (int I=0;I<6;++I)
    {
        Car.bGrounded=I!=0;
        Car.Speed.X=I==1 ? 28.:27.7;
        Car.Drive.YawRate=I==2 ? -.15:.149;
        Car.Up.Z=I==3 ? .849:.85;
        Car.Parked=I==4;
        M.Input.Target=I==5 ? nullptr:M.Car;
        H.Paint(M);
        assert(H.Lines.empty() && H.Has("Остановись") && !M.Tap(EKeys::E,Hz) && Was==V.Now);
    }
    M.Input.Target=M.Car;
    H.Paint(M);
    assert(H.Lines.empty() && H.Has(Was==Phase::Home ? "Подняться":"Сверить посылку"));
    assert(M.Tap(EKeys::E,Hz));
    assert(V.Now==(Was==Phase::Home ? Phase::Knock:Phase::Collect));
}

static void Run(int Route,int Hz,float W,float H)
{
    APosadkaMode M(Route);
    APosadkaHud Hud(W,H);
    auto& V=M.Motel.Trip;
    Hud.Paint(M);
    assert(Hud.Has("Сверить адреса") && Hud.Lines.empty());
    M.RightHero=false;
    Hud.Paint(M);
    assert(Hud.Has("Утюгу") && !M.Tap(EKeys::E,Hz));
    M.RightHero=true;
    M.Variant=0;
    Hud.Paint(M);
    assert(Hud.Has("Читырку") && !M.Tap(EKeys::E,Hz));
    M.Variant=PosadkaLineup::Torp;
    M.Pursuit.Stars=1;
    Hud.Paint(M);
    assert(Hud.Has("погони") && !M.Tap(EKeys::E,Hz));
    M.Pursuit.Stars=0;
    M.Car->Overturned=true;
    Hud.Paint(M);
    assert(Hud.Has("колёса") && !M.Tap(EKeys::E,Hz));
    M.Car->Overturned=false;
    assert(M.Tap(EKeys::E,Hz));
    Hud.Paint(M);
    assert(Hud.Has("дальнюю") && Hud.Has("Данку"));
    assert(Hud.Has("попутки нет")==(Route<=2));
    assert(Hud.Has("проходной")==(Route==3) && Hud.Has("со сходки")==(Route==4));
    assert(M.Tap(Route==1 ? EKeys::One:Route==2 ? EKeys::Two:EKeys::Three,Hz));
    assert(V.Route==Route);
    if (Hz==120) M.ChapterWarning=FString("Журнал");
    int Angles=0;
    for (int Pass=0;Pass<(Route==2 ? 1:2);++Pass)
    {
        Pin(M,Hud);
        Angles+=Bearings(M,Hud);
        assert(Hud.Has("Журнал")==!M.ChapterWarning.IsEmpty());
        Park(M,Hud,Hz);
        Hud.Paint(M);
        if (V.Now==Phase::Collect)
        {
            assert(Hud.Has(V.Hint()) && Hud.Has("Птица") && Hud.Has("Чек") && Hud.Has("Динамик"));
            const int Seal=Route==1 ? 2:Route==3 ? 1:3;
            assert(Seal==V.Seal());
            assert(M.Tap(Seal==1 ? EKeys::Two:EKeys::One,Hz));
            Hud.Paint(M);
            assert(Hud.Has("Чужой пакет") && V.Now==Phase::Collect);
            Pin(M,Hud);
            assert(M.Tap(Seal==1 ? EKeys::One:Seal==2 ? EKeys::Two:EKeys::Three,Hz));
            assert(V.Now==Phase::Home && V.Destination()==2);
        }
    }
    assert(V.Now==Phase::Knock && Hud.Has("УТЮГ"));
    assert(M.Tap(EKeys::BackSpace,Hz) && V.Now==Phase::Home);
    Pin(M,Hud);
    assert(M.Tap(EKeys::BackSpace,Hz) && !V.Active());
    Hud.Map(M,W,H);
    assert(Hud.Boxes.empty() && Hud.Lines.empty());
    std::printf("%d,%d,%.0f,%.0f,%d,%d\n",Route,Hz,W,H,Angles,Route==2 ? 1:2);
}

int main()
{
    std::puts("route,hz,width,height,bearings,stops");
    for (int Hz:{30,60,120}) for (int Route=1;Route<=4;++Route)
    {
        Run(Route,Hz,1280,720);
        Run(Route,Hz,1720,720);
        Run(Route,Hz,1280,960);
    }
}
#endif
