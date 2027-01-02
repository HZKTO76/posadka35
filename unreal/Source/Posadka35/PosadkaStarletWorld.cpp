#include "PosadkaMode.h"
#include "PosadkaCar.h"
#include "PosadkaWalker.h"
#include "PosadkaHero.h"
#include "PosadkaKasper.h"
#include "PosadkaSpareSet.h"
#include "PosadkaOpenAirSet.h"
#include "PosadkaBusStopSet.h"
#include "PosadkaAdvanceSet.h"
#include "PosadkaFundSet.h"
#include "PosadkaBackwaterSet.h"
#include "PosadkaDeskScene.h"
#include "PosadkaSummitScene.h"
#include "PosadkaPardonScene.h"
#include "PosadkaLandingScene.h"
#include "PosadkaRotorScene.h"
#include "PosadkaRoccoScene.h"
#include "PosadkaRoofScene.h"
#include "PosadkaGraceScene.h"
#include "PosadkaPriceScene.h"
#include "PosadkaWharfScene.h"
#include "PosadkaGiftScene.h"
#include "PosadkaReelCraft.h"
#include "PosadkaHaltBody.h"
#include "PosadkaSpoolSet.h"
#include "PosadkaLotSet.h"
#include "PosadkaSilenceSet.h"
#include "PosadkaPierSet.h"
#include "PosadkaApronSet.h"
#include "PosadkaCargoSet.h"
#include "PosadkaRelaySet.h"
#include "PosadkaMidnightSet.h"
#include "PosadkaAirliftSet.h"
#include "PosadkaLeftSet.h"
#include "PosadkaMeetSet.h"
#include "PosadkaScoreSet.h"
#include "PosadkaHeirSet.h"
#include "PosadkaCinemaSet.h"
#include "PosadkaSoloSet.h"
#include "PosadkaTourSet.h"
#include "PosadkaSuiteSet.h"
#include "PosadkaStudioPhones.h"
#include "PosadkaWindowSet.h"
#include "PosadkaContractSet.h"
#include "PosadkaLatchSet.h"
#include "PosadkaWallSet.h"
#include "PosadkaLetterSet.h"
#include "PosadkaWallProps.h"
#include "PosadkaLetterProps.h"
#include "PosadkaDuetSet.h"
#include "PosadkaProofSet.h"
#include "PosadkaAppraisalSet.h"
#include "PosadkaDuetProps.h"
#include "PosadkaProofProps.h"
#include "PosadkaAppraisalProps.h"
#include "PosadkaMarketSet.h"
#include "PosadkaMarketProps.h"
#include "PosadkaWarmStage.h"
#include "PosadkaWarmSet.h"
#include "PosadkaWarmProps.h"
#include "PosadkaStarletStage.h"
#include "PosadkaStarletRoom.h"
#include "PosadkaDawnParcel.h"
#include "PosadkaStepsBalcony.h"
#include "PosadkaDelightsRoom.h"
#include "PosadkaDelightsProps.h"
#include "PosadkaDelightsDesk.h"
#include "PosadkaBronze.h"
#include "PosadkaHomeDesk.h"
#include "PosadkaSpotSet.h"
#include "PosadkaRiverProps.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

bool APosadkaMode::CanEnterStarlet() const
{
    if (!IsValid(Driver) || !IsValid(Car) || bMap || bGarage || !bChapters || Pursuit.Stars || Car->TyreState().Overturned) return false;
    if (!Walker) return CanPassKey();
    // У ЦРБ второго пешего актёра нет. Передавать ключи для входа не нужно.
    return IsValid(Walker) && Driver->GetPawn()==Walker && Driver->GetViewTarget()==Walker &&
        Car->IsParked() && Walker->HasHero() && Walker->GetVelocity().SizeSquared()<100. &&
        Walker->GetCharacterMovement()->IsMovingOnGround();
}

