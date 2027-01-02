// «Старлет». Сцена на отдельной площадке. Координаты и камеры в см UE.
// Перекладка предметов в склейках. Ракурсы используют те же опоры, что и меши.
#pragma once
#include "PosadkaStarlet.h"
#include "PosadkaCheckoutPose.h"
#include "PosadkaHomeStage.h"
#include "PosadkaSpareStage.h"
#include "PosadkaEightStage.h"
#include "PosadkaBraceStage.h"
#include "PosadkaCourtesyStage.h"
#include "PosadkaEightSet.h"
#include "PosadkaBraceSet.h"
#include "PosadkaCourtesySet.h"
#include "PosadkaBusStopStage.h"
#include "PosadkaAdvanceStage.h"
#include "PosadkaFundStage.h"
#include "PosadkaClashPose.h"
#include "PosadkaSummitStage.h"
#include "PosadkaDeskStage.h"
#include "PosadkaPardonStage.h"
#include "PosadkaLandingStage.h"
#include "PosadkaRotorStage.h"
#include "PosadkaRoccoStage.h"
#include "PosadkaRoofStage.h"
#include "PosadkaGraceStage.h"
#include "PosadkaPriceStage.h"
#include "PosadkaWharfStage.h"
#include "PosadkaGiftStage.h"
#include "PosadkaReelStage.h"
#include "PosadkaHaltStage.h"
#include "PosadkaSpoolStage.h"
#include "PosadkaLotStage.h"
#include "PosadkaSilenceStage.h"
#include "PosadkaPierStage.h"
#include "PosadkaBackwaterStage.h"
#include "PosadkaApronStage.h"
#include "PosadkaCargoStage.h"
#include "PosadkaRelayStage.h"
#include "PosadkaMidnightStage.h"
#include "PosadkaAirliftStage.h"
#include "PosadkaLeftStage.h"
#include "PosadkaMeetStage.h"
#include "PosadkaScoreStage.h"
#include "PosadkaHeirStage.h"
#include "PosadkaCinemaStage.h"
#include "PosadkaSoloStage.h"
#include "PosadkaTourStage.h"
#include "PosadkaSuiteStage.h"
#include "PosadkaStudioStage.h"
#include "PosadkaWindowStage.h"
#include "PosadkaContractStage.h"
#include "PosadkaAdvanceProps.h"
#include "PosadkaStudioProps.h"
#include "PosadkaWindowProps.h"
#include "PosadkaContractProps.h"
#include "PosadkaOpenAirStage.h"
#include "PosadkaLatchStage.h"
#include "PosadkaWallStage.h"
#include "PosadkaLetterStage.h"
#include "PosadkaDuetStage.h"
#include "PosadkaProofStage.h"
#include "PosadkaAppraisalStage.h"
#include "PosadkaMarketStage.h"
#include "PosadkaWarmStage.h"
#include "PosadkaSpotStage.h"
#include "PosadkaSpotSet.h"
#include "PosadkaCheckoutSet.h"
#include "PosadkaCheckoutMasks.h"
#include "PosadkaDawnStage.h"
#include "PosadkaStepsStage.h"
#include "PosadkaDelightsStage.h"
#include <span>
#include "PosadkaFirstCamera.h"
#include "PosadkaFirstPose.h"
#include "PosadkaWardPose.h"

