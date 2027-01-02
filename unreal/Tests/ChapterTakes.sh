#!/usr/bin/env bash
# Из unreal/ — bash Tests/ChapterTakes.sh Content/PosadkaStory/Voices Saved/ChapterTakes
# Третий аргумент Docs/Handoff включает проверку полной поставки №49–63.
# Четвёртый аргумент r02.mp3 включает замеры звука в chapter-mix.csv.
# Прогон №47–93. Вне UE заменены устройство, очередь и файловая система.
# Читаем PCM из отдельной поставки, без копирования в Content или записи звука.
set -euo pipefail
voices=${1:?Content/PosadkaStory/Voices}
out=${2:?Saved/ChapterTakes}
mkdir -p "$out"
src=Source/Posadka35
# Берём устройство из ChapterAudio, вместо заглушек берём
# реальные игровые загрузчики. Код проверок остальных глав не нужен.
{
sed -e 's/"ConvoyDub.h"/"PosadkaConvoyLines.h"/' -e '/^namespace PosadkaChapterSpeech$/,$d' Tests/ChapterAudio.cpp
cat <<'CPP'
#include "TakesFiles.h"
#include "PlayoutTimes.h"
#include "FundTakes.h"
#include "TourTakes.h"
#include "SoloTakes.h"
#include "CinemaTakes.h"
#include "HeirTakes.h"
#include "BackwaterTakes.h"
#include "PierTakes.h"
#include "SilenceTakes.h"
#include "LotTakes.h"
#include "LineTakes.h"
#include "PriceTakes.h"
#include "GraceTakes.h"
#include "RoofTakes.h"
#include "RoccoTakes.h"
#include "DeskTakes.h"
#include "PardonTakes.h"
#include "LandingTakes.h"
#include "RotorTakes.h"
#include "WharfTakes.h"
#include "GiftTakes.h"
#include "ReelTakes.h"
#include "HaltTakes.h"
#include "SpoolTakes.h"
#include "ApronTakes.h"
#include "CargoTakes.h"
#include "RelayTakes.h"
#include "MidnightTakes.h"
#include "AirliftTakes.h"
#include "LeftTakes.h"
#include "MeetTakes.h"
#include "ScoreTakes.h"
#include "SuiteTakes.h"
#include "ChapterSync.h"
#include "VoiceMix.h"
CPP
for part in Convoy OpenAir Contract Window Studio Advance BankYard BusStop Courtesy Brace Eight Escape Fund Suite Cylinder Tour Solo Cinema Heir Score Meet Left Airlift Midnight Relay Cargo Apron Backwater Pier Silence Lot Spool Halt Reel Line Gift Wharf Price Grace Roof Rocco Rotor Landing Pardon Desk Terms Summit; do
    sed '/^#include/d' "$src/Posadka${part}Lines.cpp"
done
sed -n '/^void APosadkaMode::LotGain(/,/^}/p; /^void PlayChapterSignal(/,/^}/p; /^void APosadkaMode::\(Convoy\|OpenAir\|Contract\|Window\|Studio\|BankYard\|StopBankYard\|BusStop\|StopBusStop\|Courtesy\|StopCourtesy\|Brace\|StopBrace\|Eight\|StopEight\|Escape\|StopEscape\|Fund\|StopFund\|Suite\|StopSuite\|Tour\|StopTour\|Solo\|StopSolo\|Cinema\|StopCinema\|Heir\|StopHeir\|Line\|StopLine\|Reel\|StopReel\|Gift\|StopGift\|Wharf\|StopWharf\|Grace\|StopGrace\|Roof\|StopRoof\|Rocco\|StopRocco\|Summit\|StopSummit\|Terms\|StopBend\|Desk\|StopDesk\|Pardon\|StopPardon\|Landing\|StopLanding\|Rotor\|StopRotor\|Price\|StopPrice\|Halt\|StopHalt\|Spool\|SpoolKnock\|StopSpool\|Lot\|LotCompare\|StopLot\|Silence\|StopSilence\|Pier\|StopPier\|Backwater\|StopBackwater\|Apron\|StopApron\|Cargo\|StopCargo\|Relay\|StopRelay\|Midnight\|StopMidnight\|Airlift\|StopAirlift\|Left\|StopLeft\|Meet\|StopMeet\|Score\|StopScore\|Cylinder\|StopCylinder\|Advance\|StopAdvance\|StopOpenAir\|StopContract\|StopWindow\|StopStudio\)Sound(/,/^}/p' "$src/PosadkaChapterSound.cpp"
cat <<'CPP'
using Pcm=std::vector<int16>;
namespace Convoy=PosadkaConvoy::Dialogue;
namespace Concert=PosadkaOpenAir::Dialogue;
namespace Contract=PosadkaContract::Dialogue;
namespace Window=PosadkaWindow::Dialogue;
namespace Studio=PosadkaStudio::Dialogue;
namespace Advance=PosadkaAdvance::Dialogue;

static int Chapter;
static std::map<std::string,int> Expected;
static std::string Id(const Convoy::Line& L){return L.Key;}
static std::string Id(const Studio::Line& L){return L.Part.Id;}
static std::string Id(const Advance::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaBusStop::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaCourtesy::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaBrace::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaEight::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaTour::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaSolo::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaCinema::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaHeir::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaBackwater::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaPier::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaSilence::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaLine::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaGrace::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaRoof::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaRocco::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaDesk::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaPardon::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaLanding::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaRotor::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaPrice::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaWharf::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaGift::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaReel::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaHalt::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaSpool::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaLot::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaApron::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaCargo::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaRelay::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaMidnight::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaAirlift::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaLeft::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaMeet::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaScore::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaSuite::Dialogue::Line& L){return L.Part.Id;}
static std::string Id(const PosadkaFund::Dialogue::Line& L){return L.Part.Id;}
template<class Line> std::string Id(const Line& L){return L.Part.Key;}

// Независимо от построенного игрой пути читаем ожидаемый файл с диска.
// Повтор диска в №49 использует оригинал из №48.
template<class Line,class Take=int> bool Reference(Pcm& Track,const Line& L,Take V={})
{
    const auto Key=Id(L);
    const int Part=Key=="m48_both" ? 48:Chapter==68 && Key.starts_with("m67_") ? 67:Chapter;
    Expected[Key]=Part;
    const auto P=Content/"PosadkaStory/Voices"/std::to_string(Part)/(Key+".pcm");
    if (!fs::is_regular_file(P)) return false;
    std::ifstream In(P,std::ios::binary);
    const std::vector<uint8> Data(std::istreambuf_iterator<char>(In),{});
    const auto Before=Track;
    if constexpr (std::is_same_v<Line,Convoy::Line>)
        assert(Convoy::Mix(Track,L,Data.data(),Data.size()));
    else
        assert(Overlay(Track,L,Data.data(),Data.size()));
    const auto First=L.StartMs*96;
    assert(!std::equal(Track.begin()+First,Track.begin()+First+Data.size()*2,Before.begin()+First));
    if constexpr (!std::is_same_v<Take,int>)
    {
        if (ChapterSync::Log.is_open()) ChapterSync::Check(Chapter,V,L,Data,Before,Track);
        if (VoiceMix::Log.is_open()) VoiceMix::Check(Chapter,Key,V,L,Data,Before,Track);
    }
    ++Played[Key];
    return true;
}

void Verify(const Pcm& Ref,const TWeakObjectPtr<UAudioComponent>& Notice)
{
    assert(Notice.IsValid()==!Ref.empty());
    if (!Ref.empty()) assert(Device.Playing && Device.Wave->Queued==Ref);
}

int main(int argc,char** argv)
{
    assert(argc==2 || argc==3 || argc==5);
    if (argc>=3)
    {
        ChapterSync::Log.open(argv[2]);
        assert(ChapterSync::Log);
    }
    const auto Voices=fs::canonical(argv[1]);
    Content=Voices.parent_path().parent_path();
    assert(Content/"PosadkaStory/Voices"==Voices);
    const auto Read=[](Pcm& Track,const auto& L){return Reference(Track,L);};
    const auto At=[](const auto& State)
    {
        return [&](Pcm& Track,const auto& L){return Reference(Track,L,State);};
    };
    APosadkaMode M;
    Chapter=47;
    for (const auto& L:Convoy::Lines) Expected[L.Key]=47; // Дубли на случай отсутствия нового заказа.
    for (int Driver:{1,2}) for (bool Known:{false,true})
    for (int I=0;I<=int(Convoy::Event::Finish);++I)
    {
        M.ConvoyOrder.First=Driver;M.Chapters.Book.Choice[46]=Known ? 3:1;
        const auto Cue=Convoy::Event(I);
        M.ConvoySound(Cue);
        bool Used=false;
        Verify(Convoy::Render(Cue,Driver,Known,Used,Read),M.ConvoyNotice);
        assert(M.Convoy.Recorded==Used);
    }
    Chapter=48;
    auto& V=M.Motel.Concert;
    for (int Prev:{1,2,3}) for (bool Coin:{false,true})
    for (int Pick=1;Pick<=1+int(Coin);++Pick) for (int Deal:{1,2})
    {
        V.Single=Prev==2;V.Tow=Prev==3;V.Coin=Coin;V.Pick=Pick;V.Deal=Deal;
        for (int I=0;I<=int(PosadkaOpenAir::Phase::Review);++I)
        {
            V.Cut(PosadkaOpenAir::Phase(I));
            M.OpenAirSound();
            Verify(Concert::Render(V,nullptr,Read),M.ConcertNotice);
        }
    }
    // «Харовск!» занимает две позиции. В варианте с пятаком ответы разные.
    assert(Requests.at("m48_crowd_city")==8);
    assert(Requests.at("m48_crowd_change")==2 && Requests.at("m48_crowd_more")==2);
    if (argc==5) VoiceMix::Begin(M.StoryMaster,argv[3],argv[4]);
    Chapter=49;
    auto& C=M.Motel.Contract;
    for (int Pick:{1,2,3}) for (bool Stamp:{false,true})
    for (int I=0;I<=int(PosadkaContract::Phase::Review);++I)
    {
        C.Public=Pick!=2;C.Pick=Pick;C.Stamped=Stamp;
        C.Cut(PosadkaContract::Phase(I));
        M.ContractSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Contract))<1.e-5);
        Verify(Contract::Render(C,At(C)),M.ContractNotice);
    }
    Chapter=50;
    auto& W=M.Motel.Window;
    for (int Deal:{1,2,3}) for (bool Stamp:{false,true})
    for (int I=0;I<=int(PosadkaWindow::Phase::Review);++I)
    {
        W.Pick=Deal;W.Deal=Deal;W.Stamped=Stamp;
        W.Cut(PosadkaWindow::Phase(I));
        W.Row=W.Now==PosadkaWindow::Phase::Wrong ? (Stamp ? 2:W.Target()==0 ? 1:0):W.Target();
        M.WindowSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Window))<1.e-5);
        Verify(Window::Render(W,At(W)),M.WindowNotice);
    }
    Chapter=51;
    auto& S=M.Motel.Studio;
    for (int Pick:{1,2,3}) for (bool Coin:{false,true})
    for (int I=0;I<=int(PosadkaStudio::Phase::Review);++I)
    {
        S.Pick=Pick;S.Deal=Pick==3 ? 2:Pick==2 ? 3:1;
        S.Coin=Coin;S.Friend=Pick!=1;
        S.Cut(PosadkaStudio::Phase(I));
        M.StudioSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Studio))<1.e-5);
        Verify(Studio::Render(S,&M.StoryMaster,At(S)),M.StudioNotice);
    }

    Chapter=52;
    auto& A=M.Motel.Fund;
    using Phase=PosadkaAdvance::Phase;
    using Feed=PosadkaAdvance::Feed;
    const auto Visit=[&](Phase P)
    {
        const int Before=M.MasterRequests;
        A.Cut(P);
        M.AdvanceSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Fund))<1.e-5);
        const bool NeedsMaster=P==Phase::Live || P==Phase::Trial || (P==Phase::Inspect && A.Item==1);
        assert(M.MasterRequests==Before+int(NeedsMaster));
        Verify(Advance::Render(A,&M.StoryMaster,At(A)),M.AdvanceNotice);
    };
    Visit(Phase::Idle);
    for (int Prev:{1,2,3})
    {
        A.Solo=Prev==2;A.Sorry=Prev==3;
        Visit(Phase::Entry);
    }
    for (int Item:{1,2})
    {
        A.Item=Item;
        Visit(Phase::Bench);
        Visit(Phase::Inspect);
    }
    Visit(Phase::Choose);
    for (int Pick:{1,2})
    {
        A.Pick=Pick;
        Visit(Phase::Answer);
        Visit(Phase::Review);
    }
    A.Pick=3;
    for (auto F:{Feed::Box,Feed::Van,Feed::Hall,Feed::Coin})
    {
        A.Source=F;
        for (int Gain:{1,2,3})
        {
            A.Gain=Gain;
            Visit(Phase::Tune);
            Visit(Phase::Trial);
        }
        A.Gain=A.Need();
        Visit(Phase::Live);
        Visit(Phase::Review);
    }

    Chapter=53;
    const int BeforeYard=M.MasterRequests;
    for (int I=0;I<=int(PosadkaBankYard::Event::Arrive);++I)
    {
        const auto Cue=PosadkaBankYard::Event(I);
        M.BankYardSound(Cue);
        Verify(PosadkaBankYard::Dialogue::Render(Cue,At(Cue)),M.BankYardNotice);
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopBankYardSound();
    assert(!M.BankYardNotice.IsValid());

    Chapter=54;
    using Stage=PosadkaBusStop::Phase;
    auto& Stop=M.Motel.BusStop;
    const auto StopPhase=[&](Stage P)
    {
        Stop.Cut(P);
        M.BusStopSound();
        Verify(PosadkaBusStop::Dialogue::Render(Stop,At(Stop)),M.BusStopNotice);
    };
    for (int Way:{1,2,3}) for (bool Waiver:{false,true})
    {
        Stop={};
        Stop.Call=Way==3;
        Stop.Detour=Way!=1;
        Stop.Seal=Waiver;
        StopPhase(Stage::Entry);
        StopPhase(Stage::Observe);
        StopPhase(Stage::Check);
        StopPhase(Stage::Choose);
        for (int Pick=1;Pick<=2+int(Stop.Third());++Pick)
        {
            Stop.Pick=Pick;
            StopPhase(Stage::Answer);
            if (Pick!=1)
            {
                StopPhase(Stage::Signal);
                StopPhase(Stage::Miss);
            }
            StopPhase(Stage::Depart);
            StopPhase(Stage::Review);
        }
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopBusStopSound();
    assert(!M.BusStopNotice.IsValid());

    Chapter=55;
    using Lobby=PosadkaCourtesy::Phase;
    auto& Scene=M.Motel.Courtesy;
    const auto PlayLobby=[&](Lobby P)
    {
        Scene.Cut(P);
        M.CourtesySound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Courtesy))<1.e-5);
        Verify(PosadkaCourtesy::Dialogue::Render(Scene,At(Scene)),M.CourtesyNotice);
    };
    for (bool Whole:{false,true})
    {
        Scene={};
        Scene.Whole=Whole;
        for (auto P:{Lobby::Entry,Lobby::Blackout,Lobby::Switch,Lobby::Listen,Lobby::Choose}) PlayLobby(P);
        Scene.Pick=1;
        for (auto P:{Lobby::Grip,Lobby::Slip,Lobby::Help,Lobby::Review}) PlayLobby(P);
        Scene.Pick=2;
        PlayLobby(Lobby::Leave);
        PlayLobby(Lobby::Review);
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopCourtesySound();
    assert(!M.CourtesyNotice.IsValid());

    Chapter=56;
    using Stair=PosadkaBrace::Phase;
    auto& Door=M.Motel.Brace;
    const auto PlayDoor=[&](Stair P)
    {
        Door.Cut(P);
        M.BraceSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Brace))<1.e-5);
        Verify(PosadkaBrace::Dialogue::Render(Door,At(Door)),M.BraceNotice);
    };
    for (bool Help:{false,true}) for (bool Buddy:{false,true})
    {
        Door={};
        Door.GuardHelp=Help;Door.Buddy=Buddy;
        PlayDoor(Stair::Entry);
        PlayDoor(Stair::Ready);
        PlayDoor(Stair::Fall);
        for (int Pick:{1,2})
        {
            Door.Pick=Pick;
            for (int Hz:{30,60,120})
            {
                Door.Now=Stair::Fall;
                Door.T=Pick==1 ? 1.:1.65+1./Hz;
                const auto Full=PosadkaBrace::Foley::Sound(Door);
                M.BraceSound();
                assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Brace))<1.e-5);
                const auto& Tail=Device.Wave->Queued;
                const auto Offset=2*std::llround(48000.*Door.T);
                assert(M.BraceNotice.IsValid() && Tail.size()+Offset==Full.size());
                assert(!Tail[0] && !Tail[1] && std::equal(Tail.begin()+192,Tail.end(),Full.begin()+Offset+192));
            }
            PlayDoor(Stair::Result);
            if (Door.Lost()) PlayDoor(Stair::Lift);
            PlayDoor(Stair::Choose);
            for (int Priority:{1,2})
            {
                Door.Priority=Priority;
                PlayDoor(Stair::First);
                PlayDoor(Stair::Next);
                PlayDoor(Stair::Second);
                PlayDoor(Stair::Exit);
                PlayDoor(Stair::Review);
            }
        }
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopBraceSound();
    assert(!M.BraceNotice.IsValid());

    Chapter=57;
    using Round=PosadkaEight::Phase;
    auto& Call=M.Motel.Eight;
    const auto PlayRound=[&](Round P)
    {
        Call.Cut(P);
        M.EightSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(Call))<1.e-5);
        Verify(PosadkaEight::Dialogue::Render(Call,At(Call)),M.EightNotice);
    };
    for (int First:{0,1,2})
    {
        Call={};
        Call.First=First;
        PlayRound(Round::Entry);
    }
    for (int Bar:{0,1}) for (int Misses:{0,1,2})
    {
        Call.Bar=Bar;
        Call.Misses=Misses;
        PlayRound(Round::Ready);
        PlayRound(Round::Lead);
        PlayRound(Round::Count);
        if (Misses) PlayRound(Round::Slip);
    }
    for (int Outcome:{1,2,3}) for (bool Witness:{false,true})
    {
        Call={};
        Call.Bar=1;Call.Witness=Witness;
        Call.Help=Outcome==2;Call.BagLost=Outcome==3;
        PlayRound(Round::Reply);
        PlayRound(Round::Choose);
        Call.Pick=1;
        PlayRound(Round::Wait);
        Call.Pick=2;
        PlayRound(Round::Leave);
        PlayRound(Round::Review);
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopEightSound();
    assert(!M.EightNotice.IsValid());

    Chapter=58;
    for (bool Utug:{false,true})
    {
        M.Story.Lead=Utug ? PosadkaStory::Hero::Utyug:PosadkaStory::Hero::Tsarev;
        for (int I=0;I<=int(PosadkaEscape::Event::Arrive);++I)
        {
            const auto Cue=PosadkaEscape::Event(I);
            M.EscapeSound(Cue);
            assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(Cue))<1.e-5);
            Verify(PosadkaEscape::Dialogue::Render(Cue,Utug,At(Cue)),M.EscapeNotice);
        }
    }
    assert(M.MasterRequests==BeforeYard);
    M.StopEscapeSound();
    assert(!M.EscapeNotice.IsValid());

    Chapter=59;
    FundTakes([&](const char*,const PosadkaFund::Take& GarageTake)
    {
        M.Motel.Pool=GarageTake;
        M.FundSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Pool))<1.e-5);
        Verify(PosadkaFund::Dialogue::Render(GarageTake,At(GarageTake)),M.FundNotice);
    });
    M.StopFundSound();
    assert(!M.FundNotice.IsValid() && M.MasterRequests==BeforeYard);

    Chapter=60;
    SuiteTakes([&](const char*,const PosadkaSuite::Take& HotelTake)
    {
        M.Motel.Suite=HotelTake;
        M.SuiteSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Suite))<1.e-5);
        Verify(PosadkaSuite::Dialogue::Render(HotelTake,At(HotelTake)),M.SuiteNotice);
    });
    M.StopSuiteSound();
    assert(!M.SuiteNotice.IsValid() && M.MasterRequests==BeforeYard);
    for (const auto& Part:PosadkaSuite::Sheet)
        if (Part.Silent) assert(!Expected.contains(Part.Id) && !Requests.contains(Part.Id));

    Chapter=61;
    for (int I=0;I<=int(PosadkaCylinder::Event::Bad);++I)
    {
        const auto Cue=PosadkaCylinder::Event(I);
        M.CylinderSound(Cue);
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(Cue))<1.e-5);
        Verify(PosadkaCylinder::Dialogue::Render(Cue,At(Cue)),M.CylinderNotice);
    }
    M.StopCylinderSound();
    assert(!M.CylinderNotice.IsValid() && M.MasterRequests==BeforeYard);

    Chapter=62;
    TourTakes([&](const char*,const PosadkaTour::Take& BreakfastTake)
    {
        M.Motel.Tour=BreakfastTake;
        M.TourSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Tour))<1.e-5);
        Verify(PosadkaTour::Dialogue::Render(BreakfastTake,At(BreakfastTake)),M.TourNotice);
    });
    M.StopTourSound();
    assert(!M.TourNotice.IsValid() && M.MasterRequests==BeforeYard);
    for (const auto& Part:PosadkaTour::Sheet)
        if (Part.Silent) assert(!Expected.contains(Part.Id) && !Requests.contains(Part.Id));

    Chapter=63;
    SoloTakes([&](const char*,const PosadkaSolo::Take& StageTake)
    {
        const int Before=M.MasterRequests;
        M.Motel.Solo=StageTake;
        M.SoloSound();
        assert(std::abs(M.VoiceTail.End-PlayoutTimes::Length(M.Motel.Solo))<1.e-5);
        assert(M.MasterRequests==Before+int(StageTake.Now==PosadkaSolo::Phase::Live));
        Verify(PosadkaSolo::Dialogue::Render(StageTake,&M.StoryMaster,At(StageTake)),M.SoloNotice);
    });
    M.StopSoloSound();
    assert(!M.SoloNotice.IsValid());
    for (const auto& Part:PosadkaSolo::Sheet)
        assert(Expected.at(Part.Id)==63 && Requests.at(Part.Id)>0);

    if (argc==5) {VoiceMix::Finish(); M.StoryMaster={};}
    Chapter=64;
    CinemaTakes([&](const char*,const PosadkaCinema::Take& BoothTake)
    {
        const int Before=M.MasterRequests;
        M.Motel.Cinema=BoothTake;
        M.CinemaSound();
        const bool StartMusic=BoothTake.Now==PosadkaCinema::Phase::Play && !BoothTake.Hit &&
            (!BoothTake.Friend || !(BoothTake.Seen&1));
        assert(M.MasterRequests==Before+int(StartMusic));
        Verify(PosadkaCinema::Dialogue::Render(BoothTake,nullptr,Read),M.CinemaNotice);
    });
    M.StopCinemaSound();
    assert(!M.CinemaNotice.IsValid() && Requests.at("m64_pier")==4);
    for (const auto& Part:PosadkaCinema::Sheet)
        assert(Expected.at(Part.Id)==64 && Requests.at(Part.Id)>0);

    Chapter=65;
    const int BeforeRiver=M.MasterRequests;
    HeirTakes([&](const char*,const PosadkaHeir::Take& RiverTake)
    {
        M.Motel.Heir=RiverTake;
        M.HeirSound();
        Verify(PosadkaHeir::Dialogue::Render(RiverTake,Read),M.HeirNotice);
    });
    M.StopHeirSound();
    assert(!M.HeirNotice.IsValid() && M.MasterRequests==BeforeRiver);
    for (const auto& Part:PosadkaHeir::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==65 && Requests.at(Part.Id)>0);

    Chapter=66;
    const int BeforeGarage=M.MasterRequests;
    ScoreTakes([&](const char*,const PosadkaScore::Take& GarageTake)
    {
        M.Motel.Score=GarageTake;
        M.ScoreSound();
        Verify(PosadkaScore::Dialogue::Render(GarageTake,Read),M.ScoreNotice);
    });
    M.StopScoreSound();
    assert(!M.ScoreNotice.IsValid() && M.MasterRequests==BeforeGarage);
    for (const auto& Part:PosadkaScore::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==66 && Requests.at(Part.Id)>0);

    Chapter=67;
    const int BeforeMeet=M.MasterRequests;
    MeetTakes([&](const char*,const PosadkaMeet::Take& MeetTake)
    {
        M.Motel.Meet=MeetTake;
        M.MeetSound();
        Verify(PosadkaMeet::Dialogue::Render(MeetTake,Read),M.MeetNotice);
    });
    M.StopMeetSound();
    assert(!M.MeetNotice.IsValid() && M.MasterRequests==BeforeMeet);
    for (const auto& Part:PosadkaMeet::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==67 && Requests.at(Part.Id)>0);

    Chapter=68;
    const auto BeforeFeed=Requests;
    LeftTakes([&](const char*,const PosadkaLeft::Take& LeftTake)
    {
        const int Loads=M.MasterRequests;
        M.Motel.Left=LeftTake;
        M.LeftSound();
        assert(M.MasterRequests==Loads+int(PosadkaLeft::Foley::Music(LeftTake)));
        Verify(PosadkaLeft::Dialogue::Render(LeftTake,&M.StoryMaster,Read),M.LeftNotice);
    });
    M.StopLeftSound();
    assert(!M.LeftNotice.IsValid());
    for (const auto& Part:PosadkaLeft::Sheet)
        assert(Expected.at(Part.Id)==68 && Requests.at(Part.Id)>0);
    for (const std::string Key:{"m67_line","m67_cousin","m67_reply","m67_thanks","m67_gate"})
        assert(Expected.at(Key)==67 && Requests.at(Key)-BeforeFeed.at(Key)==
            (Key=="m67_line" || Key=="m67_cousin" ? 3:1));

    Chapter=69;
    const int BeforeAirlift=M.MasterRequests;
    AirliftTakes([&](const char*,const PosadkaAirlift::Take& AirliftTake)
    {
        M.Motel.Airlift=AirliftTake;
        M.AirliftSound();
        Verify(PosadkaAirlift::Dialogue::Render(AirliftTake,Read),M.AirliftNotice);
    });
    M.StopAirliftSound();
    assert(!M.AirliftNotice.IsValid() && M.MasterRequests==BeforeAirlift);
    for (const auto& Part:PosadkaAirlift::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==69 && Requests.at(Part.Id)>0);

    Chapter=70;
    const int BeforeMidnight=M.MasterRequests;
    MidnightTakes([&](const char*,const PosadkaMidnight::Take& MidnightTake)
    {
        M.Motel.Midnight=MidnightTake;
        M.MidnightSound();
        Verify(PosadkaMidnight::Dialogue::Render(MidnightTake,Read),M.MidnightNotice);
    });
    M.StopMidnightSound();
    assert(!M.MidnightNotice.IsValid() && M.MasterRequests==BeforeMidnight);
    for (const auto& Part:PosadkaMidnight::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==70 && Requests.at(Part.Id)>0);

    Chapter=71;
    const int BeforeRelay=M.MasterRequests;
    RelayTakes([&](const char*,const PosadkaRelay::Take& RelayTake)
    {
        M.Motel.Relay=RelayTake;
        M.RelaySound();
        Verify(PosadkaRelay::Dialogue::Render(RelayTake,Read),M.RelayNotice);
    });
    M.StopRelaySound();
    assert(!M.RelayNotice.IsValid() && M.MasterRequests==BeforeRelay);
    for (const auto& Part:PosadkaRelay::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==71 && Requests.at(Part.Id)>0);

    Chapter=72;
    const int BeforeCargo=M.MasterRequests;
    CargoTakes([&](const char*,const PosadkaCargo::Take& CargoTake)
    {
        M.Motel.Cargo=CargoTake;
        M.CargoSound();
        Verify(PosadkaCargo::Dialogue::Render(CargoTake,Read),M.CargoNotice);
    });
    M.StopCargoSound();
    assert(!M.CargoNotice.IsValid() && M.MasterRequests==BeforeCargo);
    for (const auto& Part:PosadkaCargo::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==72 && Requests.at(Part.Id)>0);

    Chapter=73;
    const int BeforeApron=M.MasterRequests;
    ApronTakes([&](const char*,const PosadkaApron::Take& ApronTake)
    {
        const bool Signal=ApronTake.Now==PosadkaApron::Phase::Signal;
        const int Loads=M.MasterRequests;
        M.Motel.Apron=ApronTake;
        M.ApronSound();
        assert(M.MasterRequests==Loads+int(Signal));
        const auto Queued=PosadkaApron::Dialogue::Render(ApronTake,&M.StoryMaster,Read);
        Verify(Queued,M.ApronNotice);
        const auto Bed=PosadkaApron::Dialogue::Render(ApronTake,nullptr,[](auto&,const auto&){return false;});
        if (!ApronTake.Parts()) assert((Queued!=Bed)==(Signal && M.StoryMaster.Ready()));
        if (ApronTake.Now==PosadkaApron::Phase::Cut)
        {
            const bool Tail=ApronTake.RunoutSeconds>0. && M.StoryMaster.Ready();
            assert(!std::equal(Bed.begin(),Bed.begin()+250*96,Queued.begin())==Tail);
            assert(std::equal(Bed.begin()+250*96,Bed.begin()+2400*96,Queued.begin()+250*96));
            if (Tail)
            {
                M.Motel.Apron.RunoutSeconds=0.;
                M.ApronSound();
                assert(M.MasterRequests==Loads);
                Verify(PosadkaApron::Dialogue::Render(M.Motel.Apron,nullptr,Read),M.ApronNotice);
            }
        }
        if (Signal && M.StoryMaster.Ready())
        {
            assert(Queued.size()==2400*96);
            int Peak=0;
            for (auto Sample:Queued) Peak=std::max(Peak,std::abs(int(Sample)));
            assert(Peak<30000);
        }
    });
    M.StopApronSound();
    assert(!M.ApronNotice.IsValid() && M.MasterRequests>BeforeApron);
    for (const auto& Part:PosadkaApron::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==73 && Requests.at(Part.Id)>0);

    Chapter=74;
    const int BeforeBackwater=M.MasterRequests;
    BackwaterTakes([&](const char*,const PosadkaBackwater::Take& Bay)
    {
        M.Motel.Backwater=Bay;
        M.BackwaterSound();
        Verify(PosadkaBackwater::Dialogue::Render(Bay,Read),M.BackwaterNotice);
        assert((M.VoiceTail.End>0.)==Bay.Audible());
    });
    M.StopBackwaterSound();
    assert(!M.BackwaterNotice.IsValid() && M.MasterRequests==BeforeBackwater);
    for (const auto& Part:PosadkaBackwater::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==74 && Requests.at(Part.Id)>0);

    Chapter=75;
    const int BeforePier=M.MasterRequests;
    PierTakes([&](const char*,const PosadkaPier::Take& Dock,const auto&)
    {
        M.Motel.Pier=Dock;
        M.PierSound();
        Verify(PosadkaPier::Dialogue::Render(Dock,Read),M.PierNotice);
        assert((M.VoiceTail.End>0.)==Dock.Audible());
    });
    M.StopPierSound();
    assert(!M.PierNotice.IsValid() && M.MasterRequests==BeforePier);
    for (const auto& Part:PosadkaPier::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==75 && Requests.at(Part.Id)>0);

    Chapter=76;
    const int BeforeSilence=M.MasterRequests;
    SilenceTakes([&](const char*,const PosadkaSilence::Take& Desk,const auto&)
    {
        M.Motel.Silence=Desk;
        M.SilenceSound();
        Verify(PosadkaSilence::Dialogue::Render(Desk,Read),M.SilenceNotice);
        assert((M.VoiceTail.End>0.)==(Desk.Parts()>0));
    });
    M.StopSilenceSound();
    assert(!M.SilenceNotice.IsValid() && M.MasterRequests==BeforeSilence);
    for (const auto& Part:PosadkaSilence::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==76 && Requests.at(Part.Id)>0);

    Chapter=77;
    const int BeforeLot=M.MasterRequests;
    LotTakes([&](const char*,const PosadkaLot::Take& Hall,const auto&)
    {
        M.Motel.Lot=Hall;
        M.LotSound();
        Verify(PosadkaLot::Dialogue::Render(Hall,Read),M.LotNotice);
        assert((M.VoiceTail.End>0.)==(Hall.Parts()>0 && Hall.Now!=PosadkaLot::Phase::Buzz));
    });
    M.LotCompareSound();
    Verify(PosadkaLot::Dialogue::Compare(Read),M.LotNotice);
    assert(!M.VoiceTail.End);
    M.StopLotSound();
    assert(!M.LotNotice.IsValid() && M.MasterRequests==BeforeLot);
    for (const auto& Part:PosadkaLot::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==77 && Requests.at(Part.Id)>0);

    Chapter=78;
    const int BeforeSpool=M.MasterRequests;
    SpoolTakes([&](const char*,const PosadkaSpool::Take& Reel,const auto&)
    {
        M.Motel.Spool=Reel;
        M.SpoolSound();
        Verify(PosadkaSpool::Dialogue::Render(Reel,Read),M.SpoolNotice);
        assert((M.VoiceTail.End>0.)==(Reel.Parts()>0));
    });
    const auto BeforeKnocks=Requests;
    for (int CueIndex:{1,2,3,4})
    {
        M.SpoolKnockSound(CueIndex);
        Verify(PosadkaSpool::Foley::Knock(CueIndex),M.SpoolNotice);
        assert(!M.VoiceTail.End && Requests==BeforeKnocks);
    }
    M.StopSpoolSound();
    assert(!M.SpoolNotice.IsValid() && M.MasterRequests==BeforeSpool);
    for (const auto& Part:PosadkaSpool::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==78 && Requests.at(Part.Id)>0);

    Chapter=79;
    const int BeforeHalt=M.MasterRequests;
    HaltTakes([&](const char*,const PosadkaHalt::Take& Reel,const auto&)
    {
        M.Motel.Halt=Reel;
        M.HaltSound();
        auto ExpectedHalt=PosadkaHalt::Dialogue::Render(Reel,Read);
        const bool Walk=Reel.Pick==1 && Reel.Now==PosadkaHalt::Phase::Source;
        if (Walk)
        {
            auto Next=Reel;
            Next.Cut(PosadkaHalt::Phase::Listen);
            const auto Rest=PosadkaHalt::Foley::Sound(Next);
            ExpectedHalt.insert(ExpectedHalt.end(),Rest.begin(),Rest.end());
        }
        Verify(ExpectedHalt,M.HaltNotice);
        assert((M.VoiceTail.End>0.)==(Reel.Parts()>0 && !Walk));
    });
    M.StopHaltSound();
    assert(!M.HaltNotice.IsValid() && M.MasterRequests==BeforeHalt);
    for (const auto& Part:PosadkaHalt::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==79 && Requests.at(Part.Id)>0);

    Chapter=80;
    const int BeforeReel=M.MasterRequests;
    ReelTakes([&](const char*,const PosadkaReel::Take& Screen,const auto&)
    {
        M.Motel.Reel=Screen;
        M.ReelSound();
        Verify(PosadkaReel::Dialogue::Render(Screen,Read),M.ReelNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopReelSound();
    assert(!M.ReelNotice.IsValid() && M.MasterRequests==BeforeReel);
    for (const auto& Part:PosadkaReel::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==80 && Requests.at(Part.Id)>0);

    Chapter=81;
    const int BeforeLine=M.MasterRequests;
    LineTakes([&](const char*,auto Part,const auto& Book,int Pick,const auto&)
    {
        M.Chapters.Book=Book;
        M.LineSound(Part,Pick);
        Verify(PosadkaLine::Dialogue::Render(Part,Book,Pick,Read),M.LineNotice);
        assert(M.VoiceTail.End==(Part==PosadkaLine::Beat::None ? 0.:Part==PosadkaLine::Beat::Call ? 12.:3.));
    });
    M.StopLineSound();
    assert(!M.LineNotice.IsValid() && M.MasterRequests==BeforeLine);
    for (const auto& Part:PosadkaLine::Sheet)
        assert(Expected.at(Part.Id)==81 && Requests.at(Part.Id)>0);

    Chapter=82;
    const int BeforeGift=M.MasterRequests;
    GiftTakes([&](const char*,const PosadkaGift::Take& Screen,const auto&)
    {
        M.Motel.Gift=Screen;
        M.GiftSound();
        Verify(PosadkaGift::Dialogue::Render(Screen,Read),M.GiftNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopGiftSound();
    assert(!M.GiftNotice.IsValid() && M.MasterRequests==BeforeGift);
    for (const auto& Part:PosadkaGift::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==82 && Requests.at(Part.Id)>0);

    Chapter=83;
    const int BeforeWharf=M.MasterRequests;
    WharfTakes([&](const char*,const PosadkaWharf::Take& Screen,const auto&)
    {
        M.Motel.Wharf=Screen;
        M.WharfSound();
        Verify(PosadkaWharf::Dialogue::Render(Screen,Read),M.WharfNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopWharfSound();
    assert(!M.WharfNotice.IsValid() && M.MasterRequests==BeforeWharf);
    for (const auto& Part:PosadkaWharf::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==83 && Requests.at(Part.Id)>0);

    Chapter=84;
    const int BeforePrice=M.MasterRequests;
    PriceTakes([&](const char*,const PosadkaPrice::Take& Screen,const auto&)
    {
        M.Motel.Price=Screen;
        M.PriceSound();
        Verify(PosadkaPrice::Dialogue::Render(Screen,Read),M.PriceNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopPriceSound();
    assert(!M.PriceNotice.IsValid() && M.MasterRequests==BeforePrice);
    for (const auto& Part:PosadkaPrice::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==84 && Requests.at(Part.Id)>0);

    Chapter=85;
    const int BeforeGrace=M.MasterRequests;
    UAudioComponent Deck;
    GraceTakes([&](const char*,const PosadkaGrace::Take& Screen,const auto&)
    {
        M.Motel.Grace=Screen;
        const bool Listen=Screen.Now==PosadkaGrace::Phase::Listen;
        if (Listen) UGameplayStatics::Following=&Deck;
        M.GraceSound();
        if (Listen)
        {
            assert(!UGameplayStatics::Following && Deck.Wave->Queued==PosadkaGrace::Foley::Reels(Screen.Pick));
            UGameplayStatics::Output=&Device;
        }
        Verify(PosadkaGrace::Dialogue::Render(Screen,Read),M.GraceNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopGraceSound();
    assert(!M.GraceNotice.IsValid() && !M.GraceEcho.IsValid() && M.MasterRequests==BeforeGrace);
    for (const auto& Part:PosadkaGrace::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==85 && Requests.at(Part.Id)>0);

    Chapter=86;
    const int BeforeRoof=M.MasterRequests;
    UAudioComponent Hatch;
    RoofTakes([&](const char*,const PosadkaRoof::Take& Screen,const auto&)
    {
        M.Motel.Roof=Screen;
        const bool Listen=Screen.Now==PosadkaRoof::Phase::Listen;
        if (Listen) UGameplayStatics::Following=&Hatch;
        M.RoofSound();
        if (Listen)
        {
            assert(!UGameplayStatics::Following && Hatch.Wave->Queued==PosadkaRoof::Foley::Latch());
            UGameplayStatics::Output=&Device;
        }
        Verify(PosadkaRoof::Dialogue::Render(Screen,Read),M.RoofNotice);
        assert((M.VoiceTail.End>0.)==(Screen.Parts()>0));
    });
    M.StopRoofSound();
    assert(!M.RoofNotice.IsValid() && !M.RoofEcho.IsValid() && M.MasterRequests==BeforeRoof);
    for (const auto& Part:PosadkaRoof::Sheet)
        if (!Part.Silent) assert(Expected.at(Part.Id)==86 && Requests.at(Part.Id)>0);

    Chapter=87;
    const int BeforeRocco=M.MasterRequests;
    RoccoTakes([&](const char*,const PosadkaRocco::Take& Screen,const auto&)
    {
        M.Motel.Rocco=Screen;
        M.RoccoSound();
        Verify(PosadkaRocco::Dialogue::Render(Screen,Read),M.RoccoNotice);
        assert(M.VoiceTail.End==Screen.Parts()*PosadkaRocco::Seconds);
        assert(!M.RoccoEcho.IsValid());
    });
    M.StopRoccoSound();
    assert(!M.RoccoNotice.IsValid() && !M.RoccoEcho.IsValid() && M.MasterRequests==BeforeRocco);
    for (const auto& Part:PosadkaRocco::Sheet)
        assert(Expected.at(Part.Id)==87 && Requests.at(Part.Id)>0);
    assert(Requests.at("m87_demo")==6 && Requests.at("m87_follow")==15);

    Chapter=88;
    const int BeforeRotor=M.MasterRequests;
    RotorTakes([&](const char*,const PosadkaRotor::Take& Screen,const auto&)
    {
        M.Motel.Rotor=Screen;
        M.RotorSound();
        Verify(PosadkaRotor::Dialogue::Render(Screen,Read),M.RotorNotice);
        assert(M.VoiceTail.End==Screen.Parts()*PosadkaRotor::Seconds);
        assert(!M.RotorEcho.IsValid());
    });
    M.StopRotorSound();
    assert(!M.RotorNotice.IsValid() && !M.RotorEcho.IsValid() && M.MasterRequests==BeforeRotor);
    for (const auto& Part:PosadkaRotor::Sheet)
        assert(Expected.at(Part.Id)==88 && Requests.at(Part.Id)>0);
    assert(Requests.at("m88_song")==1 && Requests.at("m88_lead")==1 && Requests.at("m88_whistle")==1);
    assert(Requests.at("m88_align")==3 && Requests.at("m88_late")==3);
    assert(Requests.at("m88_start")==6 && Requests.at("m88_solo")==6);

    Chapter=89;
    const int BeforeLanding=M.MasterRequests;
    LandingTakes([&](const char*,const PosadkaLanding::Take& Screen,const auto&)
    {
        M.Motel.Landing=Screen;
        M.LandingSound();
        Verify(PosadkaLanding::Dialogue::Render(Screen,Read),M.LandingNotice);
        assert(M.VoiceTail.End==Screen.Parts()*PosadkaLanding::Seconds);
    });
    M.StopLandingSound();
    assert(!M.LandingNotice.IsValid() && M.MasterRequests==BeforeLanding);
    for (const auto& Part:PosadkaLanding::Sheet)
        assert(Expected.at(Part.Id)==89 && Requests.at(Part.Id)>0);
    assert(Requests.at("m89_stop")==12 && Requests.at("m89_one")==1 && Requests.at("m89_pier")==1);
    assert(Requests.at("m89_ring")==23 && Requests.at("m89_catch")==12 && Requests.at("m89_home")==11);
    assert(Requests.at("m89_voice")==4 && Requests.at("m89_swim")==4 && Requests.at("m89_help")==1);

    Chapter=90;
    const int BeforePardon=M.MasterRequests;
    PardonTakes([&](const char*,const PosadkaPardon::Take& Screen,const auto&)
    {
        M.Motel.Pardon=Screen;
        M.PardonSound();
        Verify(PosadkaPardon::Dialogue::Render(Screen,Read),M.PardonNotice);
        assert(M.VoiceTail.End==Screen.Parts()*PosadkaPardon::Seconds);
    });
    M.StopPardonSound();
    assert(!M.PardonNotice.IsValid() && M.MasterRequests==BeforePardon);
    for (const auto& Part:PosadkaPardon::Sheet)
        assert(Expected.at(Part.Id)==90 && Requests.at(Part.Id)>0);
    assert(Requests.at("m90_watch")==2 && Requests.at("m90_clock")==8 && Requests.at("m90_bells")==8);
    assert(Requests.at("m90_voicemail")==16 && Requests.at("m90_copy")==8 && Requests.at("m90_disc")==32);

    Chapter=91;
    const int BeforeDesk=M.MasterRequests;
    DeskTakes([&](const char*,const PosadkaDesk::Take& Screen,const auto&)
    {
        if (Screen.Now==PosadkaDesk::Phase::Copy) return; // Уже учтены в №90.
        M.Motel.Desk=Screen;
        M.DeskSound();
        Verify(PosadkaDesk::Dialogue::Render(Screen,Read),M.DeskNotice);
        assert(M.VoiceTail.End==Screen.Parts()*PosadkaDesk::Seconds);
    });
    M.StopDeskSound();
    assert(!M.DeskNotice.IsValid() && M.MasterRequests==BeforeDesk);
    for (const auto& Part:PosadkaDesk::Sheet)
        assert(Expected.at(Part.Id)==91 && Requests.at(Part.Id)>0);
    assert(Requests.at("m91_place")==12 && Requests.at("m91_two")==12 && Requests.at("m91_anton")==12);
    assert(Requests.at("m91_stamp")==4 && Requests.at("m91_move")==40 && Requests.at("m91_page")==2);

    Chapter=92;
    {
        namespace X=PosadkaTerms;
        using TalkScene=X::Scene;
        const int Before=M.MasterRequests;
        auto& Q=M.Motel.Terms;
        const auto Load=[](Pcm& Bed,const X::Line& Line,int Offset)
        {
            const Convoy::Line Slot{{},Line.Key,X::Dialogue::Name(Line.Actor),Line.Text,
                Offset,Line.Limit,Line.Actor==1 ? 69:57,Line.Actor==2 ? 70:61};
            return Reference(Bed,Slot);
        };
        for (int Variant=0;Variant<6;++Variant)
        {
            Q={};Q.Cut(TalkScene::Walk);
            Q.FirstUtug=Variant==0;Q.Start.Game.Caught=Variant==1;
            Q.Answered=Variant==1;Q.Start.Game.Starlet=Variant==3;
            Q.Protocol=Variant==0;Q.Roma=Variant==1;Q.Ticket=Variant==2;
            while (Q.Now!=TalkScene::End)
            {
                const auto Last=Q.Now;
                const int Beat=Q.BeatIndex;
                M.TermsSound();
                const auto Ref=X::Dialogue::Render(Q,Load);
                Verify(Ref,M.ClashRoad);
                assert(M.VoiceTail.End==double(Ref.size())/96000.);
                while (Last==Q.Now && Beat==Q.BeatIndex)
                {
                    const int Choice=!Q.Asked && Variant!=4 ? 3:1+(Variant==2 || Variant==5);
                    Q.Advance(1./60.,Choice,true);
                    assert(Q.Clock<50.);
                }
            }
        }
        M.StopBendSound();
        assert(!M.ClashRoad.IsValid() && M.MasterRequests==Before);
        for (int I=1;I<X::CountWords;++I)
            assert(Expected.at(X::Lines[I].Key)==92 && Requests.at(X::Lines[I].Key)>0);
    }

    Chapter=93;
    {
        namespace X=PosadkaSummit;
        using TalkScene=X::Phase;
        auto& Q=M.Motel.Summit;
        const auto Load=[](Pcm& Bed,const X::Line& Line,int Offset)
        {
            return Reference(Bed,X::Dialogue::Slot{Line,Offset});
        };
        for (int Variant=0;Variant<4;++Variant)
        {
            Q={};Q.DealMade=Variant==1;Q.Known=Variant==1;Q.CodeUsed=Q.Known;
            Q.Protocol=Variant==1;Q.Answered=Variant==2;
            Q.Phone=Variant==1 || Variant==2;Q.Distract=Variant!=0;
            for (auto SceneId:{TalkScene::Approach,TalkScene::Hold,TalkScene::Land,TalkScene::Abort,
                               TalkScene::Cross,TalkScene::Relay,TalkScene::Listen,TalkScene::Unlock,TalkScene::Office,
                               TalkScene::Choice,TalkScene::Chime,TalkScene::Grab,TalkScene::Leave})
            {
                Q.Cut(SceneId);
                M.SummitSound();
                Verify(X::Dialogue::Render(Q,Load),M.SummitTrack);
                assert(M.VoiceTail.End==(Q.Loop() ? 0.:Q.Duration()));
            }
        }
        for (bool DealMade:{false,true}) for (bool Split:{false,true})
        {
            Q={};Q.DealMade=DealMade;Q.Split=Split;
            Q.Bond=Split ? PosadkaChapters::Trust::Split:PosadkaChapters::Trust::Partners;
            for (auto StageId:{TalkScene::Arrival,TalkScene::Select,TalkScene::Confirm,TalkScene::Answer})
            for (int I=1;I<=(StageId==TalkScene::Answer ? int(Q.Options().size()):1);++I)
            {
                Q.Pick=I;Q.Cut(StageId);
                M.SummitSound();
                Verify(X::Dialogue::Render(Q,Load),M.SummitTrack);
                assert(M.VoiceTail.End==(Q.Loop() ? 0.:Q.Duration()));
            }
        }
        for (int I=1;I<=3;++I)
        {
            Q={};Q.DealMade=true;Q.Pick=I;Q.Cut(TalkScene::Stairs);
            M.SummitSound();
            Verify(PosadkaStairs::Foley::Sound(23+I),M.SummitTrack);
            assert(M.VoiceTail.End==9.);
        }
        for (int I=45;I<=48;++I)
        {
            Q={};Q.DealMade=true;Q.Pick=2;Q.Cut(I==45 ? TalkScene::Order:TalkScene::Departure);
            Q.ShareRun=I>=47;Q.Known=I==48;
            M.SummitSound();
            Verify(PosadkaStay::Foley::Sound(I),M.SummitTrack);
            assert(M.VoiceTail.End==(I==45 ? 3.:6.));
        }
        for (int I=41;I<=44;++I)
        {
            Q={};Q.DealMade=true;Q.Pick=1;Q.Cut(TalkScene::Bog);
            Q.Feed=I>=42;Q.Known=I>=43;Q.Protocol=I==44;
            M.SummitSound();
            Verify(PosadkaBog::Foley::Sound(I),M.SummitTrack);
            assert(M.VoiceTail.End==6.);
        }
        for (int I=4;I<=7;++I)
        {
            Q={};Q.WaveEnding=I;Q.Pick=I==4 ? 1:2;
            Q.Cut(X::Phase::Wave);
            M.SummitSound();
            Verify(PosadkaWave::Foley::Sound(23+I),M.SummitTrack);
        }
        for (bool Deal:{false,true}) for (int I=1;I<=3;++I)
        {
            Q={};Q.Split=true;Q.DealMade=Deal;Q.Pick=I;
            Q.Cut(X::Phase::Apart);
            M.SummitSound();
            Verify(PosadkaApart::Foley::Sound((Deal ? 30:33)+I),M.SummitTrack);
            assert(M.VoiceTail.End==9.);
        }
        M.StopSummitSound();assert(!M.SummitTrack.IsValid());
        for (int I=1;I<X::Last;++I)
            assert(Expected.at(X::Lines[I].Key)==93 && Requests.at(X::Lines[I].Key)>0);
    }
    std::cout<<"chapter,key,bytes,requests,reads,mixed_slots,status\n";
    for (int I=47;I<=93;++I)
    {
        int Count=0;
        const auto Folder=Voices/std::to_string(I);
        if (fs::is_directory(Folder)) for (const auto& F:fs::directory_iterator(Folder))
            if (F.path().extension()==".pcm") assert(Expected.at(F.path().stem().string())==I);
        for (const auto& [Key,Part]:Expected)
        {
            if (I!=Part) continue;
            ++Count;
            const auto Path=Folder/(Key+".pcm");
            const bool Present=fs::is_regular_file(Path);
            assert(Requests[Key]>0 || (I==47 && !Key.starts_with("m47_")));
            assert(Reads[Key]==Played[Key] && Played[Key]==(Present ? Requests[Key]:0));
            std::cout<<I<<','<<Key<<','<<(Present ? fs::file_size(Path):0)<<','<<Requests[Key]<<','
                     <<Reads[Key]<<','<<Played[Key]<<','<<(!Present ? "missing":Played[Key] ? "mixed":"standby")<<'\n';
        }
        constexpr int Counts[]={17,29,24,33,25,25,13,28,16,18,22,14,28,33,9,35,32,25,20,28,int(std::size(PosadkaMeet::Sheet)),int(std::size(PosadkaLeft::Sheet)),int(std::size(PosadkaAirlift::Sheet)),int(std::size(PosadkaMidnight::Sheet)),int(std::size(PosadkaRelay::Sheet)),int(std::size(PosadkaCargo::Sheet)),int(std::size(PosadkaApron::Sheet)),int(std::size(PosadkaBackwater::Sheet)),int(std::size(PosadkaPier::Sheet)),int(std::size(PosadkaSilence::Sheet)),int(std::size(PosadkaLot::Sheet)),int(std::size(PosadkaSpool::Sheet)),int(std::size(PosadkaHalt::Sheet)),int(std::size(PosadkaReel::Sheet)),int(std::size(PosadkaLine::Sheet)),int(std::size(PosadkaGift::Sheet)),int(std::size(PosadkaWharf::Sheet)),int(std::size(PosadkaPrice::Sheet)),int(std::size(PosadkaGrace::Sheet)),int(std::size(PosadkaRoof::Sheet)),int(std::size(PosadkaRocco::Sheet)),int(std::size(PosadkaRotor::Sheet)),int(std::size(PosadkaLanding::Sheet)),int(std::size(PosadkaPardon::Sheet)),int(std::size(PosadkaDesk::Sheet)),PosadkaTerms::CountWords-1,PosadkaSummit::Last-1};
        assert(Count==Counts[I-47]);
    }
}
CPP
} > "$out/ChapterTakes.cpp"
"${CXX:-c++}" -pipe -std=c++20 -O1 -UNDEBUG -Wall -Wextra -Werror -Wshadow -pedantic -I"$src" -ITests \
    "$out/ChapterTakes.cpp" "$src/PosadkaMaster.cpp" -o "$out/ChapterTakes"
if [[ -n ${3:-} ]]; then
    args=("$voices" "$out/chapter-slots.tsv")
    if [[ -n ${4:-} ]]; then args+=("$4" "$out/chapter-mix.csv"); fi
    "$out/ChapterTakes" "${args[@]}" | tee "$out/chapter-takes.csv"
    python3 -B Tests/ChapterSync.py "$out" "$3"
else
    "$out/ChapterTakes" "$voices" | tee "$out/chapter-takes.csv"
fi