bool APosadkaMode::StartStarlet()
{
    namespace S=PosadkaStarlet;
    if (!GetWorld() || !CanEnterStarlet() || !Motel.Active() || StarletRoom || StarletEye || WarmGuest) return false;
    if (Motel.Number==28 && (Walker || !Motel.Trip.Inside() || Motel.Trip.Route<1 || Motel.Trip.Route>4)) return false;
    if (Motel.Number==57 && (!Motel.Eight.Active() || Walker)) return false;
    if (Motel.Number==56 && (!Motel.Brace.Active() || Walker)) return false;
    if (Motel.Number==55 && (!Motel.Courtesy.Active() || Walker)) return false;
    if (Motel.Number==54 && (!Motel.BusStop.Active() || Walker)) return false;
    if (Motel.Number==93 && (!Motel.Summit.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Summit.WantsFriend())) return false;
    if (Motel.Number==91 && (!Motel.Desk.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Desk.WantsFriend())) return false;
    if (Motel.Number==90 && (!Motel.Pardon.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Pardon.WantsFriend())) return false;
    if (Motel.Number==89 && (!Motel.Landing.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Landing.WantsFriend())) return false;
    if (Motel.Number==88 && (!Motel.Rotor.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==87 && (!Motel.Rocco.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==86 && (!Motel.Roof.Active() || Walker ||
        Motel.Roof.Partner!=(Story.Lead==PosadkaStory::Hero::Utyug))) return false;
    if (Motel.Number==85 && (!Motel.Grace.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==84 && (!Motel.Price.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==83 && (!Motel.Wharf.Active() || Walker)) return false;
    if (Motel.Number==82 && (!Motel.Gift.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==80 && (!Motel.Reel.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==79 && (!Motel.Halt.Active() || Walker)) return false;
    if (Motel.Number==78 && (!Motel.Spool.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==77 && (!Motel.Lot.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==76 && (!Motel.Silence.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==75 && (!Motel.Pier.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==74 && (!Motel.Backwater.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==73 && (!Motel.Apron.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==72 && (!Motel.Cargo.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==71 && (!Motel.Relay.Active() || Walker)) return false;
    if (Motel.Number==70 && (!Motel.Midnight.Active() || Walker)) return false;
    if (Motel.Number==69 && (!PosadkaAirlift::OnSet(Motel.Airlift) || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==68 && (!Motel.Left.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==67 && (!Motel.Meet.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==66 && (!Motel.Score.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==65 && (!Motel.Heir.Active() || !IsValid(Walker) || Driver->GetPawn()!=Walker ||
        Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==64 && (!Motel.Cinema.Active() || Walker)) return false;
    if (Motel.Number==63 && (!Motel.Solo.Active() || Walker)) return false;
    if (Motel.Number==62 && (!Motel.Tour.Active() || Walker)) return false;
    if (Motel.Number==60 && (!Motel.Suite.Active() || Walker)) return false;
    if (Motel.Number==59 && (!Motel.Pool.Active() || Walker)) return false;
    if (Motel.Number==52 && (!Motel.Fund.Active() || Walker)) return false;
    if (Motel.Number==51 && (!Motel.Studio.Active() || Walker)) return false;
    if (Motel.Number==50 && (!Motel.Window.Active() || Walker)) return false;
    if (Motel.Number==49 && (!Motel.Contract.Active() || Walker)) return false;
    if (Motel.Number==48 && (!Motel.Concert.Active() || Walker)) return false;
    if (Motel.Number==45 && (!Motel.Change.Active() || Walker)) return false;
    if (Motel.Number==44 && (!Motel.Knock.Active() || Walker)) return false;
    if (Motel.Number==43 && (!Motel.Dub.Active() || Walker)) return false;
    if (Motel.Number==42 && (!Motel.Visit.Active() || Walker)) return false;
    if (Motel.Number==41 && (!Motel.Showcase.Active() || Walker)) return false;
    if (Motel.Number==40 && (!Motel.Proof.Active() || Walker)) return false;
    if (Motel.Number==39 && (!Motel.Appraisal.Active() || Walker)) return false;
    if (Motel.Number==38 && (!Motel.Market.Active() || Walker)) return false;
    if (Motel.Number==37 && (!Motel.Warm.Active() || Walker)) return false;
    if (Motel.Number==36 && (!Motel.Spot.Active() || Walker)) return false;
    if (Motel.Number==34 && (!Motel.Home.Active() || Walker)) return false;
    if (Motel.Number==33 && (!Motel.Escape.Local() || Walker)) return false;
    if (Motel.Number==30 && !Motel.Show.Active()) return false;
    if (Motel.Number==29 && !Motel.Steps.Active()) return false;
    StarletReturn=Driver->GetViewTarget();
    StarletCar=Car;
    StarletRoom=GetWorld()->SpawnActor<AActor>();
    if (!IsValid(StarletRoom)) return false;
    auto* Root=NewObject<USceneComponent>(StarletRoom);
    StarletRoom->SetRootComponent(Root);
    Root->SetWorldLocation(FVector(0.,0.,-18000.));
    Root->RegisterComponent();
    if (!Root->IsRegistered()) return false;
    const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
    {
        StarletParts.Add(PosadkaStory::MakeProp(Root,M,nullptr));
    };
    if (Motel.Number==57)
    {
        for (int I=0;I<PosadkaEight::Set::Count;++I) Add(PosadkaEight::Set::Piece(I));
    }
    else if (Motel.Number==56)
    {
        for (int I=0;I<PosadkaBrace::Set::Count;++I) Add(PosadkaBrace::Set::Piece(I));
    }
    else if (Motel.Number==55)
    {
        for (int I=0;I<PosadkaCourtesy::Set::Count;++I) Add(PosadkaCourtesy::Set::Piece(I));
        Add(PosadkaCourtesy::Hand::Piece());
    }
    else if (Motel.Number==54)
    {
        namespace B=PosadkaBusStop;
        static_assert(B::Set::Count==B::BusParts);
        for (int I=0;I<B::BusParts;++I) Add(B::Set::Piece(I));
        for (int I=0;I<B::Desk::Count;++I) Add(B::Desk::Piece(I));
    }
    else if (Motel.Number==93)
    {
        if (Motel.Summit.NeedsCar() && !PlaceSpotCars(Root)) return false;
        for (int I=0;I<PosadkaSummit::Pieces(Motel.Summit);++I) Add(PosadkaSummit::Part(I,Motel.Summit));
    }
    else if (Motel.Number==91)
    {
        for (int I=0;I<PosadkaDesk::Total;++I) Add(PosadkaDesk::Part(I));
    }
    else if (Motel.Number==90)
    {
        for (int I=0;I<PosadkaPardon::Total;++I) Add(PosadkaPardon::Part(I));
    }
    else if (Motel.Number==89)
    {
        for (int I=0;I<PosadkaLanding::Total;++I) Add(PosadkaLanding::Part(I));
    }
    else if (Motel.Number==88)
    {
        for (int I=0;I<PosadkaRotor::Total;++I) Add(PosadkaRotor::Part(I));
    }
    else if (Motel.Number==87)
    {
        for (int I=0;I<PosadkaRocco::Total;++I) Add(PosadkaRocco::Part(I));
    }
    else if (Motel.Number==86)
    {
        for (int I=0;I<PosadkaRoof::Total;++I) Add(PosadkaRoof::Part(I));
    }
    else if (Motel.Number==85)
    {
        for (int I=0;I<PosadkaGrace::Total;++I) Add(PosadkaGrace::Part(I));
    }
    else if (Motel.Number==84)
    {
        for (int I=0;I<PosadkaPrice::Total;++I) Add(PosadkaPrice::Part(I));
    }
    else if (Motel.Number==83)
    {
        for (int I=0;I<PosadkaWharf::Total;++I) Add(PosadkaWharf::Part(I));
    }
    else if (Motel.Number==82)
    {
        for (int I=0;I<PosadkaGift::Total;++I) Add(PosadkaGift::Part(I));
    }
    else if (Motel.Number==80)
    {
        for (int I=0;I<PosadkaReel::Total;++I) Add(PosadkaReel::Part(Motel.Reel,I));
    }
    else if (Motel.Number==79)
    {
        for (int I=0;I<PosadkaHalt::Total;++I) Add(PosadkaHalt::Part(Motel.Halt,I));
    }
    else if (Motel.Number==78)
    {
        for (int I=0;I<PosadkaSpool::Total;++I) Add(PosadkaSpool::Set::Piece(Motel.Spool,I));
    }
    else if (Motel.Number==77)
    {
        for (int I=0;I<PosadkaLot::Total;++I) Add(PosadkaLot::Set::Piece(Motel.Lot,I));
    }
    else if (Motel.Number==76)
    {
        for (int I=0;I<PosadkaSilence::Total;++I) Add(PosadkaSilence::Set::Piece(Motel.Silence,I));
    }

    else if (Motel.Number==75)
    {
        for (int I=0;I<PosadkaPier::Total;++I) Add(PosadkaPier::Set::Piece(Motel.Pier,I));
    }
    else if (Motel.Number==74)
    {
        for (int I=0;I<PosadkaBackwater::Total;++I) Add(PosadkaBackwater::Set::Piece(Motel.Backwater,I));
    }
    else if (Motel.Number==73)
    {
        for (int I=0;I<PosadkaApron::Total;++I) Add(PosadkaApron::Set::Piece(Motel.Apron,I));
    }
    else if (Motel.Number==72)
    {
        for (int I=0;I<PosadkaCargo::Total;++I) Add(PosadkaCargo::Set::Piece(Motel.Cargo,I));
    }
    else if (Motel.Number==71)
    {
        for (int I=0;I<PosadkaRelay::Total;++I) Add(PosadkaRelay::Set::Piece(Motel.Relay,I));
    }
    else if (Motel.Number==70)
    {
        for (int I=0;I<PosadkaMidnight::Total;++I) Add(PosadkaMidnight::Set::Piece(Motel.Midnight,I));
    }
    else if (Motel.Number==69)
    {
        for (int I=0;I<PosadkaAirlift::Total;++I) Add(PosadkaAirlift::Set::Piece(Motel.Airlift,I));
    }
    else if (Motel.Number==68)
    {
        for (int I=0;I<PosadkaLeft::Total;++I) Add(PosadkaLeft::Set::Piece(Motel.Left,I));
    }
    else if (Motel.Number==67)
    {
        if (!PlaceSpotCars(Root)) return false;
        for (int I=0;I<PosadkaMeet::Total;++I) Add(PosadkaMeet::Set::Piece(Motel.Meet,I));
    }
    else if (Motel.Number==66)
    {
        for (int I=0;I<PosadkaScore::Total;++I) Add(PosadkaScore::Set::Piece(Motel.Score,I));
    }
    else if (Motel.Number==65)
    {
        for (int I=0;I<PosadkaHeir::Total;++I) Add(PosadkaHeir::Set::Piece(Motel.Heir,I));
    }
    else if (Motel.Number==64)
    {
        for (int I=0;I<PosadkaCinema::Total;++I) Add(PosadkaCinema::Set::Piece(Motel.Cinema,I));
    }
    else if (Motel.Number==63)
    {
        for (int I=0;I<PosadkaSolo::Total;++I) Add(PosadkaSolo::Set::Piece(Motel.Solo,I));
    }
    else if (Motel.Number==62)
    {
        for (int I=0;I<PosadkaTour::Total;++I) Add(PosadkaTour::Set::Piece(Motel.Tour,I));
    }
    else if (Motel.Number==60)
    {
        for (int I=0;I<PosadkaSuite::Total;++I) Add(PosadkaSuite::Set::Piece(Motel.Suite,I));
    }
    else if (Motel.Number==59)
    {
        for (int I=0;I<PosadkaFund::Total;++I) Add(PosadkaFund::Set::Piece(Motel.Pool,I));
    }
    else if (Motel.Number==52)
    {
        namespace A=PosadkaAdvance::Set;
        Add(A::Room());Add(A::Bench());Add(A::Woofer());Add(A::Kit());Add(A::Slip());Add(A::Live());
    }
    else if (Motel.Number==51)
    {
        namespace D=PosadkaStudio::Set;
        Add(D::Room());
        Add(D::Desk());
        const auto Fader=D::Slider();
        Add(Fader);
        Add(Fader);
        Add(D::Credits(true));
        Add(D::Credits(false));
        Add(D::Headphones());
    }
    else if (Motel.Number==50)
    {
        namespace W=PosadkaWindow::Set;
        Add(W::Room());
        Add(W::Table());
        Add(W::Ledger());
        Add(W::Slider());
        Add(W::Ticket(Motel.Window.TicketNo()));
        Add(W::Phone());
        Add(W::Cup());
    }
    else if (Motel.Number==49)
    {
        namespace C=PosadkaContract::Set;
        Add(C::Room());
        Add(C::Table());
        Add(C::Contract());
        Add(C::Rider());
        Add(C::Pen());
        Add(C::Stamp());
        Add(C::Case());
        Add(C::Phone());
        Add(C::Seal());
        Add(C::Sign(true));
        Add(C::Sign(false));
    }
    else if (Motel.Number==48)
    {
        Add(PosadkaOpenAir::Set::Stage());
        Add(PosadkaOpenAir::Set::Stand(false));
        Add(PosadkaOpenAir::Set::Stand(true));
        Add(PosadkaOpenAir::Set::Coin());
        Add(PosadkaOpenAir::Set::Strap());
    }
    else if (Motel.Number==45)
    {
        if (!PlaceSpotCars(Root)) return false;
        Add(PosadkaSpare::Set::Yard());
        Add(PosadkaSpare::Set::Desk());
        Add(PosadkaSpare::Set::Ring());
        Add(PosadkaSpare::Set::Spare());
        Add(PosadkaSpare::Set::Coin());
        Add(PosadkaSpare::Set::Recorder());
        Add(PosadkaSpare::Set::Book());
        Add(PosadkaSpare::Set::Glove());
    }
    else if (Motel.Number==44)
    {
        Add(PosadkaLatch::Set::Stage());
        Add(PosadkaLatch::Set::Counter());
        Add(PosadkaLatch::Set::Tray());
    }
    else if (Motel.Number==43)
    {
        Add(PosadkaWall::Set::Stage());
        for (const auto& Part:PosadkaWall::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==42)
    {
        Add(PosadkaMothersYard::Set::Stage());
        for (const auto& Part:PosadkaMothersYard::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==41)
    {
        Add(PosadkaDuet::Set::Stage(false));
        Add(PosadkaDuet::Set::Stage(true));
        for (const auto& Part:PosadkaDuet::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==40)
    {
        Add(PosadkaProof::Set::Stage());
        for (const auto& Part:PosadkaProof::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==39)
    {
        Add(PosadkaAppraisal::Set::Stage());
        for (const auto& Part:PosadkaAppraisal::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==38)
    {
        Add(PosadkaMarket::Set::Stage());
        for (const auto& Part:PosadkaMarket::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==37)
    {
        const auto& G=PosadkaWarm::Guest;
        // BeginPlay выбирает P35H и UV одежды, поэтому указываем комплект до него.
        const FTransform Place(FRotator(0.,G.Yaw,0.),StarletRoom->GetActorLocation()+FVector(G.X,G.Y,G.Z));
        WarmGuest=GetWorld()->SpawnActorDeferred<APosadkaKasper>(APosadkaKasper::StaticClass(),Place);
        if (!IsValid(WarmGuest)) return false;
        WarmGuest->bMelange=true;
        WarmGuest->FinishSpawning(Place);
        if (!IsValid(WarmGuest)) return false;
        Add(PosadkaWarm::Set::Stage());
        for (auto& Part:PosadkaWarm::Props::Objects()) Add(Part);
    }
    else if (Motel.Number==36)
    {
        if (!PlaceSpotCars(Root)) return false;
        Add(PosadkaSpot::Set::Stage());
        Add(PosadkaSpot::Set::Flag(true));
        Add(PosadkaSpot::Set::Flag(false));
    }
    else if (Motel.Number==34)
    {
        Add(PosadkaHome::Desk::Set());
        Add(PosadkaHome::Desk::Keys(true));
        Add(PosadkaHome::Desk::Keys(false));
    }
    else if (Motel.Number==33)
    {
        Add(S::Room::Desk());
        Add(PosadkaCheckout::Set::Frame());
        Add(PosadkaCheckout::Set::Shutter());
        Add(PosadkaRiver::Props::Satchel(true));
        for (int I=0;I<PosadkaCheckout::Masks::Count;++I) Add(PosadkaCheckout::Masks::Make(I));
    }
    else if (Motel.Number==30)
    {
        Add(PosadkaDelights::Set::Room());
        Add(PosadkaDelights::Set::Desk());
        Add(PosadkaDelights::Set::Packet());
        Add(PosadkaDelights::Set::Lera());
        Add(PosadkaDelights::Set::Fan(false));
        Add(PosadkaDelights::Set::Fan(true));
    }
    else if (Motel.Number==29)
    {
        Add(PosadkaSteps::Set::Balcony());
        Add(S::Find::Recorder());
    }
    else
    {
        Add(Motel.Number==28 ? PosadkaDawn::Parcel::Pack(Motel.Trip.Route):S::Room::Desk());
        Add(S::Room::Bedroom());
        Add(S::Room::Key());
        Add(PosadkaRiver::Props::Satchel(false));
        Add(S::Find::OpenBag());
        Add(S::Find::Statuette());
        Add(S::Find::Disk());
        Add(S::Find::Recorder());
        Add(S::Room::Torch());
        Add(S::Find::Slider());
    }
    for (const auto& L:S::Lights(Motel))
    {
        auto* Light=NewObject<UPointLightComponent>(StarletRoom);
        Light->SetupAttachment(Root);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetRelativeLocation(FVector(L.P.X,L.P.Y,L.P.Z));
        Light->SetSourceRadius(7.f);
        Light->SetIntensityUnits(ELightUnits::Lumens);
        Light->SetAttenuationRadius(L.Range);
        Light->SetLightColor(FLinearColor(L.R,L.G,L.B));
        Light->SetCastShadows(S::Shadows(Motel,StarletLights.Num()));
        Light->RegisterComponent();
        StarletLights.Add(Light);
    }
    const auto CastLead=[&](bool Partner)
    {
        auto* Hero=NewObject<UPosadkaHero>(StarletRoom);
        Hero->SetupAttachment(Root);
        // №37 продолжается в Читырке без смены костюма Утюга.
        const auto Slot=Partner && Motel.Number==37 ? UPosadkaHero::SelectedOutfit(true):0;
        Hero->ForRecording(Partner,Slot);
        Hero->RegisterComponent();
        Hero->SetVisibility(false,true);
        return Hero;
    };
    StarletPatient=CastLead(false);
    StarletFriend=CastLead(true);
    if (Motel.Number==93 && Motel.Summit.AtTower())
    {
        TermsCaptain=NewObject<UPosadkaHero>(StarletRoom);
        TermsCaptain->SetupAttachment(Root);
        TermsCaptain->ForCaptain();
        TermsCaptain->RegisterComponent();
        TermsCaptain->SetVisibility(false,true);
    }
    StarletEye=GetWorld()->SpawnActor<ACameraActor>();
    if (!IsValid(StarletEye)) return false;
    auto* Lens=StarletEye->GetCameraComponent();
    if (!IsValid(Lens) || !Lens->IsRegistered()) return false;
    Lens->bConstrainAspectRatio=true;
    Lens->SetAspectRatio(2.39f);
    Lens->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    bStarletPaused=Car->IsActorTickEnabled();
    if (bStarletPaused) Car->SetActorTickEnabled(false);
    return UpdateStarlet();
}

// Called only by the packaged campaign rehearsal. Read the actual scene
// component back so a stale transform cannot pass the logical cue checks.
bool APosadkaMode::StudioSetReady() const
{
    namespace X=PosadkaStudio;
    if (Motel.Number!=51 || !IsValid(StarletEye) || !IsValid(Driver) || Driver->GetViewTarget()!=StarletEye ||
        !IsValid(Car) || Car->IsActorTickEnabled() || StarletCut!=X::Camera(Motel.Studio).Cut ||
        !IsValid(StarletPatient) || !StarletPatient->HasRole(false) || !StarletPatient->IsVisible() ||
        !IsValid(StarletFriend) || !StarletFriend->HasRole(true) || !StarletFriend->IsVisible() ||
        StarletParts.Num()!=X::Total) return false;
    const auto* Phones=StarletParts[X::Phones];
    if (!IsValid(Phones) || !Phones->IsRegistered() || !Phones->IsVisible()) return false;
    const auto P=X::Place(Motel.Studio,X::Phones);
    return (Phones->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001;
}

// Контроль фактических компонентов №52 при репетиции залога в упакованной игре.
bool APosadkaMode::AdvanceSetReady() const
{
    namespace X=PosadkaAdvance;
    const auto& V=Motel.Fund;
    if (Motel.Number!=52 || V.Pick!=2 || !IsValid(StarletEye) || !IsValid(Driver) ||
        Driver->GetViewTarget()!=StarletEye || !IsValid(Car) || Car->IsActorTickEnabled() ||
        StarletCut!=X::Camera(V).Cut || StarletParts.Num()!=X::Total ||
        !IsValid(StarletPatient) || !StarletPatient->HasRole(false) || !StarletPatient->IsVisible() ||
        !IsValid(StarletFriend) || !StarletFriend->HasRole(true) || !StarletFriend->IsVisible()) return false;
    const bool Done=V.Now==X::Phase::Review;
    for (const auto I:{X::Woofer,X::Kit,X::Slip})
    {
        const auto* Part=StarletParts[I];
        const bool Visible=I==X::Slip ? (Done || V.T>=3.86):I!=X::Kit || !Done;
        if (!IsValid(Part) || !Part->IsRegistered() || Part->IsVisible()!=Visible) return false;
        if (!Visible) continue;
        const auto P=X::Place(V,I);
        if (!((Part->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001)) return false;
    }
    return true;
}

// №55. В репетиции после захвата руки сверяем именно установленную сцену.
// Скрытая крага остаётся в последнем видимом положении до конца плана.
bool APosadkaMode::CourtesySetReady() const
{
    namespace X=PosadkaCourtesy;
    const auto& V=Motel.Courtesy;
    if (Motel.Number!=55 || V.Pick!=1 || (V.Now!=X::Phase::Help && V.Now!=X::Phase::Review) ||
        Walker || !IsValid(Driver) || !IsValid(Car) || Car->IsActorTickEnabled() || StarletCar.Get()!=Car ||
        StarletReturn.Get()!=Car || Driver->GetPawn()!=Car || !IsValid(StarletRoom) || !IsValid(StarletEye) ||
        Driver->GetViewTarget()!=StarletEye || StarletParts.Num()!=X::Set::Count+1 ||
        StarletLights.Num()!=int(PosadkaStarlet::Lights(Motel).size())) return false;
    const auto* Root=StarletRoom->GetRootComponent();
    const auto* Lens=StarletEye->GetCameraComponent();
    if (!IsValid(Root) || !Root->IsRegistered() || !IsValid(Lens) || !Lens->IsRegistered()) return false;
    const auto Shot=X::Camera(V);
    const FVector Eye=StarletRoom->GetActorLocation()+FVector(Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z);
    if (StarletCut!=Shot.Cut || !((StarletEye->GetActorLocation()-Eye).SizeSquared()<.0001)) return false;
    const auto OnSet=[this](const USceneComponent* Item)
    {
        return IsValid(Item) && Item->IsRegistered() && Item->GetOwner()==StarletRoom;
    };
    const auto InPlace=[&](const UPosadkaHero* Actor,bool Friend)
    {
        const auto P=X::Where(V,Friend);
        return OnSet(Actor) && Actor->IsVisible() && Actor->HasRole(Friend) &&
            (Actor->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001;
    };
    if (!InPlace(StarletPatient,false) || !InPlace(StarletFriend,true)) return false;
    for (const auto* Light:StarletLights)
        if (!OnSet(Light) || !Light->IsVisible()) return false;
    for (int I=0;I<X::Set::Count;++I)
    {
        const auto* Part=StarletParts[I];
        if (!OnSet(Part) || !Part->IsVisible() || !(Part->GetRelativeLocation().SizeSquared()<.0001)) return false;
    }
    const auto* Glove=StarletParts[X::Set::Count];
    if (!OnSet(Glove) || Glove->IsVisible()!=X::Hand::Visible(V)) return false;
    if (!Glove->IsVisible()) return true;
    const auto P=X::Hand::Place(V);
    return (Glove->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001;
}

// №60. В общем номере стучат по столу. Оба телефона, регистрация
// и её дневной свет должны остаться скрытыми вплоть до смены плана.
bool APosadkaMode::SuiteSetReady() const
{
    namespace X=PosadkaSuite;
    const auto& V=Motel.Suite;
    if (Motel.Number!=60 || V.Seen!=3 || V.Pick!=1 || !V.Helped || V.Reply!=1 ||
        (V.Now!=X::Phase::Support && V.Now!=X::Phase::Review) ||
        Walker || !IsValid(Driver) || !IsValid(Car) || Car->IsActorTickEnabled() || StarletCar.Get()!=Car ||
        StarletReturn.Get()!=Car || Driver->GetPawn()!=Car || !IsValid(StarletRoom) || !IsValid(StarletEye) ||
        Driver->GetViewTarget()!=StarletEye || StarletParts.Num()!=X::Total ||
        StarletLights.Num()!=int(PosadkaStarlet::Lights(Motel).size())) return false;
    const auto* Root=StarletRoom->GetRootComponent();
    const auto* Lens=StarletEye->GetCameraComponent();
    if (!IsValid(Root) || !Root->IsRegistered() || !IsValid(Lens) || !Lens->IsRegistered()) return false;
    const auto Shot=X::Camera(V);
    const FVector Eye=StarletRoom->GetActorLocation()+FVector(Shot.Eye.X,Shot.Eye.Y,Shot.Eye.Z);
    const FVector Aim=StarletRoom->GetActorLocation()+FVector(Shot.Target.X,Shot.Target.Y,Shot.Target.Z);
    if (StarletCut!=Shot.Cut || Lens->FieldOfView!=float(Shot.Fov) ||
        !((StarletEye->GetActorLocation()-Eye).SizeSquared()<.0001) ||
        !((StarletEye->GetActorForwardVector()-(Aim-Eye).GetSafeNormal()).SizeSquared()<1.e-6)) return false;
    const auto OnSet=[this](const USceneComponent* Item)
    {
        return IsValid(Item) && Item->IsRegistered() && Item->GetOwner()==StarletRoom;
    };
    const auto InPlace=[&](const UPosadkaHero* Actor,bool Friend)
    {
        const auto P=X::Where(V,Friend);
        return OnSet(Actor) && Actor->IsVisible() && Actor->HasRole(Friend) &&
            (Actor->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001;
    };
    if (!InPlace(StarletPatient,false) || !InPlace(StarletFriend,true)) return false;
    for (int I=0;I<StarletLights.Num();++I)
    {
        const auto* Light=StarletLights[I];
        const auto& Spec=PosadkaStarlet::Lights(Motel)[I];
        const auto P=Spec.P;
        if (!OnSet(Light) || Light->IsVisible()==Spec.Lobby ||
            !((Light->GetRelativeLocation()-FVector(P.X,P.Y,P.Z)).SizeSquared()<.0001)) return false;
    }
    for (int I=0;I<X::Total;++I)
    {
        auto* Part=StarletParts[I];
        const bool Show=I==X::SuiteShell || I==X::Table;
        if (!OnSet(Part) || !Part->GetNumSections() || Part->IsVisible()!=Show) return false;
        if (Show && !(Part->GetRelativeLocation().SizeSquared()<.0001)) return false;
    }
    return true;
}

bool APosadkaMode::UpdateStarlet()
{
    namespace S=PosadkaStarlet;
    if (!IsValid(StarletRoom) || !IsValid(StarletEye) || !IsValid(Driver) || !IsValid(Car) ||
        !StarletReturn.IsValid() || StarletCar.Get()!=Car || Driver->GetPawn()!=StarletReturn.Get() ||
        (StarletCut>=0 && Driver->GetViewTarget()!=StarletEye) ||
        !IsValid(StarletPatient) || !StarletPatient->IsRegistered() || !StarletPatient->HasRole(false) ||
        !IsValid(StarletFriend) || !StarletFriend->IsRegistered() || !StarletFriend->HasRole(true) ||
        StarletParts.Num()!=S::PartCount(Motel) || StarletLights.Num()!=int(S::Lights(Motel).size())) return false;
    // При снятии компонента с регистрации актёр ещё может оставаться живым.
    const auto* Root=StarletRoom->GetRootComponent();
    auto* Lens=StarletEye->GetCameraComponent();
    if (!IsValid(Root) || !Root->IsRegistered() || !IsValid(Lens) || !Lens->IsRegistered()) return false;
    const bool Spot=Motel.Number==36;
    if ((Spot || Motel.Number==45 || Motel.Number==67 || (Motel.Number==93 && Motel.Summit.NeedsCar())) && !UpdateSpotCars()) return false;
    if (Motel.Number==57 && (!Motel.Eight.Active() || Walker)) return false;
    if (Motel.Number==56 && (!Motel.Brace.Active() || Walker)) return false;
    if (Motel.Number==55 && (!Motel.Courtesy.Active() || Walker)) return false;
    if (Motel.Number==54 && (!Motel.BusStop.Active() || Walker)) return false;
    if (Motel.Number==93 && (!Motel.Summit.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Summit.WantsFriend())) return false;
    if (Motel.Number==91 && (!Motel.Desk.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Desk.WantsFriend())) return false;
    if (Motel.Number==90 && (!Motel.Pardon.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Pardon.WantsFriend())) return false;
    if (Motel.Number==89 && (!Motel.Landing.Active() || Walker ||
        (Story.Lead==PosadkaStory::Hero::Utyug)!=Motel.Landing.WantsFriend())) return false;
    if (Motel.Number==88 && (!Motel.Rotor.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==87 && (!Motel.Rocco.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==86 && (!Motel.Roof.Active() || Walker ||
        Motel.Roof.Partner!=(Story.Lead==PosadkaStory::Hero::Utyug))) return false;
    if (Motel.Number==85 && (!Motel.Grace.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==84 && (!Motel.Price.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==83 && (!Motel.Wharf.Active() || Walker)) return false;
    if (Motel.Number==82 && (!Motel.Gift.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==80 && (!Motel.Reel.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==79 && (!Motel.Halt.Active() || Walker)) return false;
    if (Motel.Number==78 && (!Motel.Spool.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==77 && (!Motel.Lot.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==76 && (!Motel.Silence.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==75 && (!Motel.Pier.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==74 && (!Motel.Backwater.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==73 && (!Motel.Apron.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==72 && (!Motel.Cargo.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==71 && (!Motel.Relay.Active() || Walker)) return false;
    if (Motel.Number==70 && (!Motel.Midnight.Active() || Walker)) return false;
    if (Motel.Number==69 && (!PosadkaAirlift::OnSet(Motel.Airlift) || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==68 && (!Motel.Left.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==67 && (!Motel.Meet.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==66 && (!Motel.Score.Active() || Walker || Story.Lead!=PosadkaStory::Hero::Utyug)) return false;
    if (Motel.Number==65 && (!Motel.Heir.Active() || !IsValid(Walker) || Driver->GetPawn()!=Walker ||
        Story.Lead!=PosadkaStory::Hero::Tsarev)) return false;
    if (Motel.Number==64 && (!Motel.Cinema.Active() || Walker)) return false;
    if (Motel.Number==63 && (!Motel.Solo.Active() || Walker)) return false;
    if (Motel.Number==62 && (!Motel.Tour.Active() || Walker)) return false;
    if (Motel.Number==60 && (!Motel.Suite.Active() || Walker)) return false;
    if (Motel.Number==59 && (!Motel.Pool.Active() || Walker)) return false;
    if (Motel.Number==52 && (!Motel.Fund.Active() || Walker)) return false;
    if (Motel.Number==51 && (!Motel.Studio.Active() || Walker)) return false;
    if (Motel.Number==50 && (!Motel.Window.Active() || Walker)) return false;
    if (Motel.Number==49 && (!Motel.Contract.Active() || Walker)) return false;
    if (Motel.Number==48 && (!Motel.Concert.Active() || Walker)) return false;
    if (Motel.Number==45 && (!Motel.Change.Active() || Walker)) return false;
    if (Motel.Number==44 && (!Motel.Knock.Active() || Walker)) return false;
    if (Motel.Number==43 && (!Motel.Dub.Active() || Walker)) return false;
    if (Motel.Number==42 && (!Motel.Visit.Active() || Walker)) return false;
    if (Motel.Number==41 && (!Motel.Showcase.Active() || Walker)) return false;
    if (Motel.Number==40 && (!Motel.Proof.Active() || Walker)) return false;
    if (Motel.Number==39 && (!Motel.Appraisal.Active() || Walker)) return false;
    if (Motel.Number==38 && (Walker || !Motel.Market.Active())) return false;
    if (Motel.Number==37 && (Walker || !Motel.Warm.Active() || !IsValid(WarmGuest) ||
        !WarmGuest->WarmTake(Motel.Warm))) return false;
    const auto Frame=S::Camera(Motel);
    const bool Cut=StarletCut!=Frame.Cut;
    for (int I=0;I<StarletParts.Num();++I)
    {
        auto* Mesh=StarletParts[I];
        if (!IsValid(Mesh) || !Mesh->IsRegistered()) return false;
        const bool Show=S::Visible(Motel,I);
        const bool Weighing=Motel.Number==39 && ((I>=PosadkaAppraisal::Needle &&
            I<=PosadkaAppraisal::Bronze) || I==PosadkaAppraisal::Trace);
        const bool Yard=Motel.Number==42 && (I==PosadkaMothersYard::Leaf || I==PosadkaMothersYard::Axle ||
            I==PosadkaMothersYard::Spare || I==PosadkaMothersYard::Stamp);
        const bool Pad=(Motel.Number==37 && (I==PosadkaWarm::Basket || I==PosadkaWarm::Fob || I==PosadkaWarm::Blade)) ||
            (Motel.Number==93 && PosadkaSummit::Moves(Motel.Summit,I)) ||
             Motel.Number==91 || Motel.Number==90 || Motel.Number==89 || (Motel.Number==88 && I>=PosadkaRotor::Craft::Main) || (Motel.Number==87 && I>=PosadkaRocco::DogBase) || (Motel.Number==86 && I>=PosadkaRoof::Host) || (Motel.Number==85 && I>=PosadkaGrace::Host) || (Motel.Number==84 && I>=PosadkaWharf::Host) || (Motel.Number==83 && I>=PosadkaWharf::Door) || (Motel.Number==82 && I>=PosadkaGift::Shadow) || Motel.Number==80 || (Motel.Number==79 && I>=PosadkaHalt::Ticket) || (Motel.Number==78 && I>=PosadkaSpool::Cell) ||
            (Motel.Number==77 && I>=PosadkaLot::Phone) ||
            (Motel.Number==76 && I>=PosadkaSilence::KeyOne) ||
            (Motel.Number==75 && (I==PosadkaPier::PlaneWing || I>=PosadkaPier::BoatHull)) ||
            (Motel.Number==74 && I>=PosadkaBackwater::Wheel) ||
            (Motel.Number==73 && I>=PosadkaApron::Button) ||
            (Motel.Number==72 && I>=PosadkaCargo::Trunk) ||
            (Motel.Number==71 && I>=PosadkaRelay::Wheel) ||
            (Motel.Number==70 && I>=PosadkaMidnight::Ledger) ||
            (Motel.Number==69 && I>=PosadkaAirlift::Stencil) ||
            (Motel.Number==68 && I>=PosadkaLeft::LeftKey) ||
            (Motel.Number==67 && I>=PosadkaMeet::Finger) ||
            (Motel.Number==66 && I>=PosadkaScore::Fracture) ||
            (Motel.Number==65 && I>=PosadkaHeir::Current) ||
            (Motel.Number==64 && I>=PosadkaCinema::Packet) ||
            (Motel.Number==63 && I>=PosadkaSolo::Counter) ||
            (Motel.Number==62 && I>=PosadkaTour::Stamp) || (Motel.Number==60 && I>=PosadkaSuite::VCard) || (Motel.Number==59 && I>=PosadkaFund::Key) || (Motel.Number==57 && I>=4) || (Motel.Number==56 && I>=3) || (Motel.Number==55 && I==PosadkaCourtesy::Set::Count) || (Motel.Number==54 && I>0) || (Motel.Number==52 && I>=PosadkaAdvance::Woofer) ||
            (Motel.Number==51 && I>=PosadkaStudio::Left) ||
            (Motel.Number==50 && I==PosadkaWindow::Slider) ||
            (Motel.Number==49 && (I==PosadkaContract::Slip || I==PosadkaContract::Press ||
            I==PosadkaContract::Ink || I==PosadkaContract::FirstSign || I==PosadkaContract::SecondSign)) ||
            (Motel.Number==45 && I>=PosadkaSpare::Ring && I<=PosadkaSpare::Coin) ||
            (Motel.Number==44 && I==PosadkaLatch::Tray) ||
            (Motel.Number==43 && I>=PosadkaWall::Pad1) ||
            (Motel.Number==41 && I>=PosadkaDuet::Strip1 && I<=PosadkaDuet::Strip3);
        if (Cut || Spot || Yard || Pad || (Motel.Number==33 && I>=3) || (Motel.Number==39 && I==PosadkaAppraisal::Trace))
            Mesh->SetVisibility(Show);
        const bool Mixing=Motel.Number==40 && ((I>=PosadkaProof::Track1 && I<=PosadkaProof::Needle) ||
            I==PosadkaProof::Fader);
        if (Show && (Cut || Spot || Yard || Pad || Mixing || Weighing || (Motel.Number==33 && I>=2 && I!=3) || (Motel.Number==30 && I>=PosadkaDelights::Envelope) || (Motel.Number==28 && I==S::Bird) || I==S::Slider || (I==S::Tag && Motel.Lobby())))
        {
            if (Motel.Number==93 && Motel.Summit.AtBridge() && I>=PosadkaSummit::Splash && I<PosadkaSummit::Yard)
            {
                const auto Water=PosadkaWave::Surface(Motel.Summit,I-PosadkaSummit::Splash);
                Mesh->SetRelativeScale3D(FVector(Water.Size.X,Water.Size.Y,Water.Size.Z));
            }
            const auto Prop=S::Position(Motel,I);
            Mesh->SetRelativeLocationAndRotation(FVector(Prop.P.X,Prop.P.Y,Prop.P.Z),FRotator(Prop.Pitch,Prop.Yaw,Prop.Roll));
        }
    }
    for (int I=0;I<StarletLights.Num();++I)
    {
        auto* Light=StarletLights[I];
        if (!IsValid(Light) || !Light->IsRegistered()) return false;
        const auto& Spec=S::Lights(Motel)[I];
        if ((Motel.Number==37 && Cut) || (Motel.Number==93 && PosadkaSummit::Travels(I,Cut)) || Spot || (Cut && Motel.Number==41) || (Motel.Number==66 && I==PosadkaScore::MovingLight))
        {
            const auto P=S::LightPosition(Motel,I);
            Light->SetRelativeLocation(FVector(P.X,P.Y,P.Z));
        }
        if (Cut || Spot) Light->SetVisibility(Spec.Lobby==Motel.Lobby());
        if (Cut || Spot || (Motel.Number==37 && Motel.Warm.Now==PosadkaWarm::Phase::Watch) || (Motel.Number==93 && PosadkaSummit::Pulses(I)) || Motel.Number==91 || Motel.Number==90 || Motel.Number==89 || Motel.Number==88 || Motel.Number==87 || Motel.Number==86 || Motel.Number==85 || Motel.Number==84 || Motel.Number==83 || Motel.Number==82 || Motel.Number==80 || Motel.Number==79 || Motel.Number==78 || Motel.Number==77 || Motel.Number==76 || Motel.Number==75 || Motel.Number==74 || Motel.Number==73 || Motel.Number==72 || Motel.Number==71 || Motel.Number==70 || Motel.Number==69 || Motel.Number==68 || Motel.Number==67 || Motel.Number==66 || Motel.Number==65 || Motel.Number==64 || Motel.Number==63 || Motel.Number==57 || Motel.Number==56 || Motel.Number==55 || Motel.Number==48 || Motel.Number==41 || Motel.Number==28 || Motel.Number==33 || Motel.Number==34 || Spec.Lobby) Light->SetIntensity(S::Output(Motel,I));
    }
    const auto Perform=[&](UPosadkaHero* Actor,S::Mark Where,bool Show)
    {
        if (Cut || (Motel.Number==49 && Actor->IsVisible()!=Show)) Actor->SetVisibility(Show,true);
        if (Cut || Spot || Motel.Number==93 || Motel.Number==91 || Motel.Number==90 || Motel.Number==89 || Motel.Number==88 || Motel.Number==87 || Motel.Number==86 || Motel.Number==85 || Motel.Number==84 || Motel.Number==83 || Motel.Number==82 || Motel.Number==80 || Motel.Number==79 || Motel.Number==78 || Motel.Number==77 || Motel.Number==76 || Motel.Number==75 || Motel.Number==62 || Motel.Number==60 || Motel.Number==57 || Motel.Number==56 || Motel.Number==55 || Motel.Number==29 || Motel.Number==33)
        {
            Actor->SetRelativeLocationAndRotation(FVector(Where.X,Where.Y,Where.Z),FRotator(0.,Where.Yaw,0.));
        }
        if (Show) Actor->StarletTake(Motel);
    };
    if (Motel.Number==93 && Motel.Summit.AtTower())
    {
        if (!IsValid(TermsCaptain) || !TermsCaptain->IsRegistered() || !TermsCaptain->HasCaptain()) return false;
        Perform(TermsCaptain,PosadkaStairs::Officer::Where(Motel.Summit),Motel.Summit.AtStairs());
    }
    Perform(StarletPatient,S::Writer(Motel),S::ShowWriter(Motel));
    Perform(StarletFriend,S::Partner(Motel),S::ShowPartner(Motel));
    const auto WorldPoint=[&](S::Point V){return StarletRoom->GetActorLocation()+FVector(V.X,V.Y,V.Z);};
    const FVector Eye=WorldPoint(Frame.Eye),Target=WorldPoint(Frame.Target);
    // Повтор входа или заново показанное окно подъёма могут вернуть
    // ту же камеру на исходную отметку без смены номера плана.
    // Сравнить до перемещения, чтобы повторный показ той же позы
    // в этом кадре не сообщал движку о второй склейке.
    const bool DeskReset=Motel.Number==23 && Motel.Now==S::Step::Desk && Motel.T==0.;
    const bool HaltReset=Motel.Number==79 && Motel.Halt.T==0. &&
        (Motel.Halt.Now==PosadkaHalt::Phase::Entry || Motel.Halt.Now==PosadkaHalt::Phase::Lift);
    const bool Retake=(DeskReset || HaltReset) && (StarletEye->GetActorLocation()-Eye).SizeSquared()>1.e-8;
    StarletEye->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
    Lens->SetFieldOfView(float(Frame.Fov));
    if (StarletCut<0)
    {
        Driver->SetViewTarget(StarletEye);
        if (Driver->GetViewTarget()!=StarletEye) return false;
    }
    if ((Cut || Retake) && Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    StarletCut=Frame.Cut;
    return true;
}

void APosadkaMode::StopStarlet(bool bResume)
{
    StopStarletSound();
    if (Motel.Number==57) StopEightSound();
    if (Motel.Number==56) StopBraceSound();
    if (Motel.Number==55) StopCourtesySound();
    if (Motel.Number==54) StopBusStopSound();
    if (Motel.Number==93) {StopSummitSound();ReleaseTerms();}
    if (Motel.Number==92) ReleaseClash(bResume);
    if (Motel.Number==91) {StopDeskSound();StopSpoolSound();}
    if (Motel.Number==90) StopPardonSound();
    if (Motel.Number==89) StopLandingSound();
    if (Motel.Number==88) StopRotorSound();
    if (Motel.Number==87) StopRoccoSound();
    if (Motel.Number==86) StopRoofSound();
    if (Motel.Number==85) StopGraceSound();
    if (Motel.Number==84) StopPriceSound();
    if (Motel.Number==83) StopWharfSound();
    if (Motel.Number==82) StopGiftSound();
    if (Motel.Number==80) StopReelSound();
    if (Motel.Number==79) StopHaltSound();
    if (Motel.Number==78) StopSpoolSound();
    if (Motel.Number==77) StopLotSound();
    if (Motel.Number==76) StopSilenceSound();
    if (Motel.Number==75) StopPierSound();
    if (Motel.Number==74) StopBackwaterSound();
    if (Motel.Number==73) StopApronSound();
    if (Motel.Number==72) StopCargoSound();
    if (Motel.Number==71) StopRelaySound();
    if (Motel.Number==70) StopMidnightSound();
    if (Motel.Number==69 || Motel.Airlift.Road()) StopAirliftSound();
    if (Motel.Number==68) StopLeftSound();
    if (Motel.Number==67) StopMeetSound();
    if (Motel.Number==66) StopScoreSound();
    if (Motel.Number==65) StopHeirSound();
    if (Motel.Number==64) StopCinemaSound();
    if (Motel.Number==63) StopSoloSound();
    if (Motel.Number==62) StopTourSound();
    if (Motel.Number==60) StopSuiteSound();
    if (Motel.Number==59) StopFundSound();
    if (Motel.Number==52) StopAdvanceSound();
    if (Motel.Number==51) StopStudioSound();
    if (Motel.Number==50) StopWindowSound();
    if (Motel.Number==49) StopContractSound();
    if (Motel.Number==48) StopOpenAirSound();
    if (Motel.Number==45) StopSpareSound();
    if (Motel.Number==44) {StopLatchSound();StopWallSound();}
    if (Motel.Number==43) StopWallSound();
    if (Motel.Number==42) StopLetterSound();
    if (Motel.Number==41) StopDuetSound();
    if (Motel.Number==40) StopProofSound();
    if (Motel.Number==39) StopAppraisalSound();
    if (Motel.Number==38) StopMarketSound();
    if (Motel.Number==37 || WarmGuest) StopWarmSound();
    if (Motel.Number==36) StopSpotSound();
    if (Motel.Number==34) StopHomeSound();
    if (Motel.Number==33) StopCheckoutSound();
    if (Motel.Number==28) StopDawnSound();
    if (Motel.Number==30) StopDelightsSound();
    if (Motel.Number==29) StopStepsSound();
    // Не трогаем чужой ракурс. При смене пешки под нашей камерой отдать вид новой.
    if (bResume && StarletEye && IsValid(Driver) && Driver->GetViewTarget()==StarletEye && IsValid(Driver->GetPawn()))
    {
        Driver->SetViewTarget(Driver->GetPawn());
        if (Driver->PlayerCameraManager) Driver->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if (IsValid(StarletEye)) StarletEye->Destroy();
    if (IsValid(WarmGuest)) WarmGuest->Destroy();
    WarmGuest=nullptr;
    if (IsValid(StarletRoom)) StarletRoom->Destroy();
    if (bResume && bStarletPaused && StarletCar.IsValid()) StarletCar.Get()->SetActorTickEnabled(true);
    StarletCar=nullptr;
    bStarletPaused=false;
    StarletReturn=nullptr;
    StarletRoom=nullptr;
    StarletEye=nullptr;
    StarletCut=-1;
    StarletPatient=StarletFriend=nullptr;
    SpotCars.Reset();
    StarletParts.Reset();
    StarletLights.Reset();
    Motel={};
}