namespace PosadkaStarlet
{
using PosadkaFirst::Mark;
using PosadkaFirst::Point;
using PosadkaFirst::Shot;
inline constexpr Mark Counter{-64.f,13.f,0.f,0.f},Chair{-97.f,-19.f,0.f,-18.f},Patient{0.f,0.f,-25.f,0.f};
inline bool ShowPartner(const Night& N){return N.Number==93 ? !N.Summit.AtLegacy() && !N.Summit.AtTape() && !N.Summit.AtBog():N.Number==91 ? PosadkaDesk::ActorVisible(N.Desk,true):N.Number==90 ? PosadkaPardon::ActorVisible(N.Pardon,true):N.Number==89 ? PosadkaLanding::ActorVisible(N.Landing,true):N.Number==88 ? PosadkaRotor::Aboard(N.Rotor):N.Number!=68 && N.Number!=73;}
inline bool ShowWriter(const Night& N){return N.Number==93 ? !N.Summit.AtLegacy() && !N.Summit.AtTape() && !N.Summit.AtBog() && !N.Summit.AtStay():N.Number==91 ? PosadkaDesk::ActorVisible(N.Desk,false):N.Number==90 ? PosadkaPardon::ActorVisible(N.Pardon,false):N.Number==89 ? PosadkaLanding::ActorVisible(N.Landing,false):(N.Number==87 || N.Number==66 || N.Number==67 || N.Number==69 || N.Number==72 || N.Number==74) ? false:N.Number==49 ? N.Contract.Pair():N.Number==60 || !N.Lobby();}
inline Mark Writer(const Night& N)
{
    if (N.Number==57) return PosadkaEight::Where(N.Eight,false);
    if (N.Number==56) return PosadkaBrace::Where(N.Brace,false);
    if (N.Number==55) return PosadkaCourtesy::Where(N.Courtesy,false);
    if (N.Number==54) return PosadkaBusStop::Where(false);
    if (N.Number==93) return PosadkaSummit::Where(N.Summit,false);
    if (N.Number==91) return PosadkaDesk::Where(N.Desk,false);
    if (N.Number==90) return PosadkaPardon::Where(N.Pardon,false);
    if (N.Number==89) return PosadkaLanding::Where(N.Landing,false);
    if (N.Number==88) return PosadkaRotor::Where(N.Rotor,false);
    if (N.Number==87) return PosadkaRocco::Where(N.Rocco,false);
    if (N.Number==86) return PosadkaRoof::Where(N.Roof,false);
    if (N.Number==85) return PosadkaGrace::Where(N.Grace,false);
    if (N.Number==84) return PosadkaPrice::Where(N.Price,false);
    if (N.Number==83) return PosadkaWharf::Where(N.Wharf,false);
    if (N.Number==82) return PosadkaGift::Where(N.Gift,false);
    if (N.Number==80) return PosadkaReel::Where(N.Reel,false);
    if (N.Number==79) return PosadkaHalt::Where(N.Halt,false);
    if (N.Number==78) return PosadkaSpool::Where(N.Spool,false);
    if (N.Number==77) return PosadkaLot::Where(N.Lot,false);
    if (N.Number==76) return PosadkaSilence::Where(N.Silence,false);
    if (N.Number==75) return PosadkaPier::Where(N.Pier,false);
    if (N.Number==74) return PosadkaBackwater::Where(false);
    if (N.Number==73) return PosadkaApron::Where(false);
    if (N.Number==72) return PosadkaCargo::Where(false);
    if (N.Number==71) return PosadkaRelay::Where(false);
    if (N.Number==70) return PosadkaMidnight::Where(false);
    if (N.Number==69) return PosadkaAirlift::Where(false);
    if (N.Number==68) return PosadkaLeft::Where(false);
    if (N.Number==67) return PosadkaMeet::Where(N.Meet,false);
    if (N.Number==66) return PosadkaScore::Where(N.Score,false);
    if (N.Number==65) return PosadkaHeir::Where(N.Heir,false);
    if (N.Number==64) return PosadkaCinema::Where(N.Cinema,false);
    if (N.Number==63) return PosadkaSolo::Where(N.Solo,false);
    if (N.Number==62) return PosadkaTour::Where(N.Tour,false);
    if (N.Number==60) return PosadkaSuite::Where(N.Suite,false);
    if (N.Number==59) return PosadkaFund::Where(false);
    if (N.Number==52) return PosadkaAdvance::Where(false);
    if (N.Number==51) return PosadkaStudio::Where(false);
    if (N.Number==50) return PosadkaWindow::Where(false);
    if (N.Number==49) return PosadkaContract::Where(false);
    if (N.Number==48) return PosadkaOpenAir::Where(false);
    if (N.Number==45) return PosadkaSpare::Where(false);
    if (N.Number==44) return PosadkaLatch::Where(false);
    if (N.Number==43) return PosadkaWall::Where(false);
    if (N.Number==42) return PosadkaMothersYard::Where(false);
    if (N.Number==41) return PosadkaDuet::Where(false);
    if (N.Number==40) return PosadkaProof::Where(false);
    if (N.Number==39) return PosadkaAppraisal::Where(false);
    if (N.Number==38) return PosadkaMarket::Where(false);
    if (N.Number==37) return PosadkaWarm::Where(false);
    if (N.Number==36) return PosadkaSpot::Where(false);
    if (N.Number==34) return PosadkaHome::Where(false);
    if (N.Number==33) return PosadkaCheckout::Where(N.Escape,false);
    return N.Number==29 ? PosadkaSteps::Where(N.Steps,false):Patient;
}
inline Mark Partner(const Night& N)
{
    if (N.Number==57) return PosadkaEight::Where(N.Eight,true);
    if (N.Number==56) return PosadkaBrace::Where(N.Brace,true);
    if (N.Number==55) return PosadkaCourtesy::Where(N.Courtesy,true);
    if (N.Number==54) return PosadkaBusStop::Where(true);
    if (N.Number==93) return PosadkaSummit::Where(N.Summit,true);
    if (N.Number==91) return PosadkaDesk::Where(N.Desk,true);
    if (N.Number==90) return PosadkaPardon::Where(N.Pardon,true);
    if (N.Number==89) return PosadkaLanding::Where(N.Landing,true);
    if (N.Number==88) return PosadkaRotor::Where(N.Rotor,true);
    if (N.Number==87) return PosadkaRocco::Where(N.Rocco,true);
    if (N.Number==86) return PosadkaRoof::Where(N.Roof,true);
    if (N.Number==85) return PosadkaGrace::Where(N.Grace,true);
    if (N.Number==84) return PosadkaPrice::Where(N.Price,true);
    if (N.Number==83) return PosadkaWharf::Where(N.Wharf,true);
    if (N.Number==82) return PosadkaGift::Where(N.Gift,true);
    if (N.Number==80) return PosadkaReel::Where(N.Reel,true);
    if (N.Number==79) return PosadkaHalt::Where(N.Halt,true);
    if (N.Number==78) return PosadkaSpool::Where(N.Spool,true);
    if (N.Number==77) return PosadkaLot::Where(N.Lot,true);
    if (N.Number==76) return PosadkaSilence::Where(N.Silence,true);
    if (N.Number==75) return PosadkaPier::Where(N.Pier,true);
    if (N.Number==74) return PosadkaBackwater::Where(true);
    if (N.Number==73) return PosadkaApron::Where(true);
    if (N.Number==72) return PosadkaCargo::Where(true);
    if (N.Number==71) return PosadkaRelay::Where(true);
    if (N.Number==70) return PosadkaMidnight::Where(true);
    if (N.Number==69) return PosadkaAirlift::Where(true);
    if (N.Number==68) return PosadkaLeft::Where(true);
    if (N.Number==67) return PosadkaMeet::Where(N.Meet,true);
    if (N.Number==66) return PosadkaScore::Where(N.Score,true);
    if (N.Number==65) return PosadkaHeir::Where(N.Heir,true);
    if (N.Number==64) return PosadkaCinema::Where(N.Cinema,true);
    if (N.Number==63) return PosadkaSolo::Where(N.Solo,true);
    if (N.Number==62) return PosadkaTour::Where(N.Tour,true);
    if (N.Number==60) return PosadkaSuite::Where(N.Suite,true);
    if (N.Number==59) return PosadkaFund::Where(true);
    if (N.Number==52) return PosadkaAdvance::Where(true);
    if (N.Number==51) return PosadkaStudio::Where(true);
    if (N.Number==50) return PosadkaWindow::Where(true);
    if (N.Number==49) return PosadkaContract::Where(true);
    if (N.Number==48) return PosadkaOpenAir::Where(true);
    if (N.Number==45) return PosadkaSpare::Where(true);
    if (N.Number==44) return PosadkaLatch::Where(true);
    if (N.Number==43) return PosadkaWall::Where(true);
    if (N.Number==42) return PosadkaMothersYard::Where(true);
    if (N.Number==41) return PosadkaDuet::Where(true);
    if (N.Number==40) return PosadkaProof::Where(true);
    if (N.Number==39) return PosadkaAppraisal::Where(true);
    if (N.Number==38) return PosadkaMarket::Where(true);
    if (N.Number==37) return N.Warm.Now==PosadkaWarm::Phase::Watch ?
        PosadkaWarm::DriverSeat:PosadkaWarm::Where(true);
    if (N.Number==36) return PosadkaSpot::Where(true);
    if (N.Number==34) return PosadkaHome::Where(true);
    if (N.Number==33) return PosadkaCheckout::Where(N.Escape,true);
    if (N.Number==30) return {0.f,0.f,0.f,0.f};
    if (N.Number==29) return PosadkaSteps::Where(N.Steps,true);
    if (N.Lobby()) return Counter;
    return N.Number==24 ? Mark{133.f,95.f,0.f,-90.f}:Chair;
}
enum Part { Reception, Suite, Tag, ClosedCase, OpenCase, Bird, Drive, Memo, Torch, Slider, Parts };
// Для №29 монтируются только балкон и диктофон.
inline int PartCount(const Night& N){return N.Number==93 ? PosadkaSummit::Pieces(N.Summit):N.Number==91 ? int(PosadkaDesk::Total):N.Number==90 ? int(PosadkaPardon::Total):N.Number==89 ? int(PosadkaLanding::Total):N.Number==88 ? int(PosadkaRotor::Total):N.Number==87 ? int(PosadkaRocco::Total):N.Number==86 ? int(PosadkaRoof::Total):N.Number==85 ? int(PosadkaGrace::Total):N.Number==84 ? int(PosadkaPrice::Total):N.Number==83 ? int(PosadkaWharf::Total):N.Number==82 ? int(PosadkaGift::Total):N.Number==80 ? int(PosadkaReel::Total):N.Number==79 ? int(PosadkaHalt::Total):N.Number==78 ? int(PosadkaSpool::Total):N.Number==77 ? int(PosadkaLot::Total):N.Number==76 ? int(PosadkaSilence::Total):N.Number==75 ? int(PosadkaPier::Total):N.Number==74 ? int(PosadkaBackwater::Total):N.Number==73 ? int(PosadkaApron::Total):N.Number==72 ? int(PosadkaCargo::Total):N.Number==71 ? int(PosadkaRelay::Total):N.Number==70 ? int(PosadkaMidnight::Total):N.Number==69 ? int(PosadkaAirlift::Total):N.Number==68 ? int(PosadkaLeft::Total):N.Number==67 ? int(PosadkaMeet::Total):N.Number==66 ? int(PosadkaScore::Total):N.Number==65 ? int(PosadkaHeir::Total):N.Number==64 ? int(PosadkaCinema::Total):N.Number==63 ? int(PosadkaSolo::Total):N.Number==62 ? int(PosadkaTour::Total):N.Number==60 ? int(PosadkaSuite::Total):N.Number==59 ? int(PosadkaFund::Total):N.Number==57 ? PosadkaEight::Set::Count:N.Number==56 ? PosadkaBrace::Set::Count:N.Number==55 ? PosadkaCourtesy::Set::Count+1:N.Number==54 ? PosadkaBusStop::BusParts+PosadkaBusStop::Desk::Count:N.Number==52 ? int(PosadkaAdvance::Total):N.Number==51 ? int(PosadkaStudio::Total):N.Number==50 ? int(PosadkaWindow::Total):N.Number==49 ? int(PosadkaContract::Total):N.Number==48 ? 5:N.Number==45 ? int(PosadkaSpare::Total):N.Number==44 ? int(PosadkaLatch::Total):N.Number==43 ? int(PosadkaWall::Total):N.Number==42 ? int(PosadkaMothersYard::Total):N.Number==41 ? int(PosadkaDuet::Total):N.Number==40 ? int(PosadkaProof::Total):N.Number==39 ? int(PosadkaAppraisal::Total):N.Number==38 ? int(PosadkaMarket::Total):N.Number==37 ? int(PosadkaWarm::Total):N.Number==36 || N.Number==34 ? 3:N.Number==33 ? 4+PosadkaCheckout::Masks::Count:N.Number==30 ? int(PosadkaDelights::Total):N.Number==29 ? 2:int(Parts);}
struct Prop {Point P;double Yaw=0.,Pitch=0.,Roll=0.;};
inline Prop Position(const Night& N,int I)
{
    if (N.Number==57) return {PosadkaEight::Set::Place(N.Eight,I)};
    if (N.Number==56) return {PosadkaBrace::Set::Place(N.Brace,I)};
    if (N.Number==55)
        return {I<PosadkaCourtesy::Set::Count ? Point{}:PosadkaCourtesy::Hand::Place(N.Courtesy)};
    if (N.Number==54)
    {
        const double T=N.BusStop.Departure();
        const auto A=PosadkaBusStop::BusTurn(T,I);
        return {PosadkaBusStop::BusPlace(T,I),A.Z,A.Y};
    }
    if (N.Number==93) return PosadkaSummit::Motion<Prop>(N.Summit,I);
    if (N.Number==91) return PosadkaDesk::Motion<Prop>(N.Desk,I);
    if (N.Number==90) return PosadkaPardon::Motion<Prop>(N.Pardon,I);
    if (N.Number==89) return PosadkaLanding::Motion<Prop>(N.Landing,I);
    if (N.Number==88) return PosadkaRotor::Motion<Prop>(N.Rotor,I);
    if (N.Number==87) return PosadkaRocco::Motion<Prop>(N.Rocco,I);
    if (N.Number==86) return {PosadkaRoof::Place(N.Roof,I),PosadkaRoof::Turn(N.Roof,I),PosadkaRoof::Pitch(N.Roof,I)};
    if (N.Number==85) return {PosadkaGrace::Place(N.Grace,I),PosadkaGrace::Turn(N.Grace,I),PosadkaGrace::Pitch(N.Grace,I)};
    if (N.Number==84) return {PosadkaPrice::Place(N.Price,I),PosadkaPrice::Turn(N.Price,I),PosadkaPrice::Pitch(N.Price,I)};
    if (N.Number==83) return {PosadkaWharf::Place(N.Wharf,I),PosadkaWharf::Turn(N.Wharf,I),PosadkaWharf::Pitch(N.Wharf,I)};
    if (N.Number==82) return {PosadkaGift::Place(N.Gift,I),PosadkaGift::Turn(N.Gift,I),PosadkaGift::Pitch(N.Gift,I)};
    if (N.Number==80) return {PosadkaReel::Place(N.Reel,I),PosadkaReel::Turn(N.Reel,I),PosadkaReel::Pitch(N.Reel,I)};
    if (N.Number==79) return {PosadkaHalt::Place(N.Halt,I),PosadkaHalt::Turn(N.Halt,I),PosadkaHalt::Pitch(N.Halt,I)};
    if (N.Number==78) return {PosadkaSpool::Place(N.Spool,I),PosadkaSpool::Turn(N.Spool,I),PosadkaSpool::Pitch(N.Spool,I)};
    if (N.Number==77) return {PosadkaLot::Place(N.Lot,I),PosadkaLot::Turn(N.Lot,I),PosadkaLot::Pitch(N.Lot,I)};
    if (N.Number==76) return {PosadkaSilence::Place(N.Silence,I),PosadkaSilence::Turn(N.Silence,I),PosadkaSilence::Pitch(N.Silence,I)};
    if (N.Number==75) return {PosadkaPier::Place(N.Pier,I),PosadkaPier::Turn(N.Pier,I),PosadkaPier::Pitch(N.Pier,I)};
    if (N.Number==74) return {PosadkaBackwater::Place(N.Backwater,I),PosadkaBackwater::Turn(N.Backwater,I),PosadkaBackwater::Pitch(N.Backwater,I)};
    if (N.Number==73) return {PosadkaApron::Place(N.Apron,I),PosadkaApron::Turn(N.Apron,I),PosadkaApron::Pitch(N.Apron,I)};
    if (N.Number==72) return {PosadkaCargo::Place(N.Cargo,I),PosadkaCargo::Turn(N.Cargo,I),PosadkaCargo::Pitch(N.Cargo,I)};
    if (N.Number==71) return {PosadkaRelay::Place(N.Relay,I),PosadkaRelay::Rotation(N.Relay,I)};
    if (N.Number==70) return {PosadkaMidnight::Place(N.Midnight,I)};
    if (N.Number==69) return {PosadkaAirlift::Place(N.Airlift,I)};
    if (N.Number==68) return {PosadkaLeft::Place(N.Left,I)};
    if (N.Number==67) return {PosadkaMeet::Place(N.Meet,I),PosadkaMeet::Yaw(N.Meet,I),PosadkaMeet::Pitch(N.Meet,I)};
    if (N.Number==66) return {PosadkaScore::Place(N.Score,I),PosadkaScore::Yaw(N.Score,I),PosadkaScore::Pitch(N.Score,I)};
    if (N.Number==65) return {PosadkaHeir::Place(N.Heir,I),PosadkaHeir::Yaw(N.Heir,I),PosadkaHeir::Pitch(N.Heir,I)};
    if (N.Number==64) return {PosadkaCinema::Place(N.Cinema,I),0.,PosadkaCinema::Pitch(N.Cinema,I)};
    if (N.Number==63) return {PosadkaSolo::Place(N.Solo,I),0.,PosadkaSolo::Pitch(N.Solo,I)};
    if (N.Number==62) return {PosadkaTour::Place(N.Tour,I)};
    if (N.Number==60) return {PosadkaSuite::Place(N.Suite,I)};
    if (N.Number==59) return {PosadkaFund::Place(N.Pool,I)};
    if (N.Number==52) return {PosadkaAdvance::Place(N.Fund,I)};
    if (N.Number==51) return {PosadkaStudio::Place(N.Studio,I)};
    if (N.Number==50) return {PosadkaWindow::Place(N.Window,I)};
    if (N.Number==49) return {PosadkaContract::Place(N.Contract,I)};
    if (N.Number==48) return {};
    if (N.Number==45) {const auto M=PosadkaSpare::PiecePosition(N.Change,I);return {M.P,M.Yaw,M.Pitch};}
    if (N.Number==44) return {PosadkaLatch::PiecePosition(N.Knock,I)};
    if (N.Number==43) return {PosadkaWall::PiecePosition(N.Dub,I)};
    if (N.Number==42) return {PosadkaMothersYard::PiecePosition(N.Visit,I),I==PosadkaMothersYard::Leaf ? PosadkaMothersYard::Swing(N.Visit):0.};
    if (N.Number==41) return {PosadkaDuet::PiecePosition(N.Showcase,I)};
    if (N.Number==40) return {PosadkaProof::PiecePosition(N.Proof,I)};
    if (N.Number==39)
    {
        namespace A=PosadkaAppraisal;
        const auto& V=N.Appraisal;
        const auto T=A::Tray(V);
        if (I==A::Base) return {{-2.,0.,100.}};
        if (I==A::Pan) return {{-2.,0.,117.-.9*A::Load(V)}};
        if (I==A::Needle) return {{-17.26,0.,108.},90.,A::Angle(V)};
        if (I==A::Carrier) return {T};
        if (I==A::Bronze) return {{T.X,T.Y,T.Z+1.41},-8.};
        if (I==A::Pad) return {{0.,0.,100.02}};
        if (I==A::Trace) return {{-6.,-30.,100.39}};
        if (I==A::Copy) return {{18.,-32.,100.04},-7.};
        if (I==A::Mic) return {{19.,-33.,100.04},14.};
        if (I==A::Handset) return {{-4.,-51.,100.04},-3.};
        return {{}};
    }
    if (N.Number==38)
    {
        if (I==PosadkaMarket::Counter) return {{53.,-110.,0.}};
        if (I==PosadkaMarket::Sketch) return {{53.,-110.,112.03},-6.};
        if (I==PosadkaMarket::Recorder) return {{54.,-129.,112.03},16.};
        if (I==PosadkaMarket::Refund) return {{53.,-121.,112.03},7.};
        if (I==PosadkaMarket::Copy) return {{53.,-90.,112.03},7.};
        return {{}};
    }
    if (N.Number==37)
    {
        if (I==PosadkaWarm::Fryer || I==PosadkaWarm::Basket)
            return {{2.-(I==PosadkaWarm::Basket ? PosadkaWarm::Slide(N.Warm):0.),-3.,103.02}};
        if (I==PosadkaWarm::Mobile) return {{-6.,-30.,103.02}};
        if (I==PosadkaWarm::Flowers) return {{0.,-47.,103.02}};
        if (I==PosadkaWarm::Fob || I==PosadkaWarm::Blade)
        {
            const float T=N.Warm.Now==PosadkaWarm::Phase::Call ? float(N.Warm.T):0.f;
            auto P=PosadkaWarm::KeyMotion::Fob(T);
            const bool Swings=I==PosadkaWarm::Blade;
            const float Twist=PosadkaWarm::KeyMotion::Turn(T);
            if (Swings) P=P+PosadkaWarm::KeyMotion::Rotate(PosadkaWarm::KeyMotion::Pivot,Twist);
            return {{P.X,P.Y,P.Z},90.+Twist,Swings ? PosadkaWarm::KeyMotion::Pitch(T):0.f};
        }
        if (I==PosadkaWarm::Interior)
        {
            const auto M=PosadkaWarm::DriverSeat;
            return {{M.X,M.Y,M.Z},M.Yaw};
        }
        if (I==PosadkaWarm::Bronze) return {{3.,-3.,103.02},-18.};
        if (I==PosadkaWarm::Bill || I==PosadkaWarm::Marked) return {{-5.,21.,103.02},-7.};
        if (I==PosadkaWarm::Wrap) return {{7.,43.,103.02},11.};
        if (I==PosadkaWarm::Tea) return {{-7.,-48.,103.02}};
        if (I==PosadkaWarm::Refund || I==PosadkaWarm::Mic) return {{-6.,-23.,103.02},8.};
        return {{}};
    }
    if (N.Number==36)
    {
        if (!I) return {{}};
        const auto P=PosadkaSpot::Set::Rest(I==1);
        const double Lift=I==N.Spot.Pick ? PosadkaSpot::Rise(N.Spot)*PosadkaSpot::Set::Lift:0.;
        return {{P.X,P.Y,P.Z+Lift}};
    }
    if (N.Number==34)
    {
        if (I==1) return {{-15.,-10.,105.},-12.};
        if (I==2) return {{-15.,10.,105.},12.};
        return {{}};
    }
    if (N.Number==33)
    {
        if (I>=4)
        {
            const auto M=PosadkaCheckout::Masks::At(N.Escape,I-4);
            return {M.P,M.Yaw,M.Pitch};
        }
        if (I==2) return {{0.,0.,PosadkaCheckout::Set::Lift*(1.-N.Escape.Closed())}};
        if (I==3) return {{-13.,0.,40.4}};
        return {{}};
    }
    if (N.Number==30)
    {
        const auto M=PosadkaDelights::Prop(N.Show,I);
        return {M.P,M.Yaw,M.Pitch};
    }
    if (N.Number==29) return I==1 ? Prop{{126.6,0.,105.07},0.,-90.}:Prop{{}};
    if (N.Number==28 && I==Reception) return {{112.,49.,76.02}};
    if (N.Number==28 && I==Bird)
    {
        const double D=N.Trip.Now==PosadkaDawn::Phase::Bird ? 1.-PosadkaDawn::Ease(N.Trip.T/.24):0.;
        return {{104.,14.,76.+3.8*D},-21.};
    }
    switch (I)
    {
    case Torch:return {{-8.,-18.,105.02}};
    case Tag:
        return N.Lobby() ? Prop{{-4.-11.*Ease((N.T-.30)/.49),0.,105.02}}:Prop{{86.,-37.,76.02},23.};
    case ClosedCase: return {{110.,42.,12.38}};
    case Slider:
    {
        // Бегунок один раз спотыкается о подкладку и коротко идёт назад.
        const double T=N.Now==Step::Unzip ? N.T:0.;
        const double D=12.*Ease((T-.25)/.26)-1.2*Ease((T-.51)/.085)+17.2*Ease((T-.63)/.36);
        return {{117.7,28.+D,100.20}};
    }
    case OpenCase:return {{118.,42.,76.}};
    case Bird:return {{104.,14.,76.},-21.};
    case Drive:return {{96.,-17.,76.491},-18.,-90.};
    case Memo:return {{88.,-6.,77.05},12.,-90.};
    default:return {{}};
    }
}
inline bool Visible(const Night& N,int I)
{
    if (N.Number==57) return PosadkaEight::Set::Visible(N.Eight,I);
    if (N.Number==56) return PosadkaBrace::Set::Visible(N.Brace,I);
    if (N.Number==55)
        return I<PosadkaCourtesy::Set::Count || PosadkaCourtesy::Hand::Visible(N.Courtesy);
    if (N.Number==54)
        return I<PosadkaBusStop::BusParts || PosadkaBusStop::Desk::Show(N.BusStop,I-PosadkaBusStop::BusParts);
    if (N.Number==93) return PosadkaSummit::Visible(N.Summit,I);
    if (N.Number==91) return PosadkaDesk::Visible(N.Desk,I);
    if (N.Number==90) return PosadkaPardon::Visible(N.Pardon,I);
    if (N.Number==89) return PosadkaLanding::Visible(N.Landing,I);
    if (N.Number==88) return PosadkaRotor::Visible(N.Rotor,I);
    if (N.Number==87) return PosadkaRocco::Visible(N.Rocco,I);
    if (N.Number==86) return PosadkaRoof::Visible(N.Roof,I);
    if (N.Number==85) return PosadkaGrace::Visible(N.Grace,I);
    if (N.Number==84) return PosadkaPrice::Visible(N.Price,I);
    if (N.Number==83) return PosadkaWharf::Visible(N.Wharf,I);
    if (N.Number==82) return PosadkaGift::Visible(N.Gift,I);
    if (N.Number==80) return PosadkaReel::Visible(N.Reel,I);
    if (N.Number==79) return PosadkaHalt::Visible(N.Halt,I);
    if (N.Number==78) return PosadkaSpool::Visible(N.Spool,I);
    if (N.Number==77) return PosadkaLot::Visible(N.Lot,I);
    if (N.Number==76) return PosadkaSilence::Visible(N.Silence,I);
    if (N.Number==75) return PosadkaPier::Visible(N.Pier,I);
    if (N.Number==74) return PosadkaBackwater::Visible(N.Backwater,I);
    if (N.Number==73) return PosadkaApron::Visible(N.Apron,I);
    if (N.Number==72) return PosadkaCargo::Visible(N.Cargo,I);
    if (N.Number==71) return PosadkaRelay::Visible(N.Relay,I);
    if (N.Number==70) return PosadkaMidnight::Visible(N.Midnight,I);
    if (N.Number==69) return PosadkaAirlift::Visible(N.Airlift,I);
    if (N.Number==68) return PosadkaLeft::Visible(N.Left,I);
    if (N.Number==67) return PosadkaMeet::Visible(N.Meet,I);
    if (N.Number==66) return PosadkaScore::Visible(N.Score,I);
    if (N.Number==65) return PosadkaHeir::Visible(N.Heir,I);
    if (N.Number==64) return PosadkaCinema::Visible(N.Cinema,I);
    if (N.Number==63) return PosadkaSolo::Visible(N.Solo,I);
    if (N.Number==62) return PosadkaTour::Visible(N.Tour,I);
    if (N.Number==60) return PosadkaSuite::Visible(N.Suite,I);
    if (N.Number==59) return PosadkaFund::Visible(N.Pool,I);
    if (N.Number==52)
    {
        namespace A=PosadkaAdvance;
        const auto& V=N.Fund;
        if (I==A::Slip) return (V.Pick==1 || V.Pick==2) &&
            (V.Now==A::Phase::Review || (V.Now==A::Phase::Answer && V.T>=3.86));
        if (I==A::Live) return V.Now==A::Phase::Live ||
            (V.Now==A::Phase::Trial && V.Gain==V.Need() && V.T>=2.);
        if (V.Now==A::Phase::Review && ((I==A::Woofer && V.Pick==1) || (I==A::Kit && V.Pick==2))) return false;
        return true;
    }
    if (N.Number==51)
    {
        if (I==PosadkaStudio::Card) return N.Studio.Pick>0 && N.Studio.Pick!=2;
        if (I==PosadkaStudio::Solo) return N.Studio.Pick==2 || N.Studio.Now==PosadkaStudio::Phase::Choose;
        return true;
    }
    if (N.Number==50) return true;
    if (N.Number==49) return PosadkaContract::Show(N.Contract,I);
    if (N.Number==48) return I<2 || (I==2 && !N.Concert.Single) || (I==3 && N.Concert.Coin) || (I==4 && N.Concert.Tow);
    if (N.Number==45) return PosadkaSpare::Show(N.Change,I);
    if (N.Number==44) return PosadkaLatch::Show(N.Knock,I);
    if (N.Number==43) return PosadkaWall::Show(N.Dub,I);
    if (N.Number==42) return PosadkaMothersYard::Show(N.Visit,I);
    if (N.Number==41) return PosadkaDuet::Show(N.Showcase,I);
    if (N.Number==40) return PosadkaProof::Show(N.Proof,I);
    if (N.Number==39) return PosadkaAppraisal::Show(N.Appraisal,I);
    if (N.Number==38) return PosadkaMarket::Show(N.Market,I);
    if (N.Number==37) return PosadkaWarm::Show(N.Warm,I);
    if (N.Number==36 || N.Number==34) return I>=0 && I<3;
    if (N.Number==33)
    {
        if (I>=4) return I<PartCount(N) && N.Escape.Closed()<1.;
        return I>=0 && (I<3 || N.Escape.Now<PosadkaCheckout::Phase::Clear);
    }
    if (N.Number==30) return I>=0 && I<PosadkaDelights::Total;
    if (N.Number==29) return I==0 || I==1;
    if (N.Number==28)
        return I==Suite || I==Reception || I==Memo || (I==Bird && N.Trip.Now>=PosadkaDawn::Phase::Bird);
    const bool Open=N.Number==24 && N.Now!=Step::Bag && N.Now!=Step::Unzip;
    switch (I)
    {
    case Reception:case Torch:return N.Lobby();
    case Suite:return !N.Lobby();
    case Tag:return N.Now==Step::Key || !N.Lobby();
    case ClosedCase:case Slider:return !N.Lobby() && !Open;
    case OpenCase:case Bird:case Drive:return Open;
    case Memo:return Open && N.Carry;
    default:return false;
    }
}
inline double Power(const Night& N)
{
    if (!N.Lobby()) return 1.;
    if (N.Now==Step::Key) return .18+.82*Ease(N.T/.24);
    if (N.Now==Step::Wire) return .14+.60*Ease(N.Held/.65);
    return .12;
}
struct Lamp {Point P;float R,G,B,Flux,Range;bool Lobby;};
inline constexpr Lamp Lamps[]={
    {{10,-67,130},1.f,.57f,.26f,247.f,222.f,true},
    {{74,-10,228},1.f,.8f,.54f,754.f,352.f,true},
    {{-111,90,184},.36f,.59f,1.f,258.f,329.f,true},
    {{126,-53,97},1.f,.55f,.21f,234.f,231.f,false},
    {{-4,-87,176},1.f,.69f,.42f,175.f,235.f,false},
    {{151,114,170},.32f,.54f,1.f,375.f,327.f,false},
    {{-109,78,224},.65f,.79f,1.f,125.f,254.f,false},
    {{-6.9,-18,111.2},.78f,.88f,1.f,21.f,130.f,true},
    {{80,62,214},1.f,.79f,.61f,116.f,222.f,false}
};
inline constexpr Lamp BalconyLamps[]={
    {{-184,-61,225},1.f,.61f,.31f,320.f,256.f,false},
    {{-184,61,225},1.f,.61f,.31f,270.f,256.f,false},
    {{194,-114,236},1.f,.80f,.58f,1170.f,541.f,false},
    {{-15,193,228},.54f,.73f,1.f,825.f,440.f,false},
    {{210,4,134},.89f,.94f,1.f,208.f,333.f,false},
    {{-43,470,240},.56f,.70f,1.f,1200.f,920.f,false},
    {{-43,-470,240},.56f,.70f,1.f,1200.f,920.f,false}
};
inline constexpr Lamp ClubLamps[]={
    {{-215,126,193},1.f,.46f,.18f,690.f,315.f,true},
    {{64,-84,140},1.f,.64f,.31f,140.f,252.f,true},
    {{64,84,140},1.f,.66f,.38f,145.f,260.f,true},
    {{-86,-129,212},.37f,.59f,1.f,1380.f,453.f,true},
    {{297,-166,98},1.f,.28f,.10f,1430.f,430.f,true},
    {{297,166,98},1.f,.34f,.53f,1310.f,410.f,true},
    {{390,-194,342},1.f,.061f,.24f,2100.f,572.f,true},
    {{390,194,342},.24f,.23f,1.f,2450.f,572.f,true},
    {{102,-20,240},1.f,.81f,.64f,915.f,350.f,true},
    {{330,31,338},1.f,.81f,.62f,1850.f,395.f,true}
};
// Стойка остаётся на месте. При закрывании роллеты свет фар гаснет,
// аварийная лампа выделяет кнопку, лица видны в свете настольной лампы.
inline constexpr Lamp Office[]={
    {{75.,19.,237.},1.f,.79f,.58f,1280.f,368.f,false},
    {{-132.,114.,220.},.36f,.68f,1.f,1450.f,379.f,false},
    {{75.,-42.,237.},1.f,.75f,.57f,835.f,320.f,false},
    {{-36.,-227.,165.},.42f,.59f,1.f,1030.f,363.f,false},
    {{-189.,-113.,217.},1.f,.42f,.14f,835.f,277.f,false}
};
inline constexpr Lamp Summer[]={
    {{145.,-125.,300.},1.f,.72f,.52f,3200.f,525.f,false},
    {{145.,125.,300.},.54f,.74f,1.f,3210.f,525.f,false},
    {{-145.,-160.,245.},1.f,.44f,.21f,1970.f,390.f,false},
    {{-145.,160.,245.},1.f,.49f,.26f,1760.f,390.f,false},
    {{-120.,0.,300.},.67f,.8f,1.f,1080.f,300.f,false},
    {{127.,-163.,16.},.97f,.19f,.08f,465.f,236.f,false},
    {{127.,163.,16.},.09f,.68f,1.f,445.f,236.f,false}
};
inline constexpr Lamp SpareBench[]={
    {{62.,-53.,253.},.68f,.82f,1.f,1060.f,430.f,false},
    {{42.,68.,201.},1.f,.75f,.51f,595.f,278.f,false},
    {{112.,-140.,151.},1.f,.78f,.59f,440.f,315.f,false},
    {{-93.,39.,189.},.6f,.72f,1.f,128.f,207.f,false},
    {{132.,-295.,235.},.77f,.9f,1.f,1180.f,310.f,false},
    {{1175.,-13.,27.},1.f,.82f,.65f,71.f,112.f,false}
};
inline constexpr Lamp LatchBench[]={
    {{46.,-33.,246.},.68f,.82f,1.f,1050.f,417.f,false},
    {{29.,25.,185.},1.f,.75f,.51f,132.f,254.f,false},
    {{144.,-126.,164.},1.f,.76f,.58f,485.f,350.f,false},
    {{-29.,106.,189.},.56f,.66f,1.f,25.f,149.f,false},
    {{82.,-290.,208.},.77f,.9f,1.f,975.f,299.f,false}
};
inline constexpr Lamp WallBench[]={
    {{46.,-33.,246.},.68f,.82f,1.f,1040.f,417.f,false},
    {{156.,174.,163.},1.f,.54f,.21f,806.f,463.f,false},
    {{144.,-126.,164.},1.f,.76f,.58f,475.f,350.f,false},
    {{-29.,106.,189.},.56f,.66f,1.f,25.f,149.f,false},
    {{82.,-290.,208.},.77f,.9f,1.f,975.f,299.f,false}
};
inline constexpr Lamp LetterYard[]={
    {{-181.,-85.,202.},1.f,.55f,.24f,1540.f,571.f,false},
    {{135.,-145.,279.},.46f,.61f,1.f,2300.f,590.f,false},
    {{-191.,-180.,166.},1.f,.53f,.29f,410.f,350.f,false},
    {{-191.,180.,166.},1.f,.53f,.29f,460.f,350.f,false},
    {{79.,83.,214.},1.f,.74f,.52f,660.f,330.f,false},
    {{142.,-12.,144.},1.f,.86f,.7f,539.f,378.f,false},
    {{-42.,69.,155.},.75f,.82f,1.f,196.f,181.f,false}
};
inline constexpr Lamp DuetHall[]={
    {{107.,-175.,330.},1.f,.69f,.46f,2740.f,575.f,false},
    {{107.,175.,330.},.68f,.8f,1.f,2500.f,575.f,false},
    {{-136.,-247.,260.},.45f,.71f,1.f,2430.f,454.f,false},
    {{-136.,247.,260.},1.f,.48f,.2f,1850.f,454.f,false},
    {{-187.,-116.,36.},1.f,.32f,.18f,920.f,440.f,false},
    {{-187.,116.,36.},1.f,.37f,.2f,910.f,440.f,false},
    {{188.,0.,169.},1.f,.84f,.72f,660.f,377.f,false},
    {{-110.,0.,285.},1.f,.81f,.49f,945.f,255.f,false}
};
inline constexpr Lamp DuetLobby[]={
    {{20.,-108.,264.},1.f,.69f,.46f,1460.f,575.f,false},
    {{20.,108.,264.},.68f,.8f,1.f,1290.f,575.f,false},
    {{-154.,-145.,198.},.45f,.71f,1.f,886.f,454.f,false},
    {{-154.,145.,198.},1.f,.48f,.2f,846.f,454.f,false},
    {{-70.,-198.,64.},1.f,.32f,.18f,197.f,440.f,false},
    {{-70.,198.,64.},1.f,.37f,.2f,192.f,440.f,false},
    {{172.,0.,192.},1.f,.84f,.72f,903.f,377.f,false},
    {{-118.,0.,207.},1.f,.81f,.49f,367.f,255.f,false}
};
inline constexpr Lamp ProofLamps[]={
    {{-56.,-72.,268.},1.f,.69f,.47f,1310.f,443.f,false},
    {{-56.,72.,268.},.66f,.88f,1.f,1180.f,443.f,false},
    {{-319.,-192.,268.},.29f,.55f,.93f,2760.f,478.f,false},
    {{-319.,192.,268.},.98f,.59f,.31f,2380.f,476.f,false},
    {{219.,-192.,268.},.37f,.64f,1.f,2660.f,483.f,false},
    {{219.,192.,268.},1.f,.78f,.51f,2780.f,483.f,false},
    {{18.,0.,155.},.56f,.83f,1.f,98.f,182.f,false},
    {{-3.,0.,119.},.19f,.81f,.94f,21.f,98.f,false}
};
inline constexpr Lamp AppraisalLamps[]={
    {{6.,83.,130.},1.f,.61f,.28f,149.f,172.f,false},
    {{-16.,-71.,208.},1.f,.81f,.60f,443.f,295.f,false},
    {{18.,-192.,205.},.99f,.51f,.22f,552.f,249.f,false},
    {{18.,192.,205.},.99f,.51f,.22f,568.f,252.f,false},
    {{-201.,8.,240.},.42f,.68f,1.f,1338.f,431.f,false},
    {{25.,11.,201.},.68f,.97f,.86f,168.f,162.f,false},
    {{-276.,-175.,187.},.48f,.74f,1.f,1458.f,352.f,false},
    {{-308.,203.,191.},1.f,.58f,.36f,775.f,307.f,false}
};
inline constexpr Lamp MarketLamps[]={
    {{147.,0.,287.},1.f,.77f,.53f,334.f,286.f,false},
    {{147.,-330.,287.},.56f,.77f,1.f,347.f,286.f,false},
    {{147.,330.,287.},1.f,.65f,.32f,363.f,286.f,false},
    {{190.,84.,186.},1.f,.79f,.53f,193.f,166.f,false},
    {{26.,-21.,258.},.55f,.77f,1.f,1292.f,428.f,false},
    {{104.,-205.,195.},1.f,.56f,.26f,639.f,242.f,false},
    {{93.,248.,234.},.44f,.72f,1.f,1184.f,416.f,false},
    {{-285.,-608.,385.},.43f,.66f,1.f,6120.f,793.f,false}
};
inline constexpr Lamp WarmLamps[]={
    {{137.,91.,222.},1.f,.64f,.36f,1170.f,336.f,false},
    {{137.,-91.,222.},1.f,.64f,.36f,1170.f,336.f,false},
    {{236.,85.,158.},1.f,.28f,.07f,338.f,163.f,false},
    {{210.,0.,211.},.8f,.94f,1.f,773.f,254.f,false},
    {{-125.,-357.,307.},.41f,.69f,1.f,2980.f,639.f,false},
    {{-92.,42.,218.},1.f,.80f,.61f,940.f,318.f,false},
    {{-123.,-90.,173.},.43f,.66f,1.f,383.f,261.f,false},
    {{300.,550.,229.},1.f,.58f,.24f,825.f,322.f,false},
    {{300.,-550.,229.},.40f,.69f,1.f,695.f,305.f,false}
};
inline constexpr Lamp SpotLamps[]={
    {{-271.,364.,173.},1.f,.64f,.36f,2950.f,545.f,false},
    {{-271.,-364.,173.},.42f,.77f,1.f,2950.f,545.f,false},
    {{78.,842.,385.},1.f,.81f,.56f,4650.f,936.f,false},
    {{78.,-842.,385.},.57f,.95f,1.f,4650.f,936.f,false},
    {{-342.,-132.,275.},1.f,.77f,.55f,1210.f,633.f,false},
    {{-129.,234.,256.},.48f,.76f,1.f,1470.f,688.f,false}
};
inline constexpr Lamp HomeLamps[]={
    {{-73.,-26.,239.},1.f,.70f,.44f,530.f,362.f,false},
    {{8.,21.,177.},.47f,.69f,1.f,234.f,243.f,false},
    {{-52.,138.,207.},1.f,.53f,.25f,351.f,235.f,false},
    {{-178.,-25.,143.},.64f,.74f,1.f,153.f,234.f,false}
};
inline constexpr Lamp ExitLamps[]={
    {{10,-67,149},1.f,.57f,.26f,286.f,234.f,false},
    {{-49,-25,234},1.f,.78f,.51f,525.f,382.f,false},
    {{-184,107,191},.35f,.67f,1.f,554.f,285.f,false},
    {{-184,-114,160},1.f,.21f,.08f,141.f,158.f,false},
    {{-447,-45,75},.84f,.92f,1.f,3260.f,552.f,false},
    {{-594,227,234},1.f,.56f,.23f,1910.f,644.f,false}
};
// Базарная. Пара подвесов, отражение от окна, меню и свет на вывеске напротив.
inline constexpr Lamp Supper[]={
    {{69.,-66.,222.},1.f,.72f,.48f,613.f,320.f,false},
    {{69.,66.,222.},1.f,.74f,.51f,582.f,320.f,false},
    {{-140.,0.,190.},.35f,.63f,1.f,1380.f,420.f,false},
    {{-64.,173.,196.},1.f,.57f,.32f,379.f,239.f,false},
    {{-304.,-14.,219.},.46f,.72f,1.f,946.f,285.f,false}
};
// Верхний рассеиватель, лампа над журналом и отблеск красного табло на затылках.
inline constexpr Lamp WorkshopBay[]={
    {{65.,-72.,266.},.85f,.91f,1.f,1070.f,412.f,false},
    {{65.,72.,266.},1.f,.84f,.63f,986.f,412.f,false},
    {{-216.,-127.,222.},1.f,.56f,.24f,731.f,367.f,false},
    {{-63.,148.,216.},.41f,.71f,1.f,582.f,313.f,false},
    {{116.,-6.,186.},.97f,.83f,.71f,318.f,252.f,false}
};
// №70. Те же плафоны, что над общаком. Подсветка двух телефонов и окантовки кнопки.
inline constexpr Lamp MidnightBay[]={
    WorkshopBay[0],WorkshopBay[1],WorkshopBay[2],WorkshopBay[3],WorkshopBay[4],
    {{49.,-34.,103.},1.f,.135f,.042f,12.f,41.f,false},
    {{52.,32.,102.},.18f,.67f,1.f,5.f,43.f,false},
    {{52.,-9.,102.},1.f,.28f,.12f,4.f,35.f,false}
};
// №69. Над формой работает лампа кассира, прожектор обводит силуэт.
// Два дальних источника освещают ворота. Красный огонь мигает на полосе.
inline constexpr Lamp Airfield[]={
    {{78.,81.,210.},.73f,.87f,1.f,684.f,379.f,false},
    {{70.,-64.,128.},1.f,.65f,.32f,81.f,143.f,false},
    {{-72.,-91.,246.},1.f,.65f,.33f,1170.f,441.f,false},
    {{-265.,179.,251.},.38f,.69f,1.f,1122.f,462.f,false},
    {{-270.,-187.,276.},.37f,.72f,1.f,972.f,458.f,false},
    {{97.,-36.,175.},1.f,.83f,.72f,247.f,264.f,false},
    {{78.,-22.,112.},.06f,1.f,.57f,12.f,39.f,false},
    {{-21.,115.,194.},1.f,.12f,.038f,341.f,252.f,false}
};
// №71. У радиостанции на столе горит индикатор несущей.
// При записи ответа загорается красный свет на телефоне.
inline constexpr Lamp RelayBay[]={
    Airfield[0],Airfield[1],Airfield[2],Airfield[3],Airfield[4],Airfield[5],
    {{64.,-33.,113.},.16f,.90f,.92f,8.f,39.f,false},Airfield[7],
    {{49.,-18.,111.},1.f,.14f,.06f,6.f,34.f,false},
    {{49.,21.,107.},1.f,.12f,.06f,4.f,28.f,false}
};
// №74. Свет панели, ночное небо, лампа замка, рация и отблеск воды.
inline constexpr auto SummitBay=PosadkaSummit::Lights<Lamp>();
inline constexpr auto DeskBay=PosadkaDesk::Lights<Lamp>();
inline constexpr auto PardonBay=PosadkaPardon::Lights<Lamp>();
inline constexpr auto LandingBay=PosadkaLanding::Lights<Lamp>();
inline constexpr auto RotorBay=PosadkaRotor::Lights<Lamp>();
inline constexpr auto RoccoBay=PosadkaRocco::Lights<Lamp>();
inline constexpr auto RoofBay=PosadkaRoof::Lights<Lamp>();
inline constexpr auto GraceBay=PosadkaGrace::Lights<Lamp>();
inline constexpr auto PriceBay=PosadkaPrice::Lights<Lamp>();
inline constexpr auto WharfBay=PosadkaWharf::Lights<Lamp>();
inline constexpr auto GiftBay=PosadkaGift::Lights<Lamp>();
inline constexpr auto ReelBay=PosadkaReel::Lights<Lamp>();
inline constexpr auto HaltBay=PosadkaHalt::Lights<Lamp>();
inline constexpr auto SpoolBay=PosadkaSpool::Lights<Lamp>();
inline constexpr auto LotBay=PosadkaLot::Lights<Lamp>();
inline constexpr auto SilenceBay=PosadkaSilence::Lights<Lamp>();
inline constexpr auto PierBay=PosadkaPier::Lights<Lamp>();
inline constexpr Lamp BackwaterBay[]={
    {{48.,-27.,146.},.72f,.86f,1.f,193.f,222.f,false},
    {{26.,57.,132.},1.f,.56f,.31f,133.f,197.f,false},
    {{-15.,-27.,137.},.31f,.55f,1.f,91.f,137.f,false},
    {{52.,-8.,104.},.23f,1.f,.76f,31.f,97.f,false},
    {{46.,9.,81.},1.f,.34f,.073f,69.f,58.f,false},
    {{55.,37.,96.},1.f,.45f,.16f,44.f,81.f,false},
    {{1991.,-212.,390.},.74f,.81f,1.f,312000.f,6700.f,false},
    {{87.,-261.,309.},.65f,.88f,1.f,6400.f,936.f,false}
};
// №73. Тёплый свет на пульте, синий контровой, отводы указателя,
// дежурный огонь, отсечка музыки, три вспышки за оградой.
inline constexpr Lamp ApronBay[]={
    {{81.,-75.,217.},1.f,.71f,.46f,633.f,268.f,false},
    {{-68.,101.,215.},.34f,.57f,1.f,828.f,336.f,false},
    {{-160.,-273.,131.},.16f,.48f,1.f,517.f,280.f,false},
    {{47.,47.,181.},.69f,.81f,1.f,132.f,151.f,false},
    {{142.,-82.,193.},1.f,.78f,.39f,536.f,181.f,false},
    {{49.,21.,120.},1.f,.18f,.06f,19.f,39.f,false},
    {{44.,-37.,118.},.36f,.95f,.85f,10.f,45.f,false},
    {{-94.,-135.,161.},1.f,.54f,.21f,5710.f,483.f,false}
};
// №72. Два промышленных плафона, холодный свет ворот, дежурная
// лампа у ленты. Источник слева от стойки кратко вспыхивает при выстреле.
inline constexpr Lamp CargoBay[]={
    {{66.,-71.,242.},1.f,.83f,.62f,732.f,336.f,false},
    {{72.,96.,242.},.56f,.78f,1.f,866.f,363.f,false},
    {{-210.,-109.,209.},.41f,.65f,1.f,917.f,382.f,false},
    {{-166.,201.,223.},1.f,.41f,.17f,682.f,393.f,false},
    {{111.,-3.,178.},1.f,.82f,.71f,242.f,258.f,false},
    {{87.,-68.,137.},1.f,.22f,.023f,156.f,129.f,false},
    {{48.,39.,111.},.26f,.94f,.75f,6.f,38.f,false},
    {{45.,-122.,167.},1.f,.49f,.18f,2980.f,369.f,false}
};
// №68. У пустого места свет приглушён, голубой отблеск трекера
// следует за воспроизведением, тёплый индикатор за стуком по крыше.
inline constexpr Lamp Broadcast[]={
    {{53.,-78.,244.},.74f,.9f,1.f,813.f,353.f,false},
    {{61.,61.,246.},1.f,.75f,.49f,597.f,350.f,false},
    {{-129.,-31.,196.},1.f,.13f,.058f,717.f,321.f,false},
    {{-57.,138.,218.},.37f,.66f,1.f,357.f,291.f,false},
    {{91.,-26.,172.},1.f,.82f,.63f,215.f,221.f,false},
    {{54.,-52.,113.},.17f,.66f,1.f,14.f,54.f,false},
    {{93.,-46.,108.},1.f,.39f,.083f,15.f,44.f,false}
};
inline constexpr Lamp Booth[]={
    {{55.,-74.,249.},.72f,.88f,1.f,862.f,372.f,false},
    {{55.,74.,249.},1.f,.84f,.65f,771.f,372.f,false},
    {{-154.,0.,203.},1.f,.13f,.07f,684.f,345.f,false},
    {{-57.,138.,218.},.37f,.66f,1.f,472.f,310.f,false},
    {{116.,14.,189.},1.f,.78f,.56f,299.f,268.f,false}
};
// Осенние сумерки. Под навесом два плафона, у дороги натриевый свет.
// №55. Два потолочных плафона, окно, аварийный свет и отражение от лестницы.
inline constexpr Lamp BankSteps[]={
    {{-28.,0.,266.},.81f,.92f,1.f,1060.f,396.f,false},
    {{138.,50.,266.},.8f,.92f,1.f,1390.f,420.f,false},
    {{12.,-205.,167.},1.f,.71f,.44f,780.f,377.f,false},
    {{-184.,52.,210.},1.f,.15f,.045f,358.f,345.f,false},
    {{175.,138.,173.},.36f,.61f,1.f,560.f,349.f,false}
};
// №57. Между голосами остаётся опущенная штора. Раздельный свет двух сторон.
inline constexpr Lamp CountRoom[]={
    {{-76.,-26.,193.},1.f,.76f,.48f,530.f,198.f,false},
    {{134.,-5.,204.},.68f,.79f,1.f,660.f,213.f,false},
    BankSteps[2],BankSteps[3],BankSteps[4],
    {{-71.,-8.,115.},.42f,1.f,.81f,9.f,61.f,false}
};
inline constexpr Lamp Shelter[]={
    {{57.,-36.,228.},.93f,.95f,1.f,710.f,346.f,false},
    {{172.,-325.,508.},1.f,.63f,.35f,9150.f,955.f,false},
    {{-95.,70.,230.},.63f,.79f,1.f,384.f,310.f,false},
    {{190.,239.,345.},.61f,.77f,1.f,3950.f,725.f,false},
    {{550.,-98.,478.},.46f,.62f,1.f,4100.f,878.f,false}
};
// №67. Раздельные холодный и тёплый ключи над автомобилями. Последние
// три источника подсвечивают рейку, место поломки и затылок Утюга.
inline constexpr Lamp NightMeet[]={
    {{-254.,-378.,229.},.39f,.77f,1.f,3440.f,579.f,false},
    {{-239.,404.,207.},1.f,.48f,.21f,3120.f,554.f,false},
    {{78.,842.,385.},1.f,.53f,.35f,5360.f,936.f,false},
    {{78.,-842.,385.},.48f,.85f,1.f,5420.f,936.f,false},
    {{-315.,-74.,230.},1.f,.77f,.59f,813.f,374.f,false},
    {{198.,0.,265.},.72f,.89f,1.f,2490.f,563.f,false},
    {{-151.,-339.,46.},.95f,.98f,1.f,49.f,114.f,false},
    {{-219.,182.,48.},1.f,.83f,.67f,88.f,138.f,false},
    {{-87.,64.,192.},.52f,.81f,1.f,483.f,338.f,false}
};
// №66. Предрассветный свет от ставни. Центр последней тёплой
// лампы движется у нижнего края корзины, по оси колбы.
inline constexpr Lamp Workshop[]={
    {{86.,-11.,225.},1.f,.74f,.49f,584.f,350.f,false},
    {{-132.,114.,220.},.36f,.68f,1.f,927.f,379.f,false},
    {{79.,94.,237.},.58f,.78f,1.f,405.f,320.f,false},
    {{-36.,-227.,165.},.42f,.59f,1.f,1030.f,363.f,false},
    {{-189.,-113.,217.},1.f,.42f,.14f,791.f,277.f,false},
    {{56.435,35.565,95.6},1.f,.76f,.52f,19.f,103.f,false},
    {{46.,66.,103.},.38f,.78f,1.f,1.25f,68.f,false}
};
// №65. Сумерки у Кубены. Холодное небо, фонари у троса, отражение
// воды и локальная подсветка диктофона и телефона.
inline constexpr Lamp Riverside[]={
    {{47.,-29.,237.},1.f,.68f,.43f,1357.f,483.f,false},
    {{34.,151.,248.},.43f,.68f,1.f,1046.f,503.f,false},
    {{-403.,1.,244.},1.f,.51f,.22f,2194.f,714.f,false},
    {{-1612.,6.,215.},1.f,.58f,.23f,3883.f,1228.f,false},
    {{65.,-12.,182.},.74f,.94f,1.f,442.f,145.f,false},
    {{-141.,103.,153.},.43f,.83f,1.f,33.f,67.f,false},
    {{-3997.,519.,782.},.52f,.77f,1.f,61569.f,6395.f,false},
    {{-8300.,1961.,838.},1.f,.62f,.38f,131270.f,6835.f,false},
    {{-8695.,556.,2754.},1.f,.71f,.58f,490620.f,13200.f,false}
};
// №64. Портал, фонарь проектора, лампы архивных полок и три источника в записи.
inline constexpr Lamp Projection[]={
    {{91.,-63.,203.},.57f,.84f,1.f,891.f,326.f,false},
    {{79.,98.,194.},1.f,.71f,.49f,728.f,347.f,false},
    {{-51.,0.,157.},.57f,.84f,1.f,306.f,217.f,false},
    {{-184.,-54.,179.},1.f,.42f,.17f,518.f,292.f,false},
    {{-178.,53.,196.},1.f,.56f,.22f,461.f,289.f,false},
    {{679.,-159.,252.},1.f,.74f,.52f,1400.f,475.f,false},
    {{611.,71.,138.},.52f,.74f,1.f,815.f,437.f,false},
    {{699.,178.,206.},1.f,.69f,.47f,193.f,133.f,false},
    {{488.,85.,126.},1.f,.51f,.22f,1512.f,426.f,false}
};
// №63. Два ключевых, два контровых, вывеска, рампа, партер и экран.
inline constexpr Lamp ConcertHall[]={
    {{139.,-123.,294.},1.f,.73f,.51f,2770.f,520.f,false},
    {{139.,123.,294.},.61f,.78f,1.f,2490.f,520.f,false},
    {{-138.,-156.,241.},1.f,.31f,.093f,1720.f,380.f,false},
    {{-138.,156.,241.},.14f,.71f,1.f,1650.f,380.f,false},
    {{-124.,0.,296.},1.f,.73f,.48f,1010.f,325.f,false},
    {{127.,-163.,16.},1.f,.24f,.083f,640.f,246.f,false},
    {{127.,163.,16.},.04f,.71f,1.f,630.f,246.f,false},
    {{292.,-26.,206.},1.f,.69f,.5f,510.f,305.f,false},
    {{40.,-101.,123.},.49f,.85f,1.f,13.f,74.f,false}
};
inline constexpr Lamp Breakfast[]={
    {{85.,-105.,226.},1.f,.75f,.51f,652.f,339.f,false},
    {{76.,107.,221.},1.f,.89f,.76f,514.f,322.f,false},
    {{-92.,2.,183.},.58f,.76f,1.f,786.f,376.f,false},
    {{-160.,-135.,243.},1.f,.78f,.49f,237.f,295.f,false}
};
// «Север». Один комплект для стойки, второй — для номера. Они
// переключаются на склейке, одновременно светят четыре источника.
inline constexpr Lamp Hotel[]={
    {{70.,-110.,232.},1.f,.76f,.53f,782.f,350.f,true},
    {{92.,120.,239.},.77f,.85f,1.f,672.f,332.f,true},
    {{-146.,50.,215.},1.f,.59f,.32f,451.f,265.f,true},
    {{124.,-14.,157.},1.f,.84f,.67f,105.f,208.f,true},
    {{-136.,-120.,157.},.32f,.56f,1.f,438.f,315.f,false},
    {{68.,84.,185.},1.f,.66f,.39f,347.f,296.f,false},
    {{-182.,137.,167.},1.f,.47f,.19f,205.f,243.f,false},
    {{99.,-51.,116.},.51f,.72f,1.f,59.f,186.f,false}
};
inline std::span<const Lamp> Lights(const Night& N)
{
    if (N.Number==93) return std::span<const Lamp>(SummitBay).first(N.Summit.NeedsCar() ? SummitBay.size():PosadkaSummit::DawnLight);
    if (N.Number==91) return DeskBay;
    if (N.Number==90) return PardonBay;
    if (N.Number==89) return LandingBay;
    if (N.Number==88) return RotorBay;
    if (N.Number==87) return RoccoBay;
    if (N.Number==86) return RoofBay;
    if (N.Number==85) return GraceBay;
    if (N.Number==84) return PriceBay;
    if (N.Number==83) return WharfBay;
    if (N.Number==82) return GiftBay;
    if (N.Number==80) return ReelBay;
    if (N.Number==79) return HaltBay;
    if (N.Number==78) return SpoolBay;
    if (N.Number==77) return LotBay;
    if (N.Number==76) return SilenceBay;
    if (N.Number==75) return PierBay;
    if (N.Number==74) return BackwaterBay;
    if (N.Number==73) return ApronBay;
    if (N.Number==72) return CargoBay;
    if (N.Number==71) return RelayBay;
    if (N.Number==70) return MidnightBay;
    if (N.Number==69) return Airfield;
    if (N.Number==68) return Broadcast;
    if (N.Number==67) return NightMeet;
    if (N.Number==66) return Workshop;
    if (N.Number==65) return Riverside;
    if (N.Number==64) return Projection;
    if (N.Number==63) return ConcertHall;
    if (N.Number==62) return Breakfast;
    if (N.Number==60) return Hotel;
    if (N.Number==57) return CountRoom;
    if (N.Number==56 || N.Number==55) return BankSteps;
    if (N.Number==54) return Shelter;
    if (N.Number==59 || N.Number==52) return WorkshopBay;
    if (N.Number==51) return Booth;
    if (N.Number==50) return Supper;
    if (N.Number==49) return Office;
    if (N.Number==48) return Summer;
    if (N.Number==45) return SpareBench;
    if (N.Number==44) return LatchBench;
    if (N.Number==43) return WallBench;
    if (N.Number==42) return LetterYard;
    if (N.Number==41) return PosadkaDuet::Backstage(N.Showcase) ? std::span<const Lamp>(DuetLobby):std::span<const Lamp>(DuetHall);
    if (N.Number==40) return ProofLamps;
    if (N.Number==39) return AppraisalLamps;
    if (N.Number==38) return MarketLamps;
    if (N.Number==37) return WarmLamps;
    if (N.Number==36) return SpotLamps;
    if (N.Number==34) return HomeLamps;
    if (N.Number==33) return ExitLamps;
    if (N.Number==30) return ClubLamps;
    if (N.Number==29) return BalconyLamps;
    return Lamps;
}
inline Point LightPosition(const Night& N,int I)
{
    if (N.Number==37 && N.Warm.Now==PosadkaWarm::Phase::Watch)
    {
        // На обратном плане крыша закрывает лампы киоска. Свет из
        // проёма, отражение телефона и узкая полоса от заднего окна.
        if (I==0) return {57.,-26.,158.};
        if (I==6) return {31.,39.,125.};
        if (I==5) return {-22.,21.,159.};
    }
    if (N.Number==93) return PosadkaSummit::LightAt(N.Summit,I,Lights(N)[I].P);
    return N.Number==66 && I==PosadkaScore::MovingLight ? PosadkaScore::Bulb(N.Score):Lights(N)[I].P;
}
inline bool Shadows(const Night& N,int I){return N.Number==93 ? (I<2 || I==PosadkaDisc::RoofLamps || I==PosadkaDisc::RoofLamps+1 || I==PosadkaSummit::FinalLight+2 || I==PosadkaSummit::FinalLight+6 || I==PosadkaSummit::FinalLight+10 || I==PosadkaSummit::DawnLight || I==PosadkaSummit::DawnLight+1):(N.Number==91 || N.Number==90 || N.Number==89 || N.Number==88 || N.Number==87 || N.Number==86 || N.Number==85 || N.Number==84 || N.Number==83 || N.Number==82 || N.Number==80 || N.Number==79 || N.Number==78 || N.Number==77 || N.Number==76 || N.Number==75 || N.Number==74 || N.Number==73 || N.Number==72 || N.Number==71 || N.Number==70 || N.Number==69 || N.Number==68 || N.Number==67) ? I<2:N.Number==66 ? (I<2 || I==PosadkaScore::MovingLight):N.Number==65 ? (I<2 || I==4):N.Number==64 ? (I<2 || I==5):(N.Number==63 || N.Number==62) ? I<2:N.Number==60 ? I%4<2:N.Number==57 ? I<2:N.Number==56 ? (I==2 || I==4):(N.Number==55 || N.Number==54 || N.Number==59 || N.Number==52 || N.Number==51 || N.Number==50 || N.Number==49 || N.Number==48 || N.Number==45 || N.Number==44 || N.Number==43 || N.Number==42 || N.Number==41 || N.Number==40) ? I<2:N.Number==39 ? (I==0 || I==1):N.Number==38 ? (I==3 || I==4):N.Number==37 ? (I==0 || I==5):N.Number==36 ? I<2:N.Number==34 ? (I==0 || I==2):N.Number==33 ? (I==1 || I==4):N.Number==30 ? I>=8:N.Number==29 ? I==2:Lamps[I].P.Z<145.;}
inline float Output(const Night& N,int I)
{
    if (N.Number==93) return SummitBay[I].Flux*PosadkaSummit::Dimmer(N.Summit,I);
    if (N.Number==91) return DeskBay[I].Flux*PosadkaDesk::Dimmer(N.Desk,I);
    if (N.Number==90) return PardonBay[I].Flux*PosadkaPardon::Dimmer(N.Pardon,I);
    if (N.Number==89) return LandingBay[I].Flux*PosadkaLanding::Dimmer(N.Landing,I);
    if (N.Number==88) return RotorBay[I].Flux*PosadkaRotor::Dimmer(N.Rotor,I);
    if (N.Number==87) return RoccoBay[I].Flux*PosadkaRocco::Dimmer(N.Rocco,I);
    if (N.Number==86) return RoofBay[I].Flux*PosadkaRoof::Dimmer(N.Roof,I);
    if (N.Number==85) return GraceBay[I].Flux*PosadkaGrace::Dimmer(N.Grace,I);
    if (N.Number==84) return PriceBay[I].Flux*PosadkaPrice::Dimmer(N.Price,I);
    if (N.Number==83) return WharfBay[I].Flux*PosadkaWharf::Dimmer(N.Wharf,I);
    if (N.Number==82) return GiftBay[I].Flux*PosadkaGift::Dimmer(N.Gift,I);
    if (N.Number==80) return ReelBay[I].Flux*PosadkaReel::Dimmer(N.Reel,I);
    if (N.Number==79) return HaltBay[I].Flux*PosadkaHalt::Dimmer(N.Halt,I);
    if (N.Number==78) return SpoolBay[I].Flux*PosadkaSpool::Dimmer(N.Spool,I);
    if (N.Number==77) return LotBay[I].Flux*PosadkaLot::Dimmer(N.Lot,I);
    if (N.Number==76) return SilenceBay[I].Flux*PosadkaSilence::Dimmer(N.Silence,I);
    if (N.Number==75) return PierBay[I].Flux*PosadkaPier::Dimmer(N.Pier,I);
    if (N.Number==74) return BackwaterBay[I].Flux*PosadkaBackwater::Dimmer(N.Backwater,I);
    if (N.Number==73) return ApronBay[I].Flux*PosadkaApron::Dimmer(N.Apron,I);
    if (N.Number==72) return CargoBay[I].Flux*PosadkaCargo::Dimmer(N.Cargo,I);
    if (N.Number==71) return RelayBay[I].Flux*PosadkaRelay::Dimmer(N.Relay,I);
    if (N.Number==70) return MidnightBay[I].Flux*PosadkaMidnight::Dimmer(N.Midnight,I);
    if (N.Number==69) return Airfield[I].Flux*PosadkaAirlift::Dimmer(N.Airlift,I);
    if (N.Number==68) return Broadcast[I].Flux*PosadkaLeft::Dimmer(N.Left,I);
    if (N.Number==67) return NightMeet[I].Flux*PosadkaMeet::Dimmer(N.Meet,I);
    if (N.Number==66) return Workshop[I].Flux*PosadkaScore::Dimmer(N.Score,I);
    if (N.Number==65) return Riverside[I].Flux*PosadkaHeir::Dimmer(N.Heir,I);
    if (N.Number==64) return Projection[I].Flux*PosadkaCinema::Dimmer(N.Cinema,I);
    if (N.Number==63) return ConcertHall[I].Flux*PosadkaSolo::Dimmer(N.Solo,I);
    if (N.Number==62) return Breakfast[I].Flux;
    if (N.Number==60) return Hotel[I].Flux;
    if (N.Number==57)
    {
        if (I==5)
        {
            const auto& V=N.Eight;
            return float(CountRoom[I].Flux*(V.Good ? PosadkaFace::Beat(float(V.Since),.04f,.09f,.14f,.31f):0.f));
        }
        return CountRoom[I].Flux;
    }
    if (N.Number==56) return I<2 ? 0.f:BankSteps[I].Flux;
    if (N.Number==55)
    {
        using P=PosadkaCourtesy::Phase;
        const auto& V=N.Courtesy;
        const double T=V.Now==P::Entry ? 0.:V.Now==P::Blackout ? V.T:4.;
        // Потеря питания один раз. Окно остаётся источником света во время паузы.
        const double K=I<2 ? 1.-Ease((T-.06*I)/.38):I==3 ? Ease((T-.49)/.35):1.;
        return BankSteps[I].Flux*float(K);
    }
    if (N.Number==54) return Shelter[I].Flux;
    if (N.Number==59 || N.Number==52) return WorkshopBay[I].Flux;
    if (N.Number==51) return Booth[I].Flux;
    if (N.Number==50) return Supper[I].Flux;
    if (N.Number==49) return Office[I].Flux;
    if (N.Number==48)
    {
        using PosadkaOpenAir::Phase;
        const auto& V=N.Concert;
        if (I<5) return Summer[I].Flux;
        // Плавный акцент рампы на сигнал. Ключевой свет остаётся постоянным.
        if (V.Now==Phase::Drop || V.Now==Phase::Miss) return 0.f;
        if (V.Now!=Phase::Answer && V.Now!=Phase::Play) return .34f*Summer[I].Flux;
        const double Offset=V.T-V.Beat(V.Part());
        const double Rise=std::max(0.,1.-std::abs(Offset)/.41);
        return Summer[I].Flux*float(.16+.84*Rise*Rise);
    }
    if (N.Number==45) return SpareBench[I].Flux;
    if (N.Number==44) return LatchBench[I].Flux;
    if (N.Number==43) return WallBench[I].Flux;
    if (N.Number==42) return LetterYard[I].Flux;
    if (N.Number==41)
    {
        const double Beat=(I==2 || I==3) ? PosadkaDuet::Pulse(N.Showcase):0.;
        return Lights(N)[I].Flux*float(1.+.62*Beat);
    }
    if (N.Number==40) return ProofLamps[I].Flux;
    if (N.Number==39) return AppraisalLamps[I].Flux;
    if (N.Number==38) return MarketLamps[I].Flux;
    if (N.Number==37)
    {
        if (N.Warm.Now==PosadkaWarm::Phase::Watch)
        {
            const float T=float(N.Warm.T);
            const float Phone=PosadkaFace::Beat(T,.04f,.24f,1.32f,1.59f);
            return I==0 ? 91.f:I==6 ? 29.f+61.f*Phone:I==5 ? 39.f:0.f;
        }
        if (N.Warm.Now==PosadkaWarm::Phase::Squint && I!=6 && I!=1) return .012f*WarmLamps[I].Flux;
        return WarmLamps[I].Flux;
    }
    if (N.Number==36)
    {
        const auto& V=N.Spot;
        const float Base=SpotLamps[I].Flux;
        if (I>=4) return Base*(1.f+2.4f*float(PosadkaSpot::Flash(V)));
        const bool Main=V.Pick==(I%2+1);
        return Base*(.76f+float(PosadkaSpot::Rise(V))*(Main ? 1.62f:-.41f));
    }
    if (N.Number==34)
    {
        const auto& V=N.Home;
        const float Glow=I==2 && (V.Now==PosadkaHome::Phase::Welcome || V.Now==PosadkaHome::Phase::Review) ?
            (V.Now==PosadkaHome::Phase::Review ? 1.f:float(Ease(V.T/.4))):0.f;
        return HomeLamps[I].Flux*(1.f+1.18f*Glow);
    }
    if (N.Number==33)
    {
        const auto& V=N.Escape;
        const float Flux=ExitLamps[I].Flux;
        if (I==3) return Flux*(.18f+.82f*float(V.Closed()));
        if (I==4) return Flux*float(Ease((V.Clock-.2)/.45)*(1.-V.Closed()));
        if (I==1 && V.Now==PosadkaCheckout::Phase::Alarm)
            return Flux*float(1.-.63*Ease((V.T-1.4)/.11)+.63*Ease((V.T-1.52)/.35));
        return Flux;
    }
    if (N.Number==30)
    {
        const auto& V=N.Show;
        const float Emphasis=V.Now==PosadkaDelights::Phase::Pay && V.Choice==3 ? 1.f:float(PosadkaDelights::Pulse(V));
        return ClubLamps[I].Flux*(I==9 ? .82f+.76f*Emphasis:I==6 ? 1.f+.33f*Emphasis:1.f);
    }
    if (N.Number==29) return BalconyLamps[I].Flux;
    if (N.Number==28 && (I==5 || I==6)) return Lamps[I].Flux*(1.38f+.48f*float(Ease(N.Trip.Clock/22.)));
    if (I==1) return Lamps[I].Flux*float(Power(N));
    if (I==7) return N.Now==Step::Wire && N.Held>0. ? Lamps[I].Flux:0.f;
    return Lamps[I].Flux;
}
inline Shot Camera(const Night& N)
{
    if (N.Number==57) return PosadkaEight::Camera(N.Eight);
    if (N.Number==56) return PosadkaBrace::Camera(N.Brace);
    if (N.Number==55) return PosadkaCourtesy::Camera(N.Courtesy);
    if (N.Number==54) return PosadkaBusStop::Camera(N.BusStop);
    if (N.Number==93) return PosadkaSummit::Camera(N.Summit);
    if (N.Number==91) return PosadkaDesk::Camera(N.Desk);
    if (N.Number==90) return PosadkaPardon::Camera(N.Pardon);
    if (N.Number==89) return PosadkaLanding::Camera(N.Landing);
    if (N.Number==88) return PosadkaRotor::Camera(N.Rotor);
    if (N.Number==87) return PosadkaRocco::Camera(N.Rocco);
    if (N.Number==86) return PosadkaRoof::Camera(N.Roof);
    if (N.Number==85) return PosadkaGrace::Camera(N.Grace);
    if (N.Number==84) return PosadkaPrice::Camera(N.Price);
    if (N.Number==83) return PosadkaWharf::Camera(N.Wharf);
    if (N.Number==82) return PosadkaGift::Camera(N.Gift);
    if (N.Number==80) return PosadkaReel::Camera(N.Reel);
    if (N.Number==79) return PosadkaHalt::Camera(N.Halt);
    if (N.Number==78) return PosadkaSpool::Camera(N.Spool);
    if (N.Number==77) return PosadkaLot::Camera(N.Lot);
    if (N.Number==76) return PosadkaSilence::Camera(N.Silence);
    if (N.Number==75) return PosadkaPier::Camera(N.Pier);
    if (N.Number==74) return PosadkaBackwater::Camera(N.Backwater);
    if (N.Number==73) return PosadkaApron::Camera(N.Apron);
    if (N.Number==72) return PosadkaCargo::Camera(N.Cargo);
    if (N.Number==71) return PosadkaRelay::Camera(N.Relay);
    if (N.Number==70) return PosadkaMidnight::Camera(N.Midnight);
    if (N.Number==69) return PosadkaAirlift::Camera(N.Airlift);
    if (N.Number==68) return PosadkaLeft::Camera(N.Left);
    if (N.Number==67) return PosadkaMeet::Camera(N.Meet);
    if (N.Number==66) return PosadkaScore::Camera(N.Score);
    if (N.Number==65) return PosadkaHeir::Camera(N.Heir);
    if (N.Number==64) return PosadkaCinema::Camera(N.Cinema);
    if (N.Number==63) return PosadkaSolo::Camera(N.Solo);
    if (N.Number==62) return PosadkaTour::Camera(N.Tour);
    if (N.Number==60) return PosadkaSuite::Camera(N.Suite);
    if (N.Number==59) return PosadkaFund::Camera(N.Pool);
    if (N.Number==52) return PosadkaAdvance::Camera(N.Fund);
    if (N.Number==51) return PosadkaStudio::Camera(N.Studio);
    if (N.Number==50) return PosadkaWindow::Camera(N.Window);
    if (N.Number==49) return PosadkaContract::Camera(N.Contract);
    if (N.Number==48) return PosadkaOpenAir::Camera(N.Concert);
    if (N.Number==45) return PosadkaSpare::Camera(N.Change);
    if (N.Number==44) return PosadkaLatch::Camera(N.Knock);
    if (N.Number==43) return PosadkaWall::Camera(N.Dub);
    if (N.Number==42) return PosadkaMothersYard::Camera(N.Visit);
    if (N.Number==41) return PosadkaDuet::Camera(N.Showcase);
    if (N.Number==40) return PosadkaProof::Camera(N.Proof);
    if (N.Number==39) return PosadkaAppraisal::Camera(N.Appraisal);
    if (N.Number==38) return PosadkaMarket::Camera(N.Market);
    if (N.Number==37) return PosadkaWarm::Camera(N.Warm);
    if (N.Number==36) return PosadkaSpot::Camera(N.Spot);
    if (N.Number==34) return PosadkaHome::Camera(N.Home);
    if (N.Number==33) return PosadkaCheckout::Camera(N.Escape);
    if (N.Number==30) return PosadkaDelights::Camera(N.Show);
    if (N.Number==29) return PosadkaSteps::Camera(N.Steps);
    if (N.Number==28) return PosadkaDawn::Camera(N.Trip);
    const double T=N.T;
    switch (N.Now)
    {
    case Step::Desk:return {{-157.-7.*Ease(T/3.),-63.,161.},{22.,-10.,150.},65.,0};
    case Step::Wrap:return {{-13.,-51.+9.*T,137.},{-39.,9.,121.},46.,1};
    case Step::Wire:return {{-30.,-67.,133.},{-13.,-16.,111.},51.,2};
    case Step::Key:return {{-33.,-48.+7.*Ease(T),137.},{-10.,4.,106.},41.,3};
    case Step::Bed:
        if (T<.86) return {{-111.,146.-13.*T,147.},{-23.,-38.,127.},77.,4};
        return {{-48.,-7.,108.},{0.,-66.,88.},46.-3.*Ease((T-.86)/1.59),5};
    case Step::Guard:return {{-23.,-47.,139.},{-86.,-19.,155.},54.,6};
    case Step::Bag:return {{37.,74.,151.},{120.,44.,109.},62.,7};
    case Step::Unzip:return {{111.,-14.+10.*Ease(T),150.},{118.,43.+5.*Ease(T),101.},47.,8};
    case Step::Study:
        if (N.Item==1)
        {
            if (T<.78) return {{51.+3.*Ease(T/.78),46.,97.},{104.,14.,88.},63.,9};
            return {{78.+4.*Ease((T-.78)/.65),24.,80.},{99.6,15.7,77.3},29.,16};
        }
        if (T<.78) return {{82.+3.*Ease(T/.78),-5.,113.},{100.75,-18.54,76.5},48.,10};
        return {{88.+2.*Ease((T-.78)/.65),-15.,87.},{103.36,-21.28,76.98},27.,17};
    case Step::Compare:
    {
        // Два поля одной высоты. Оси цифр из PosadkaBronze, диск лежит плашмя.
        const bool OnBird=N.Item==1;
        const Prop Base=Position(N,OnBird ? Bird:Drive);
        constexpr double Rad=3.141592653589793/180.;
        const double C=std::cos(Base.Yaw*Rad),S=std::sin(Base.Yaw*Rad);
        const double X=OnBird ? -4.69:8.31,Y=OnBird ? 0.:-1.79;
        const Point Aim{Base.P.X+C*X-S*Y,Base.P.Y+S*X+C*Y,Base.P.Z+(OnBird ? 1.23:.491)};
        const double Back=OnBird ? 20.:2.4,Up=OnBird ? 3.:16.;
        const Point Eye{Aim.X-C*Back,Aim.Y-S*Back,Aim.Z+Up};
        const double H=OnBird ? .85:.502;
        return {Eye,Aim,2.*std::atan2(3.*H,std::hypot(Back,Up))/Rad,OnBird ? 18:19};
    }
    case Step::Search:case Step::Decide:return {{95.,4.,225.},{108.,0.,78.},66.,11};
    case Step::Word:
        if (T<2.15 && N.Choice==3) return {{64.,18.,106.},{93.,-5.,79.},41.,12};
        if (T<2.15) return {{92.,54.,149.},{128.,84.,154.},58.,13};
        return {{-32.,-12.-6.*Ease((T-2.15)/2.),112.},{0.,-66.,88.},46.,14};
    default:return {{-104.,150.,145.},{-16.,-51.,96.},65.,15};
    }
}
// №23. К началу окна E подвести палец к резиновой кнопке. На нажатие
// и отпускание остаётся ход меньше миллиметра. Точка контакта прежняя.
inline float TorchGap(const Night& N)
{
    return N.Held>0. ? 0.f:.075f+1.575f*(1.f-PosadkaFace::Ramp(float(N.T),.19f,.53f));
}

// №24. При голосовом Утюг остаётся у сумки. В двух других вариантах
// сначала переводит взгляд на кровать, затем поворачивает голову.
inline float PartnerTurn(const Night& N)
{
    if (N.Now!=Step::Word || N.Choice==3) return -.165f;
    return -.165f-.325f*PosadkaFace::Beat(float(N.T),.08f,.5f,3.84f,4.35f);
}
inline float AnswerTurn(const Night& N)
{
    if (N.Number!=24 || N.Now!=Step::Word || N.Choice!=1) return 0.f;
    return .095f*PosadkaFace::Beat(float(N.T),2.f,2.57f,3.80f,4.38f);
}
inline PosadkaFace::Cue MotelFace(const Night& N,bool Friend);

inline PosadkaFace::Cue Face(const Night& N,bool Friend)
{
    if (N.Number==57) return PosadkaEight::Face(N.Eight,Friend);
    if (N.Number==56) return PosadkaBrace::Face(N.Brace,Friend);
    if (N.Number==55) return PosadkaCourtesy::Face(N.Courtesy,Friend);
    if (N.Number==54) return PosadkaBusStop::Face(N.BusStop,Friend);
    if (N.Number==92) return PosadkaClash::Face(N.Clash,Friend);
    if (N.Number==93) return PosadkaSummit::Face(N.Summit,Friend);
    if (N.Number==91) return PosadkaDesk::Face(N.Desk,Friend);
    if (N.Number==90) return PosadkaPardon::Face(N.Pardon,Friend);
    if (N.Number==89) return PosadkaLanding::Face(N.Landing,Friend);
    if (N.Number==88) return PosadkaRotor::Face(N.Rotor,Friend);
    if (N.Number==87) return PosadkaRocco::Face(N.Rocco,Friend);
    if (N.Number==86) return PosadkaRoof::Face(N.Roof,Friend);
    if (N.Number==85) return PosadkaGrace::Face(N.Grace,Friend);
    if (N.Number==84) return PosadkaPrice::Face(N.Price,Friend);
    if (N.Number==83) return PosadkaWharf::Face(N.Wharf,Friend);
    if (N.Number==82) return PosadkaGift::Face(N.Gift,Friend);
    if (N.Number==80) return PosadkaReel::Face(N.Reel,Friend);
    if (N.Number==79) return PosadkaHalt::Face(N.Halt,Friend);
    if (N.Number==78) return PosadkaSpool::Face(N.Spool,Friend);
    if (N.Number==77) return PosadkaLot::Face(N.Lot,Friend);
    if (N.Number==76) return PosadkaSilence::Face(N.Silence,Friend);
    if (N.Number==75) return PosadkaPier::Face(N.Pier,Friend);
    if (N.Number==74) return PosadkaBackwater::Face(N.Backwater,Friend);
    if (N.Number==73) return PosadkaApron::Face(N.Apron,Friend);
    if (N.Number==72) return PosadkaCargo::Face(N.Cargo,Friend);
    if (N.Number==71) return PosadkaRelay::Face(N.Relay,Friend);
    if (N.Number==70) return PosadkaMidnight::Face(N.Midnight,Friend);
    if (N.Number==69) return PosadkaAirlift::Face(N.Airlift,Friend);
    if (N.Number==68) return PosadkaLeft::Face(N.Left,Friend);
    if (N.Number==67) return PosadkaMeet::Face(N.Meet,Friend);
    if (N.Number==66) return PosadkaScore::Face(N.Score,Friend);
    if (N.Number==65) return PosadkaHeir::Face(N.Heir,Friend);
    if (N.Number==64) return PosadkaCinema::Face(N.Cinema,Friend);
    if (N.Number==63) return PosadkaSolo::Face(N.Solo,Friend);
    if (N.Number==62) return PosadkaTour::Face(N.Tour,Friend);
    if (N.Number==60) return PosadkaSuite::Face(N.Suite,Friend);
    if (N.Number==59) return PosadkaFund::Face(N.Pool,Friend);
    if (N.Number==52) return PosadkaAdvance::Face(N.Fund,Friend);
    if (N.Number==51) return PosadkaStudio::Face(N.Studio,Friend);
    if (N.Number==50) return PosadkaWindow::Face(N.Window,Friend);
    if (N.Number==49) return PosadkaContract::Face(N.Contract,Friend);
    if (N.Number==48) return PosadkaOpenAir::Face(N.Concert,Friend);
    if (N.Number==45) return PosadkaSpare::Face(N.Change,Friend);
    if (N.Number==44) return PosadkaLatch::Face(N.Knock,Friend);
    if (N.Number==43) return PosadkaWall::Face(N.Dub,Friend);
    if (N.Number==42) return PosadkaMothersYard::Face(N.Visit,Friend);
    if (N.Number==41) return PosadkaDuet::Face(N.Showcase,Friend);
    if (N.Number==40) return PosadkaProof::Face(N.Proof,Friend);
    if (N.Number==39) return PosadkaAppraisal::Face(N.Appraisal,Friend);
    if (N.Number==38) return PosadkaMarket::Face(N.Market,Friend);
    if (N.Number==37) return PosadkaWarm::Face(N.Warm,Friend);
    if (N.Number==36) return PosadkaSpot::Face(N.Spot,Friend);
    if (N.Number==34) return PosadkaHome::Face(N.Home,Friend);
    if (N.Number==33) return PosadkaCheckout::Face(N.Escape,Friend);
    if (N.Number==30) return PosadkaDelights::Face(N.Show);
    if (N.Number==29) return PosadkaSteps::Face(N.Steps,Friend);
    if (N.Number==28) return PosadkaDawn::Face(N.Trip,Friend);
    return MotelFace(N,Friend);
}
inline PosadkaFace::Cue MotelFace(const Night& N,bool Friend)
{
    const float T=float(N.T);
    const bool Talk=N.Now==Step::Bed || N.Now==Step::Guard || N.Now==Step::Word;
    const bool Speaking=Talk && Friend==SpeakingUtug(N) && *Line(N);
    const float S=Speaking ? T-((!Friend && N.Now==Step::Word) ? 2.15f:0.f):0.f;
    const float Flinch=N.Now==Step::Wrap ? PosadkaFace::Beat(T,.1f,.4f,.85f,1.48f):0.f;
    const bool Word=N.Number==24 && N.Now==Step::Word;
    // Во втором плане Царёв только просыпается к концу вопроса. Реакция
    // должна продолжаться во время его ответа, который начинается в 2,15 с.
    const float Listen=Word && !Friend ? (N.Choice==1 ? PosadkaFace::Beat(T,1.77f,2.24f,3.84f,4.38f):0.f):
        Talk ? PosadkaFace::Beat(T,.06f,.36f,1.65f,2.1f):0.f;
    PosadkaFace::Cue C;
    if (Friend)
    {
        C.Tension=.66f+.32f*Flinch+.24f*Listen;
        C.Brow=-.43f-.34f*Flinch+.24f*Listen;
        C.Squint=.15f+.38f*Flinch;
        C.Glance=N.Lobby() ? .09f:N.Number==24 ? -.10f:-.07f+.053f*Listen;
        C.Pitch=N.Now==Step::Wire ? -.23f:-.12f;
        if (Word && N.Choice!=3) C.Glance-=.11f*PosadkaFace::Beat(T,.01f,.085f,.29f,.49f);
    }
    else
    {
        C.Tension=.22f+.24f*Listen;
        C.Brow=-.23f+.19f*Listen;
        C.Glance=-.08f-.125f*Listen+.05f*PosadkaFace::Beat(T,.39f,.47f,.8f,.89f);
        C.Pitch=.047f+.062f*Listen;
        if (Word && N.Choice==1)
        {
            // Узнал номер на птице или насторожился, кому достанется диск.
            const float Accent=PosadkaFace::Beat(T,3.04f,3.30f,3.51f,3.92f);
            C.Brow+=(N.First==2 ? -.26f:.17f)*Accent;
            C.Tension+=(N.First==2 ? .24f:-.10f)*Accent;
            C.Glance+=.044f*PosadkaFace::Beat(T,2.77f,2.86f,2.97f,3.12f);
            C.Pitch-=.038f*Accent;
        }
        const float Wake= N.Now==Step::Bed ? Listen :
            N.Now==Step::Word && N.Choice==1 ? PosadkaFace::Beat(T,1.51f,2.23f,3.8f,4.39f):0.f;
        C.Squint=1.f-.76f*Wake;
    }
    if (Speaking) PosadkaFace::Say(C,Line(N),S,2.05f);
    return C;
}
inline float Pose(const Night& N,bool Friend,const PosadkaGait::Library& Gait,const PosadkaRig::Model& Rig,float* Bones)
{
    if (N.Number==30)
    {
        const auto K=PosadkaDelights::Hand(N.Show);
        return PosadkaDelights::Pose(Gait,Rig,Bones,Face(N,true),float(std::fmod(N.Clock,2512.)),float(K.Touch),float(K.X),float(K.Y));
    }
    if (N.Number==57) return PosadkaEight::Pose(N.Eight,Friend,Gait,Rig,Bones);
    if (N.Number==56) return PosadkaBrace::Pose(N.Brace,Friend,Gait,Rig,Bones);
    if (N.Number==55) return PosadkaCourtesy::Pose(N.Courtesy,Friend,Gait,Rig,Bones);
    if (N.Number==54) return PosadkaBusStop::Pose(N.BusStop,Friend,Gait,Rig,Bones);
    if (N.Number==92) return PosadkaClash::Pose(N.Clash,Friend,Gait,Rig,Bones);
    if (N.Number==93) return PosadkaSummit::Pose(N.Summit,Friend,Gait,Rig,Bones);
    if (N.Number==91) return PosadkaDesk::Pose(N.Desk,Friend,Gait,Rig,Bones);
    if (N.Number==90) return PosadkaPardon::Pose(N.Pardon,Friend,Gait,Rig,Bones);
    if (N.Number==89) return PosadkaLanding::Pose(N.Landing,Friend,Gait,Rig,Bones);
    if (N.Number==88) return PosadkaRotor::Pose(N.Rotor,Friend,Gait,Rig,Bones);
    if (N.Number==87) return PosadkaRocco::Pose(N.Rocco,Friend,Gait,Rig,Bones);
    if (N.Number==86) return PosadkaRoof::Pose(N.Roof,Friend,Gait,Rig,Bones);
    if (N.Number==85) return PosadkaGrace::Pose(N.Grace,Friend,Gait,Rig,Bones);
    if (N.Number==84) return PosadkaPrice::Pose(N.Price,Friend,Gait,Rig,Bones);
    if (N.Number==83) return PosadkaWharf::Pose(N.Wharf,Friend,Gait,Rig,Bones);
    if (N.Number==82) return PosadkaGift::Pose(N.Gift,Friend,Gait,Rig,Bones);
    if (N.Number==80) return PosadkaReel::Pose(N.Reel,Friend,Gait,Rig,Bones);
    if (N.Number==79) return PosadkaHalt::Pose(N.Halt,Friend,Gait,Rig,Bones);
    if (N.Number==78) return PosadkaSpool::Pose(N.Spool,Friend,Gait,Rig,Bones);
    if (N.Number==77) return PosadkaLot::Pose(N.Lot,Friend,Gait,Rig,Bones);
    if (N.Number==76) return PosadkaSilence::Pose(N.Silence,Friend,Gait,Rig,Bones);
    if (N.Number==75) return PosadkaPier::Pose(N.Pier,Friend,Gait,Rig,Bones);
    if (N.Number==74) return PosadkaBackwater::Pose(N.Backwater,Friend,Gait,Rig,Bones);
    if (N.Number==73) return PosadkaApron::Pose(N.Apron,Friend,Gait,Rig,Bones);
    if (N.Number==72) return PosadkaCargo::Pose(N.Cargo,Friend,Gait,Rig,Bones);
    if (N.Number==71) return PosadkaRelay::Pose(N.Relay,Friend,Gait,Rig,Bones);
    if (N.Number==70) return PosadkaMidnight::Pose(N.Midnight,Friend,Gait,Rig,Bones);
    if (N.Number==69) return PosadkaAirlift::Pose(N.Airlift,Friend,Gait,Rig,Bones);
    if (N.Number==68) return PosadkaLeft::Pose(N.Left,Friend,Gait,Rig,Bones);
    if (N.Number==67) return PosadkaMeet::Pose(N.Meet,Friend,Gait,Rig,Bones);
    if (N.Number==66) return PosadkaScore::Pose(N.Score,Friend,Gait,Rig,Bones);
    if (N.Number==65) return PosadkaHeir::Pose(N.Heir,Friend,Gait,Rig,Bones);
    if (N.Number==64) return PosadkaCinema::Pose(N.Cinema,Friend,Gait,Rig,Bones);
    if (N.Number==63) return PosadkaSolo::Pose(N.Solo,Friend,Gait,Rig,Bones);
    if (N.Number==62) return PosadkaTour::Pose(N.Tour,Friend,Gait,Rig,Bones);
    if (N.Number==60) return PosadkaSuite::Pose(N.Suite,Friend,Gait,Rig,Bones);
    if (N.Number==59) return PosadkaFund::Pose(N.Pool,Friend,Gait,Rig,Bones);
    if (N.Number==52) return PosadkaAdvance::Pose(N.Fund,Friend,Gait,Rig,Bones);
    if (N.Number==51) return PosadkaStudio::Pose(N.Studio,Friend,Gait,Rig,Bones);
    if (N.Number==50) return PosadkaWindow::Pose(N.Window,Friend,Gait,Rig,Bones);
    if (N.Number==49) return PosadkaContract::Pose(N.Contract,Friend,Gait,Rig,Bones);
    if (N.Number==48) return PosadkaOpenAir::Pose(N.Concert,Friend,Gait,Rig,Bones);
    if (N.Number==45) return PosadkaSpare::Pose(N.Change,Friend,Gait,Rig,Bones);
    if (N.Number==44) return PosadkaLatch::Pose(N.Knock,Friend,Gait,Rig,Bones);
    if (N.Number==43) return PosadkaWall::Pose(N.Dub,Friend,Gait,Rig,Bones);
    if (N.Number==42) return PosadkaMothersYard::Pose(N.Visit,Friend,Gait,Rig,Bones);
    if (N.Number==41) return PosadkaDuet::Pose(N.Showcase,Friend,Gait,Rig,Bones);
    if (N.Number==40) return PosadkaProof::Pose(N.Proof,Friend,Gait,Rig,Bones);
    if (N.Number==39) return PosadkaAppraisal::Pose(N.Appraisal,Friend,Gait,Rig,Bones);
    if (N.Number==38) return PosadkaMarket::Pose(N.Market,Friend,Gait,Rig,Bones);
    if (N.Number==37) return PosadkaWarm::Pose(N.Warm,Friend,Gait,Rig,Bones);
    if (N.Number==36) return PosadkaSpot::Pose(N.Spot,Friend,Gait,Rig,Bones);
    if (N.Number==34) return PosadkaHome::Pose(N.Home,Friend,Gait,Rig,Bones);
    if (N.Number==33) return PosadkaCheckout::Pose(N.Escape,Friend,Gait,Rig,Bones);
    if (N.Number==29) return PosadkaSteps::Perform(N.Steps,Friend,Gait,Rig,Bones);
    if (N.Number==28) return PosadkaDawn::Pose(N.Trip,Friend,Gait,Rig,Bones);
    using PosadkaFace::Beat;
    const auto C=Face(N,Friend);
    const float Clock=float(std::fmod(N.Clock,2512.)),T=float(N.T);
    if (!Friend) return PosadkaWard::Pose(7.f,!N.Hurt,Gait,Rig,Bones,&C,Clock,N.Now==Step::Bed ? .72f:.97f,AnswerTurn(N));
    auto Layer=PosadkaDuoPose::State{}.Frame(Clock,true,false);
    const float Wrap=N.Now==Step::Wrap ? Beat(T,0,.32f,1.18f,1.56f):0.f;
    const float Hand=N.Now==Step::Key ? Beat(T,0,.27f,.78f,1.08f):0.f;
    const float Hold=N.Now==Step::Wire ? float(Ease(T/.53)):0.f;
    const float Nod=N.Now==Step::Guard ? Beat(T,.19f,.51f,.69f,1.1f):0.f;
    const bool Zip=N.Number==24 && (N.Now==Step::Bag || N.Now==Step::Unzip);
    const float Pull=N.Now==Step::Unzip ? Beat(T,0,.24f,.99f,1.15f):0.f;
    auto& P=Layer.Posture;
    P.Focus=1;
    P.Pitch=(N.Lobby() ? -.17f:-.31f)-.13f*Nod-.18f*Hold-.15f*Hand-.21f*Wrap;
    P.Turn=N.Number==24 ? PartnerTurn(N):-.12f+.05f*Nod;
    P.Shoulders=.068f*Hold-.037f*Wrap;
    Layer.EyePitch=C.Pitch;Layer.EyeYaw=C.Glance;
    Layer.Gaze(Rig,Bones,2.f);
    Gait.Sample(Clock,0,0,0,0,0,2,Bones,&P);
    PosadkaFooting::Align(Rig,Bones,0,0,0);
    PosadkaFirst::Bow(Bones,(N.Lobby() ? .04f:.16f)+.34f*Zip+.35f*(Hand+Hold)+.092f*Wrap+.067f*Nod);
    if (Zip)
    {
        const auto K=Position(N,Slider).P;
        PosadkaFirst::TouchPadIK(Bones,1.f,PosadkaFirst::Local(Partner(N),
            {float(K.X),float(K.Y+2.53),float(K.Z+1.07+4.*(1.-Pull))}));
    }
    // В первом кадре вставки локоть уже согнут. На подлёте кисть
    // проходит над столешницей, не по дуге от бедра сквозь стойку.
    if (N.Now==Step::Key)
    {
        const auto K=Position(N,Tag).P;
        PosadkaFirst::TouchPadIK(Bones,1.f,PosadkaFirst::Local(Counter,
            {float(-29.+(K.X+29.)*Hand),float(K.Y-8.*(1.-Hand)),float(K.Z+1.2+16.*(1.-Hand))}));
    }
    if (N.Now==Step::Wire)
    {
        // Кнопка под указательным пальцем на тыльной стороне корпуса.
        const auto K=Position(N,Torch).P;
        const float Above=TorchGap(N);
        PosadkaFirst::TouchPadIK(Bones,1.f,PosadkaFirst::Local(Counter,
            {float(K.X-3.29-Above*.6-16.*(1.-Hold)),float(K.Y+10.*(1.-Hold)),float(K.Z+6.19+Above+14.*(1.-Hold))}));
    }
    if (N.Now==Step::Wrap)
    {
        using PosadkaReunion::Gesture::Reach;
        Reach(Bones,1.f,{.08f,1.31f-.05f*Wrap,.27f+.05f*Wrap},{-.4f,.03f,.86f},{0,1,0},1.f,-.59f);
        Reach(Bones,-1.f,{-.137f+.06f*Wrap,1.25f-.05f*Wrap,.29f+.03f*Wrap},{.81f,.36f,.5f},{0,-1,.1f},1.f,-.55f);
    }
    return Layer.Closed;
}
}
