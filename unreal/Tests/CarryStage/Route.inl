// Minimal engine surfaces used by TickStory through the shop checkpoint.
// Same campaign, Kros actor, stream loader, IK, retry and view restoration as in game.
#include "PosadkaKrosCue.h"
#include "PosadkaFirstTake.h"
#include "PosadkaEncore.h"
#include "PosadkaConfrontation.h"
#include "PosadkaProjector.h"
#include "PosadkaWaybill.h"
#include "PosadkaSideJob.h"
#include "PosadkaWalkTalk.h"
#include "PosadkaDelivery.h"
#include "PosadkaStationReaction.h"
#include <utility>

namespace EKeys { enum Key { None,PageDown,R,F6,BackSpace,E,Enter,SpaceBar,One,Two,Three,Four,Tab,F,Q,Left,Right }; }
using FKey=EKeys::Key;
namespace PosadkaLineup { constexpr int Torp=1; }
template<class T> bool IsValid(T* ptr){return ptr!=nullptr;}
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
struct Keys: APlayerController
{
    FKey pressed=EKeys::None,chord=EKeys::None,arrow=EKeys::None;
    bool held=false;
    bool WasInputKeyJustPressed(FKey key)const{return key==pressed || key==chord;}
    bool IsInputKeyDown(FKey key)const{return key==arrow || ((key==EKeys::E || key==EKeys::SpaceBar)&&held);}
};
struct Stationary: APosadkaCar
{
    struct { double Steer=.31; } Drive;
    struct DriverPose
    {
        int Closed=0;
        void Drive(float Dt,float Steer) { assert(Dt==0 && Steer==.5f); ++Closed; }
    } DriverFace,*Pilot=&DriverFace;
    double speed=0.;
    struct Speed{double cms;double Size()const{return cms;}};
    struct Tyres{bool Overturned=false;};
    Speed GetVelocity()const{return {speed};}
    Tyres TyreState()const{return {};}
    bool Follows() const {return false;}
    double GetDistanceTo(Stationary*) const {return 0.;}
    bool HandOver(Stationary*,Keys*){return false;}
};
struct APosadkaMode
{
    PosadkaStory::Campaign Story;
    PosadkaStory::FirstTake Debut;
    PosadkaStory::Encore Remix;
    PosadkaStory::Projector Reel;
    PosadkaStory::Waybill Order;
    bool hasBills=false;
    int billRequests=0,billReleases=0,receiptLoads=0;
    bool LoadReceipt(){++receiptLoads;return hasBills;}
    bool LoadWaybills(){++billRequests;return hasBills;}
    void ReleaseWaybills(){++billReleases;}
    PosadkaStory::SideJob Errand;
    double club=1000.,garage=1000.,parts=1000.,square=1000.;
    float frameTime=.1f;
    bool support=true,driverReady=true,hasFilm=true;
    int requests=0,releases=0,passes=0;
    bool LoadProjector(){++requests;return hasFilm;}
    void ReleaseProjector(){++releases;}
    PosadkaStory::Confrontation Dispute;
    PosadkaStory::KrosCue Memory;
    PosadkaStory::HandoffTalk Talk;
    PosadkaFace::StationReaction AfterPhoto;
    PosadkaStory::WalkTalk StreetTalk;
    Stationary vehicle;
    Keys controller;
    Stationary *Car=&vehicle,*Walker=nullptr,*Companion=nullptr;
    Keys* Driver=&controller;
    int Variant=PosadkaLineup::Torp,saves=0;
    struct {int Stars=0;} Pursuit;
    bool bKrosPending=false,bStoryDriving=false,bStoryRehearsal=false;
    bool bMissingCast=false,bKrosObstructed=false;
    double shop=0.,station=1000.;
    bool CanRecallWedding()const;
    std::array<uint8_t,8> checkpoint{};
    FString StoryWarning;
    std::unique_ptr<APosadkaKros> stage;
    APosadkaKros* Kros=nullptr;
    APosadkaMode* GetWorld(){return this;}
    template<class T>T* SpawnActor(){stage=std::make_unique<T>();return stage.get();}
    bool CanPassKey()const
    {
        return support && !Walker && Driver->GetPawn()==Car && Driver->GetViewTarget()==Car &&
            !Pursuit.Stars && Car->speed*.036<1.;
    }
    bool PassKey()
    {
        ++passes;
        return Story.Transfer(Car->speed*.036,true,CanPassKey(),[this]{return driverReady;});
    }
    void RecordLead(){if(!bStoryRehearsal)assert(SaveStory());}
    void StoryLight(bool){}
    AActor* StoryCamera=nullptr;
    bool LostRescueView() const{return false;}
    void StopRescue(){}
    void StopFinaleAudio(){}
    // The cutscene host is simulated here. Timing, key edges and the
    // transition into the first driving scene come straight from TickStory.
    AActor recorder;
    int starts=0,stops=0;
    bool missingSet=false,lostSet=false,paused=false,recorded=false;
    bool StartFirstTake()
    {
        assert(Debut.Open() && Debut.Time==0. && Story.Mode==PosadkaStory::Phase::Scene);
        ++starts;
        if (missingSet) return false;
        Driver->SetViewTarget(&recorder);
        Car->SetActorTickEnabled(false);
        paused=true;
        return true;
    }
    bool UpdateFirstTake()
    {
        return !lostSet && Driver->GetViewTarget()==&recorder;
    }
    void StopFirstTake()
    {
        ++stops;
        recorded=Debut.Good();
        if (Driver->GetViewTarget()==&recorder) Driver->SetViewTarget(Car);
        if (paused) Car->SetActorTickEnabled(true);
        paused=false;
        Debut.Close();
    }
    int encores=0,encoreStops=0;
    bool StartEncore()
    {
        // EndStoryShot has returned the original view and unpaused the car.
        assert(!bStoryDriving && Car->tick && Driver->GetViewTarget()==Car);
        assert(!Errand.Open() && !Debut.Open() && Remix.Open() && Remix.Time==0.);
        assert(Story.Mix!=PosadkaStory::Job::Missed && saves>0 && checkpoint==Story.Encode());
        assert(Remix.Mix==Story.Mix && Remix.Down==Driver->IsInputKeyDown(EKeys::E));
        ++encores;
        if (missingSet) return false;
        Driver->SetViewTarget(&recorder);
        Car->SetActorTickEnabled(false);
        paused=true;
        return true;
    }
    bool UpdateEncore()
    {
        assert(Remix.Open() && paused && !Car->tick);
        return !lostSet && Driver->GetViewTarget()==&recorder;
    }
    void StopEncore()
    {
        ++encoreStops;
        if (Driver->GetViewTarget()==&recorder) Driver->SetViewTarget(Car);
        if (paused) Car->SetActorTickEnabled(true);
        paused=false;
        Remix.Close();
    }
    bool SaveStory(){++saves;checkpoint=Story.Encode();return true;}
    double StoryDistance(PosadkaStory::Stop s)const
    {
        using PosadkaStory::Stop;
        switch (s)
        {
        case Stop::Projector: return club;
        case Stop::Shop: return shop;
        case Stop::Station: return station;
        case Stop::Garage: return garage;
        case Stop::Parts: return parts;
        case Stop::Square: return square;
        default: return 1000.;
        }
    }
    int prints=0;
    int* StationPhoto=nullptr;
    PosadkaStory::NumberView view=PosadkaStory::NumberView::Hidden;
    PosadkaStory::NumberView StationPlate() const {return view;}
    void TakeStationPhoto(PosadkaStory::NumberView plate)
    {
        assert(plate==view && plate!=PosadkaStory::NumberView::Hidden);
        ++prints;
        StationPhoto=&prints;
    }
    bool TickStory(float dt);
    bool InMemory()const;
    bool StartKros();
    void EndStoryShot();
    bool tick(FKey key=EKeys::None)
    {
        Driver->pressed=key;
        return TickStory(frameTime);
    }
};
// Exercise the actual TickStory input ordering around the projector. Images,
// wheel support, the driver asset swap and the eight-byte store are substitutes.
static void testProjector()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    using Step=Projector::Phase;
    enum Path { Missing,SkipFirst,SkipSecond,Solve,Correct,AfterSolve,Page,Police,Wanted,Camera };
    int cases=0;
    fail=Fault::None;
    for (int hz:{30,60,120})
    for (auto path:{Missing,SkipFirst,SkipSecond,Solve,Correct,AfterSolve,Page,Police,Wanted,Camera})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        pc.pawn=pc.target=g.Car;
        g.frameTime=1.f/hz;
        c.Place=Stop::Projector;
        c.Film=true;
        g.club=35.01;
        assert(!g.tick(Enter));
        g.club=35.;
        g.vehicle.speed=28.; // cm/s
        assert(!g.tick(Enter));
        g.vehicle.speed=0.;
        g.support=false;
        assert(!g.tick(Enter));
        g.support=true;
        c.Lead=Hero::Utyug;
        assert(!g.tick(Enter));
        c.Lead=Hero::Tsarev;
        g.Walker=&g.vehicle;
        assert(!g.tick(Enter));
        g.Walker=nullptr;
        assert(!g.requests && !g.saves && c.Mode==Phase::Travel && g.Car->tick);
        g.hasFilm=path!=Missing;
        assert(g.tick(Enter) && g.requests==1);
        if (path!=Missing)
        {
            assert(g.Car->Pilot->Closed>0 && g.Reel.Step==Step::First && g.bStoryDriving && !g.Car->tick);
            assert(c.Mode==Phase::Travel && pc.target==g.Car);
            assert(g.tick(Right) && g.tick(R) && g.Reel.Index==0);
            if (path==SkipFirst) assert(g.tick(BackSpace) && !g.saves);
            else
            {
                assert(g.tick(Right));
                if (path!=Correct) assert(g.tick(Right));
                assert(g.tick(E) && g.Reel.Step==Step::Pass);
                pc.chord=F;
                assert(g.tick(Tab) && !g.saves && !g.passes);
                pc.chord=None;
                g.driverReady=false;
                assert(g.tick(Tab) && !g.saves && g.passes==1 && c.Lead==Hero::Tsarev);
                g.driverReady=true;
                assert(g.tick(Tab) && g.saves==1 && g.passes==2 && !g.Talk.Words());
                assert(g.Reel.Step==Step::Second && c.Lead==Hero::Utyug && !g.Car->tick);
                Campaign loaded;
                assert(loaded.Decode(g.checkpoint.data(),g.checkpoint.size()));
                assert(loaded.Lead==Hero::Utyug && !loaded.CanStart() && loaded.Place==Stop::Projector);
                if (path>=Page)
                {
                    AActor other;
                    if (path==Camera) pc.target=&other;
                    if (path==Wanted) g.Pursuit.Stars=1;
                    assert(!g.tick(path==Page ? PageDown:path==Police ? F6:None));
                    assert(!g.bStoryDriving && g.Car->tick && !g.Reel.Open() && g.releases==1);
                    assert(g.saves==1 && c.Encode()==g.checkpoint && c.Mode==Phase::Travel);
                    assert(pc.target==(path==Camera ? &other:g.Car));
                    continue;
                }
                if (path==SkipSecond) assert(g.tick(BackSpace));
                else
                {
                    if (path==Correct)
                    {
                        assert(g.tick(E) && g.Reel.Mistakes==1 && g.tick(Tab));
                        assert(g.saves==2 && c.Lead==Hero::Tsarev && g.Reel.Index==1);
                        assert(g.tick(Right) && g.tick(E) && g.tick(Tab) && g.saves==3);
                    }
                    assert(g.tick(Left) && g.tick(R) && g.Reel.Index==4 && g.Reel.Pinned==2);
                    assert(g.tick(Right) && g.tick(Right) && g.tick(E) && g.Reel.Step==Step::Align);
                    pc.arrow=Left;
                    for (int n=0;n<hz;++n) assert(g.tick());
                    pc.arrow=None;
                    assert(g.Reel.Aligned());
                    pc.held=true;
                    for (int n=0;n<hz/2;++n) assert(g.tick(n ? None:E));
                    assert(g.Reel.Step==Step::Found && g.tick());
                    pc.held=false;
                    assert(g.tick() && g.tick(E) && g.Reel.Solved);
                }
            }
            assert(g.releases==1 && !g.Reel.Open());
        }
        assert(c.Mode==Phase::Scene && c.Time==0. && c.Place==Stop::Projector);
        const int keys=path==Correct ? 3 : path==Missing || path==SkipFirst ? 0:1;
        assert(g.saves==keys && c.Lead==(keys ? Hero::Utyug:Hero::Tsarev));
        assert(g.Reel.Solved==(path==Solve || path==Correct || path==AfterSolve) && c.Compared==g.Reel.Solved);
        const auto scene=Dialogue(c,g.Reel.Solved);
        assert(scene[2].Camera==Shot::Driver && std::string(scene[2].Speaker)==Name(c.Lead));
        assert((std::string(scene[0].Words).find("5872")!=std::string::npos)==g.Reel.Solved);
        if (path==AfterSolve)
        {
            assert(!g.tick(R) && !c.Compared && c.Mode==Phase::Travel && g.Car->tick);
            assert(g.saves==1 && c.Encode()==g.checkpoint);
            assert(g.tick(Tab) && g.saves==2 && c.Lead==Hero::Tsarev);
            assert(g.tick(Enter) && g.Reel.Open() && !g.Reel.Solved && !c.Compared);
            assert(g.tick(BackSpace) && g.tick(BackSpace) && !c.Compared && g.Car->tick);
            continue;
        }
        if (path==Solve) for (int n=0;n<12*hz;++n) assert(g.tick());
        else assert(g.tick(BackSpace));
        assert(g.Car->tick && !g.bStoryDriving && c.Place==Stop::Shop && c.Mode==Phase::Travel);
        assert(g.saves==keys+1 && g.checkpoint==c.Encode() && !g.tick() && g.saves==keys+1);
        Campaign saved;
        assert(saved.Decode(g.checkpoint.data(),g.checkpoint.size()));
        assert(saved.Compared==(path==Solve || path==Correct) && saved.Lead==c.Lead);
    }
    std::cerr<<"Projector adapter cases="<<cases<<" rates=30/60/120 duplicate saves=0\n";
}

// While either offer is open E and Tab belong to the stopped vehicle.
// Confirmations, retries, camera changes and the next save use TickStory.
static void testErrands()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    enum Path { Keep,Release,Leave,Reset,Pursued,TakeView };
    int cases=0;
    for (int hz:{30,60,120})
    for (bool mix:{false,true})
    for (auto path:{Keep,Release,Leave,Reset,Pursued,TakeView})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        pc.target=pc.pawn=g.Car;
        g.frameTime=1.f/hz;
        c.Place=mix ? Stop::Shop:Stop::Station;
        c.Film=c.Compared=true;
        c.Lead=mix ? Hero::Utyug:Hero::Tsarev;
        double& distance=mix ? g.garage:g.parts;
        distance=35.;
        assert(!g.tick(E) && !g.Errand.Open());
        c.Lead=c.Partner();
        const auto before=c.Encode();
        distance=35.01;
        assert(!g.tick(E) && !g.Errand.Open());
        distance=35.;
        g.support=false;
        assert(!g.tick(E) && !g.Errand.Open());
        g.support=true;
        assert(g.tick(E) && g.Errand.Open() && g.Errand.IsMix()==mix);
        assert(g.Car->Pilot->Closed>0 && !g.Car->tick && g.bStoryDriving && g.tick(Tab) && !g.passes);
        assert(g.tick(Enter) && g.tick(path==Release ? Two:One));
        assert(g.Errand.Open() && !g.saves && c.Encode()==before);
        if (path>=Leave)
        {
            AActor other;
            if (path==TakeView) pc.target=&other;
            if (path==Pursued) g.Pursuit.Stars=2;
            assert(g.tick(path==Leave ? BackSpace:path==Reset ? R:None)==(path==Leave));
            assert(g.Car->tick && !g.bStoryDriving && !g.Errand.Open() && !g.saves);
            assert(pc.target==(path==TakeView ? &other:g.Car));
            assert(c.Encode()==before && !g.Remix.Open() && !g.encores);
            continue;
        }
        if (!mix && path==Keep)
        {
            for (int i=0;i<5*hz/2;++i) assert(g.Errand.Waiting() && g.tick());
            assert(!g.Errand.Waiting() && g.Errand.Progress==0.);
        }
        pc.held=true;
        const int frames=mix ? 3*hz/2:hz;
        for (int i=0;i<frames;++i) assert(!g.saves && g.tick(i ? None:E));
        assert(g.Remix.Open()==mix && g.encores==int(mix));
        if (mix) assert(g.tick(BackSpace) && g.encoreStops==1);
        assert(!g.Errand.Open() && g.Car->tick && !g.bStoryDriving);
        pc.held=false;
        assert(g.saves==1 && g.checkpoint==c.Encode() && !g.tick(E) && g.saves==1);
        Campaign saved;
        assert(saved.Decode(g.checkpoint.data(),g.checkpoint.size()));
        assert((mix ? saved.Mix:saved.Keys)==(path==Keep ? Job::Kept:Job::Broken));
        assert(saved.Compared && saved.Lead==c.Lead && saved.Place==c.Place);
    }
    std::cerr<<"Errand adapter cases="<<cases<<" rates=30/60/120 duplicate saves=0\n";
}

// No direct mutations of Campaign. Move between mocked addresses, feed the
// real story inputs and check a complete secret route, including its replay.
static void testSecretRoute()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    for (int hz:{30,60,120})
    {
        world={}; loads=0; fail=Fault::None;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        pc.target=pc.pawn=g.Car;
        g.frameTime=1.f/hz;
        g.shop=1000.;
        const auto hold=[&](int frames)
        {
            pc.held=true;
            for (int i=0;i<frames;++i) assert(g.tick(i ? None:E));
            pc.held=false;
            if (g.Remix.Open()) assert(g.tick(BackSpace) && !g.Remix.Open());
            const bool reviewing=g.Reel.Open();
            assert(g.tick()==reviewing && !g.Errand.Open());
        };
        assert(g.tick(Enter) && g.Debut.Open());
        for (int i=0;i<12*hz;++i) assert(g.tick(i==3*hz ? E:None));
        assert(g.recorded && !g.Debut.Open() && !g.saves && c.Time==0.);
        assert(g.tick(BackSpace) && g.tick(One));
        assert(c.Place==Stop::Projector && g.saves==1);
        g.club=10.;
        assert(g.tick(Enter) && g.tick(Right) && g.tick(Right) && g.tick(E));
        assert(g.tick(Tab) && g.tick(Right) && g.tick(Right) && g.tick(E));
        pc.arrow=Left;
        for (int i=0;i<hz;++i) assert(g.tick());
        pc.arrow=None;
        hold(hz/2);
        assert(g.tick(E) && g.tick(BackSpace) && c.Compared && c.Place==Stop::Shop);
        assert(g.saves==3 && c.Lead==Hero::Utyug);
        g.garage=10.;
        assert(g.tick(Tab) && g.tick(E) && g.tick(One));
        hold(3*hz/2);
        assert(c.Mix==Job::Kept && g.saves==5 && g.encores==1 && g.encoreStops==1);
        g.garage=1000.;
        g.shop=10.;
        assert(g.tick(Enter) && g.tick(BackSpace) && g.tick(One));
        assert(c.Together && g.InMemory() && g.tick(BackSpace) && !g.InMemory());
        g.shop=1000.;
        g.parts=10.;
        assert(g.tick(Tab) && g.tick(E) && g.tick(One));
        for (int i=0;i<5*hz/2;++i) assert(g.tick());
        hold(hz);
        assert(c.Keys==Job::Kept && g.saves==8 && c.Lead==Hero::Utyug);
        g.station=40.;
        g.view=NumberView::Front;
        g.vehicle.speed=500.;
        assert(!g.tick() && c.Mode==Phase::Brake);
        for (int i=0;i<3*hz/5;++i) assert(!g.tick());
        assert(c.Brake.Open());
        pc.held=true;
        g.vehicle.speed=0.;
        for (int i=0;i<hz && !c.Caught;++i) assert(!g.tick());
        pc.held=false;
        assert(c.Clue() && g.prints==1 && g.saves==9);
        g.garage=10.;
        assert(g.tick(Enter) && c.Place==Stop::Garage && g.tick(BackSpace));
        assert(c.Negative && g.saves==10);
        g.garage=1000.;
        g.square=10.;
        assert(g.tick(Enter) && g.tick(BackSpace) && g.tick(One));
        assert(c.Final==Ending::SecondTake && g.saves==11);
        Campaign loaded;
        assert(loaded.Decode(g.checkpoint.data(),g.checkpoint.size()));
        assert(loaded.Final==c.Final && loaded.Mode==Phase::Finished && loaded.Lead==c.Lead);
        assert(g.tick(BackSpace) && g.tick(Enter) && g.tick(BackSpace));
        assert(c.Mode==Phase::Finished && g.passes==3 && g.saves==11 && c.Encode()==g.checkpoint);
        std::cerr<<"Secret route hz="<<hz<<" passes="<<g.passes<<" saves="<<g.saves<<" replay OK\n";
    }
}

static void testFirstTake()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    enum Path { Missing,Skip,Ready,Late,Retry,Reset,Police,Wanted,Camera,Lost };
    int cases=0;
    fail=Fault::None;
    for (int hz:{30,60,120})
    for (auto who:{Hero::Tsarev,Hero::Utyug})
    for (auto path:{Missing,Skip,Ready,Late,Retry,Reset,Police,Wanted,Camera,Lost})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        pc.pawn=pc.target=g.Car;
        g.frameTime=1.f/hz;
        c.Lead=who;
        const auto before=c.Encode();
        pc.chord=Enter;
        assert(!g.tick(F6) && !g.tick(PageDown));
        pc.chord=None;
        g.vehicle.speed=28.;
        assert(!g.tick(Enter) && !g.starts);
        g.vehicle.speed=0.;
        g.missingSet=path==Missing;
        assert(g.tick(Enter) && g.starts==1 && c.Time==0.);
        if (path!=Missing)
        {
            assert(g.Debut.Open() && g.Debut.Lead==who && !g.Car->tick && pc.target==&g.recorder);
            if (path==Skip) assert(g.tick(BackSpace));
            else if (path==Ready || path==Late || path==Retry)
            {
                if (path==Retry)
                {
                    for (int i=0;i<7*hz;++i) assert(g.tick());
                    assert(g.Debut.Late() && g.tick(R) && g.Debut.Time==0. && !g.Debut.Late());
                }
                const int cue=who==Hero::Tsarev ? 3*hz:4*hz;
                for (int i=0;i<12*hz;++i)
                {
                    assert(g.Debut.Open() && c.Mode==Phase::Scene && c.Time==0.);
                    assert(g.tick(i==cue && path!=Late ? E:i==hz ? Tab:None));
                }
                assert(g.recorded==(path!=Late) && !g.passes);
            }
            else if (path==Lost)
            {
                g.lostSet=true;
                assert(g.tick());
            }
            else
            {
                AActor other;
                if (path==Camera) pc.target=&other;
                if (path==Wanted) g.Pursuit.Stars=1;
                assert(g.tick(path==Reset ? PageDown:path==Police ? F6:None)==(path==Camera));
                assert(pc.target==(path==Camera ? &other:g.Car) && g.Car->tick);
                assert(!g.Debut.Open() && g.stops==1 && c.Mode==Phase::Travel);
                assert(c.Encode()==before && !g.saves);
                continue;
            }
        }
        assert(!g.Debut.Open() && g.starts==1 && g.stops==1 && g.Car->tick);
        assert(pc.target==g.Car && c.Mode==Phase::Scene && c.Time==0. && c.Encode()==before);
        assert(!g.saves && g.tick(BackSpace) && c.Mode==Phase::Choice && g.tick(One));
        assert(g.starts==1 && g.saves==1 && c.Place==Stop::Projector && c.Lead==who);
    }
    std::cerr<<"First take adapter cases="<<cases<<" rates=30/60/120 writes before choice=0\n";
}

// Hold E through the hand contact in TickStory, including the frames that
// consume retry and skip. The gesture never transfers control of the car.
static void testSecondKey()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    enum Path { Quick,Think,Automatic,Retry,Skip };
    int cases=0;
    fail=Fault::None;
    for (int hz:{30,60,120})
    for (auto who:{Hero::Tsarev,Hero::Utyug})
    for (bool good:{false,true})
    for (auto path:{Quick,Think,Automatic,Retry,Skip})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        const auto& take=g.Debut;
        const bool artist=who==Hero::Tsarev;
        pc.pawn=pc.target=g.Car;
        c.Lead=who;
        g.frameTime=1.f/hz;
        const auto before=c.Encode();
        assert(g.tick(Enter) && take.Open());
        const auto play=[&](int frames,int release,bool rec)
        {
            for (int i=0;i<frames;++i)
            {
                assert(take.Open() && !g.Car->tick && pc.target==&g.recorder);
                assert(c.Mode==Phase::Scene && c.Time==0. && !g.saves && !g.passes);
                pc.held=i>=8*hz && i<release;
                assert(g.tick((rec && i==(artist?3:4)*hz) || i==8*hz ? E:None));
                if (i==41*hz/4)
                    assert(take.WaitingKey() && take.Time==FirstTake::KeyContact);
            }
        };
        if (path==Retry || path==Skip)
        {
            play(11*hz,14*hz,!good);
            assert(take.Hesitated() && take.WaitingKey() && pc.held);
            assert(g.tick(path==Retry ? R:BackSpace));
            assert(!take.Hesitated() && !take.HoldingKey() && take.KeyWait()==0.);
            if (path==Retry) assert(take.Open() && take.Time==0. && take.Early() && !g.stops);
        }
        if (path!=Skip)
        {
            const int release=path==Automatic ? 14*hz : path==Think ? 11*hz : 104*hz/10;
            const double pause=path==Automatic ? 1.2 : path==Think ? .75:.15;
            play(int(std::ceil((12.+pause)*hz-1.e-6)),release,good);
            assert(std::abs(take.KeyWait()-pause)<1.e-6 && take.Good()==good);
            assert(take.Hesitated()==(path==Think || path==Automatic));
        }
        pc.held=false;
        assert(!take.Open() && g.starts==1 && g.stops==1 && pc.target==g.Car && g.Car->tick);
        assert(c.Encode()==before && c.Mode==Phase::Scene && c.Time==0. && c.Lead==who);
        const auto first=Dialogue(c,g.Reel.Solved)[0];
        const std::string words=take.Playback(c,first.Words);
        assert(std::string(first.Speaker)=="Царёв");
        if (path==Skip) assert(words==first.Words);
        else
        {
            assert(words.starts_with(good ? "Слышишь":"Кассета"));
            if (artist) assert(words.find(take.Hesitated() ? (good ? "Я тогда замер":"я всё ключ") :
                                                      "Ключ я")!=std::string::npos);
            else assert(words.find(take.Hesitated() ? "Ты ещё" : (good ? "Ты взял ключ":"Ты ключ взял"))!=std::string::npos);
        }
        // Resume the next line in the car, then select a route for this lead.
        for (int i=0;i<4*hz;++i) assert(g.tick());
        const auto second=Dialogue(c,g.Reel.Solved)[1];
        assert(std::string(take.Playback(c,second.Words))==second.Words);
        assert(g.tick(BackSpace) && c.Mode==Phase::Choice && !g.saves && !g.passes);
        assert(g.tick(artist ? One:Two) && c.Mode==Phase::Travel && c.CanStart());
        assert(c.Place==(artist ? Stop::Projector:Stop::Parts) && c.Lead==who);
        assert(!g.tick() && g.saves==1 && g.checkpoint==c.Encode() && !g.passes);
    }
    std::cerr<<"Second key adapter cases="<<cases<<" rates=30/60/120 writes before choice=0\n";
}

// Real TickStory until the in-car camera. The order stays temporary
// through the dialogue, including after the saved handover to Tsarev.
static void testWaybill()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    using Step=Waybill::Phase;
    enum Path { Missing,SkipFile,SkipLight,SkipProof,Copy,Reverse,Retry,Reset,Police,Camera,Wanted,Airborne,NoLocation,TooFar,AbortScene };
    int cases=0;
    fail=Fault::None;
    for (int hz:{30,60,120})
    for (auto path:{Missing,SkipFile,SkipLight,SkipProof,Copy,Reverse,Retry,Reset,Police,Camera,Wanted,Airborne,NoLocation,TooFar,AbortScene})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        const auto& order=g.Order;
        pc.pawn=pc.target=g.Car;
        g.frameTime=1.f/hz;
        c.Place=Stop::Parts;
        g.parts=35.;
        assert(!g.tick(Enter)); // Tsarev cannot identify the original order
        c.Lead=Hero::Utyug;
        g.parts=35.01;
        assert(!g.tick(Enter));
        g.parts=35.;
        g.vehicle.speed=28.;
        assert(!g.tick(Enter));
        g.vehicle.speed=0.;
        g.support=false;
        assert(!g.tick(Enter));
        g.support=true;
        g.Walker=&g.vehicle;
        assert(!g.tick(Enter));
        g.Walker=nullptr;
        assert(!g.billRequests && !g.saves && c.Mode==Phase::Travel && g.Car->tick);
        g.hasBills=path!=Missing;
        assert(g.tick(Enter) && g.billRequests==1 && !c.Receipt);
        if (path!=Missing)
        {
            assert(g.Car->Pilot->Closed>0 && order.Step==Step::File && order.Index==0 && !g.Car->tick && g.bStoryDriving);
            assert(g.tick(E) && order.Mismatch && g.tick(Right) && g.tick(R) && !order.Index);
            if (path==SkipFile) assert(g.tick(BackSpace));
            else
            {
                assert(g.tick(Right) && g.tick(Right) && g.tick(E) && order.Step==Step::Pass);
                pc.chord=F;
                assert(g.tick(Tab) && !g.passes && !g.saves);
                pc.chord=None;
                g.driverReady=false;
                assert(g.tick(Tab) && g.passes==1 && !g.saves && order.Refused && c.Lead==Hero::Utyug);
                g.driverReady=true;
                assert(g.tick(Tab) && order.Step==Step::Light && !order.Refused && !g.Talk.Words());
                assert(!c.Receipt && c.Lead==Hero::Tsarev && c.Mode==Phase::Travel && g.passes==2 && g.saves==1);
                Campaign resumed;
                assert(resumed.Decode(g.checkpoint.data(),8) && !resumed.Receipt && !resumed.CanStart());
                assert(resumed.Place==Stop::Parts && resumed.Lead==Hero::Tsarev);
                if (path>=Reset && path<=TooFar)
                {
                    AActor other;
                    if (path==Camera) pc.target=&other;
                    if (path==Wanted) g.Pursuit.Stars=1;
                    if (path==Airborne) g.support=false;
                    if (path==TooFar) g.parts=35.001;
                    if (path==NoLocation) g.parts=-1.;
                    assert(!g.tick(path==Reset ? PageDown:path==Police ? F6:None));
                    assert(!g.bStoryDriving && g.Car->tick && !order.Open() && g.billReleases==1);
                    assert(!order.Copied && !c.Receipt && g.saves==1 && c.Encode()==g.checkpoint);
                    assert(c.Mode==Phase::Travel && pc.target==(path==Camera ? &other:g.Car));
                    continue;
                }
                if (path==SkipLight) assert(g.tick(BackSpace));
                else
                {
                    const auto photograph=[&](FKey arrow,int seconds)
                    {
                        pc.arrow=arrow;
                        for (int i=0;i<seconds*hz;++i) assert(g.tick());
                        pc.arrow=None;
                        assert(order.Lit()==(arrow==Left ? 1:2));
                        pc.held=true;
                        for (int i=0;i<hz/2;++i) assert(g.tick(i ? None:E));
                        assert(g.tick() && !order.Copied); // no auto-confirm while held
                        pc.held=false;
                        assert(g.tick() && !c.Receipt && g.saves==1);
                    };
                    photograph(path==Reverse ? Right:Left,1);
                    if (path==Retry)
                    {
                        assert(order.Marks==1 && g.tick(R) && !order.Marks && order.Angle==0.);
                        assert(order.Step==Step::Light && c.Lead==Hero::Tsarev && g.saves==1);
                        photograph(Left,1);
                    }
                    photograph(path==Reverse ? Left:Right,2);
                    assert(order.Step==Step::Proof && g.tick(path==SkipProof ? BackSpace:E));
                }
            }
            assert(!order.Open() && g.billReleases==1);
        }
        const bool copied=path==Copy || path==Reverse || path==Retry || path==AbortScene;
        const int swaps=path==Missing || path==SkipFile ? 0:1;
        assert(order.Copied==copied && !c.Receipt && !c.Film && c.Place==Stop::Parts);
        assert(c.Mode==Phase::Scene && c.Time==0. && g.saves==swaps && g.passes==2*swaps);
        if (path==AbortScene)
        {
            assert(!g.tick(R) && !order.Copied && !c.Receipt && c.Mode==Phase::Travel);
            assert(c.Encode()==g.checkpoint && g.saves==1 && g.Car->tick);
            assert(g.tick(Tab) && c.Lead==Hero::Utyug && g.saves==2 && c.CanStart());
            assert(g.tick(Enter) && order.Open() && !order.Copied);
            assert(g.tick(BackSpace) && g.tick(BackSpace) && !c.Receipt);
            assert(c.Place==Stop::Shop && g.saves==3);
            continue;
        }
        if (path==Copy)
        {
            for (int i=0;i<12*hz;++i) assert(!c.Receipt && g.saves==1 && g.tick());
        }
        else assert(g.tick(BackSpace));
        assert(g.Car->tick && !g.bStoryDriving && c.Place==Stop::Shop && c.Mode==Phase::Travel);
        assert(c.Receipt==copied && !order.Copied && g.saves==swaps+1 && !g.tick() && g.saves==swaps+1);
        Campaign loaded;
        assert(loaded.Decode(g.checkpoint.data(),8) && loaded.Place==Stop::Shop && !loaded.Film);
        assert(loaded.Receipt==copied && loaded.Lead==c.Lead && g.checkpoint==c.Encode());
    }
    std::cerr<<"Waybill adapter cases="<<cases<<" rates=30/60/120 premature copies=0 duplicate saves=0\n";
}

static void testShowCopy()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    int cases=0;
    for (int hz:{30,60,120})
    for (auto hero:{Hero::Tsarev,Hero::Utyug})
    for (bool receipt:{false,true})
    for (bool available:{false,true})
    for (int path=0;path<4;++path)
    {
        ++cases;
        APosadkaMode g;
        g.controller.pawn=g.controller.target=g.Car;
        g.frameTime=1.f/hz;
        g.square=0.;
        g.hasBills=available;
        Campaign saved;
        saved.Place=Stop::Square;
        saved.Receipt=receipt;
        saved.Lead=hero;
        auto data=saved.Encode();
        auto& c=g.Story;
        assert(c.Decode(data.data(),8) && c.Receipt==receipt);
        assert(g.tick(Enter) && g.tick(BackSpace) && c.Mode==Phase::Choice);
        assert(g.tick(E) && g.tick(One) && !g.receiptLoads && g.tick(BackSpace));
        assert(g.tick(E) && !g.receiptLoads && g.tick(Two));
        assert(g.receiptLoads==receipt && !g.billRequests && !g.billReleases);
        for (int i=0;i<hz;++i)
            assert(g.Dispute.ShowingReceipt(c)==receipt && g.tick() && g.receiptLoads==receipt);
        if (path==0) assert(g.tick(BackSpace));
        if (path==1) assert(!g.tick(F6));
        if (path==2) assert(g.tick(E) && g.tick(E) && g.Dispute.Answered());
        if (path==3)
        {
            for (int i=hz;i<8*hz;++i) assert(!g.billReleases && g.tick());
            assert(g.Dispute.Answered() && g.tick(One) && g.tick(Two));
        }
        assert(!g.Dispute.ShowingReceipt(c) && g.billReleases==receipt && g.receiptLoads==receipt);
        assert(c.Encode()==data && !g.saves);
    }
    std::cerr<<"Square adapter cases="<<cases<<" rates=30/60/120 duplicate reads=0 writes=0\n";
}

// The side job commits before the garage shot. Retrying the shot replays
// the performance without asking the player to confirm the side job again.
static void testEncore()
{
    using namespace PosadkaStory;
    using namespace EKeys;
    enum Path { Finish,Retry,Skip,Missing,Lost,Camera,Reset,Police,Wanted };
    int cases=0;
    for (int hz:{30,60,120})
    for (bool film:{false,true})
    for (Job result:{Job::Kept,Job::Broken})
    for (auto path:{Finish,Retry,Skip,Missing,Lost,Camera,Reset,Police,Wanted})
    {
        ++cases;
        APosadkaMode g;
        auto& c=g.Story;
        auto& pc=g.controller;
        const auto& take=g.Remix;
        c.Place=Stop::Shop;
        c.Lead=Hero::Tsarev;
        c.Film=c.Compared=film;
        c.Receipt=!film;
        g.frameTime=1.f/hz;
        pc.target=pc.pawn=g.Car;
        g.garage=10.;
        g.shop=1000.;
        g.missingSet=path==Missing;
        assert(g.tick(E) && g.tick(result==Job::Kept ? One:Two));
        pc.held=true;
        for (int i=0;i<3*hz/2;++i)
        {
            assert(g.Errand.Open() && !g.saves && !g.encores && !take.Open());
            assert(g.tick(i ? None:E));
        }
        assert(!g.Errand.Open() && !g.bStoryDriving && g.encores==1 && g.saves==1);
        const auto checkpoint=g.checkpoint;
        Campaign saved;
        assert(saved.Decode(checkpoint.data(),8) && saved.Place==Stop::Shop && saved.Mix==result);
        assert(saved.Compared==film && saved.Receipt!=film && saved.Lead==Hero::Tsarev);
        AActor other;
        if (path!=Missing)
        {
            assert(take.Open() && take.Time==0. && pc.target==&g.recorder && !g.Car->tick);
            // The held copy key survives the transition, but cannot
            // confirm the choice again or transfer the driver's seat.
            for (int i=0;i<hz;++i) assert(g.tick(i ? None:Tab) && !g.passes);
            if (path==Retry)
            {
                pc.held=false;
                for (int i=hz;i<8*hz;++i) assert(g.tick());
                pc.held=true;
                assert(take.Window() && g.tick(E) && take.Sampled);
                assert(g.tick(R) && take.Open() && take.Time==0. && !g.encoreStops && g.encores==1);
                assert(!take.Sampled && take.Down && take.Mix==result);
            }
            if (path==Retry || path==Finish)
            {
                for (int i=path==Retry ? 0:hz;i<16*hz;++i)
                {
                    assert(take.Open() && std::abs(take.Time-i/double(hz))<2.e-6);
                    assert(pc.target==&g.recorder && !g.Car->tick && g.saves==1 && c.Encode()==checkpoint);
                    // Holding E from the copy is not a new input. A fresh
                    // press on the replay must still sample the ring.
                    pc.held=path==Finish && i<9*hz;
                    assert(take.Sampled==(path==Retry && i>8*hz));
                    if (i==15*hz)
                        assert(std::string(take.Line()).starts_with(result==Job::Kept ? "Оба голоса":"Я выложил"));
                    assert(g.tick(path==Retry && i==8*hz ? E:None));
                }
            }
            else
            {
                if (path==Lost) g.lostSet=true;
                if (path==Camera) pc.target=&other;
                if (path==Wanted) g.Pursuit.Stars=1;
                assert(g.tick(path==Skip ? BackSpace:path==Reset ? PageDown:path==Police ? F6:None)==(path<Reset));
            }
        }
        assert(!take.Open() && !g.bStoryDriving && g.Car->tick && !g.paused);
        assert(g.encores==1 && g.encoreStops==1 && !g.starts && !g.passes);
        assert(pc.target==(path==Camera ? &other:g.Car));
        assert(c.Mix==result && c.Place==Stop::Shop && c.Mode==Phase::Travel);
        assert(g.saves==1 && c.Encode()==checkpoint && g.checkpoint==checkpoint);
        // The completed job cannot reopen. Travel to the shop remains available.
        g.Pursuit.Stars=0;
        pc.target=g.Car;
        pc.held=false;
        assert(!g.tick(E) && g.saves==1 && !g.Errand.Open());
        g.garage=1000.;
        g.shop=10.;
        assert(g.tick(Enter) && c.Mode==Phase::Scene && !take.Open());
        assert(g.tick(BackSpace) && c.Mode==Phase::Choice && g.saves==1);
        assert(g.tick(Two) && c.Place==Stop::Station && c.Mix==result && g.saves==2);
    }
    std::cerr<<"Encore adapter cases="<<cases<<" rates=30/60/120 lost choices=0 duplicate saves=0\n";
}

static void testRoute()
{
    testFirstTake();
    testSecondKey();
    testSecretRoute();
    testProjector();
    testWaybill();
    testShowCopy();
    testErrands();
    testEncore();
    using namespace PosadkaStory;
    using namespace EKeys;
    enum Path { Leave, NoCast, NoRoom, Skip, ResetStart, Wanted, OtherView, Replay, Complete };
    int count=0;
    for(auto lead:{Hero::Tsarev,Hero::Utyug})
    for(auto path:{Leave,NoCast,NoRoom,Skip,ResetStart,Wanted,OtherView,Replay,Complete})
    {
        ++count;
        APosadkaMode game;
        AActor shot,external;
        auto& pc=game.controller;
        auto& story=game.Story;
        world={};loads=0;
        fail=path==NoCast?Fault::Seated:path==NoRoom?Fault::Obstruction:Fault::None;
        game.StoryCamera=&shot;
        pc.target=&shot;pc.pawn=game.Car;pc.held=path==Replay;
        game.bStoryDriving=true;game.Car->tick=false;pc.hud.bShowHUD=false;
        story.Lead=lead;story.Place=Stop::Shop;story.Mode=Phase::Choice;story.Time=12.;
        assert(game.tick(path==Leave?Two:One));
        assert(!game.bStoryDriving&&story.Place==Stop::Station&&story.Mode==Phase::Travel);
        assert(story.Together==(path!=Leave)&&game.saves==1);
        Campaign restored;
        assert(restored.Decode(game.checkpoint.data(),game.checkpoint.size()));
        assert(restored.Lead==lead&&restored.Place==Stop::Station&&restored.Together==story.Together);
        if(path==Leave)assert(!game.stage&&loads==0);
        if(path>=Skip)
        {
            assert(game.InMemory()&&!game.Car->tick&&pc.hud.bShowHUD&&loads==4);
            auto* actor=game.Kros;
            auto* body=dynamic_cast<UProceduralMeshComponent*>(actor->components[1].get());
            auto* guest=dynamic_cast<UProceduralMeshComponent*>(actor->components[2].get());
            auto* lens=dynamic_cast<UCameraComponent*>(actor->components[3].get());
            assert(body&&guest&&lens);
            if(path==Skip)assert(game.tick(BackSpace));
            if(path==ResetStart)assert(!game.tick(PageDown));
            if(path==Wanted){game.Pursuit.Stars=1;assert(!game.tick());game.Pursuit.Stars=0;}
            if(path==OtherView){pc.SetViewTarget(&external);assert(game.tick());}
            if(path==Replay||path==Complete)
            {
                if(path==Replay)
                {
                    const auto first=body->vertices;
                    const auto friendFirst=guest->vertices;
                    const auto camera=lens->rel.pos;
                    for(int i=0;i<85;++i)assert(game.tick());
                    assert(game.Memory.Result()==Outcome::Miss);
                    pc.held=false;
                    assert(game.tick(R)&&game.Memory.Time==0.&&game.Kros==actor);
                    assert(std::memcmp(&camera,&lens->rel.pos,sizeof camera)==0);
                    const auto unchanged=[](const auto& a,const auto& b)
                    {
                        for(int i=0;i<6;++i)
                        {
                            assert(a[i].size()==b[i].size());
                            if(!a[i].empty())assert(!std::memcmp(a[i].data(),b[i].data(),sizeof(FVector)*a[i].size()));
                        }
                    };
                    unchanged(first,body->vertices);
                    unchanged(friendFirst,guest->vertices);
                }
                for(int i=0;i<13;++i)assert(game.tick());
                assert(game.Memory.Open()&&!pc.held);
                assert(game.tick(E)&&game.Memory.Result()==Outcome::Success);
                for(int i=14;i<120;++i)assert(game.tick());
                assert(game.Memory.Finished()&&loads==4);
            }
        }
        assert(!game.Kros&&!game.InMemory()&&game.Car->tick&&!pc.hud.bShowHUD);
        assert(pc.target==(path==OtherView?&external:game.Car));
        assert(game.saves==1&&game.checkpoint==story.Encode());
        story=restored;
        assert(!game.tick()&&!game.InMemory()&&game.saves==1);
        if(path==NoCast || path==Leave || path==OtherView)
        {
            assert(!game.CanRecallWedding()&&!game.tick(Enter)&&game.saves==1);
            assert(game.bMissingCast==(path==NoCast));
        }
        if(path==NoRoom || path==Complete)
        {
            assert(game.bKrosObstructed==(path==NoRoom));
            game.shop=45.01;
            assert(!game.tick(Enter));
            game.shop=45.;
            game.Car->speed=30.;
            assert(!game.tick(Enter));
            game.Car->speed=0.;
            game.Pursuit.Stars=1;
            assert(!game.tick(Enter));
            game.Pursuit.Stars=0;
            assert(game.CanRecallWedding()&&game.saves==1);
            fail=Fault::None;
            assert(game.tick(Tab)&&story.Lead!=lead&&game.saves==2);
            assert(game.tick(Enter)&&game.InMemory()&&!game.bKrosObstructed);
            assert(std::string(game.Memory.Line()).starts_with(lead==Hero::Tsarev?"Утюг":"Царёв"));
            assert(game.tick(BackSpace)&&!game.InMemory()&&game.saves==2);
            assert(game.checkpoint==story.Encode()&&pc.target==game.Car&&game.Car->tick);
        }
    }
    for(auto lead:{Hero::Tsarev,Hero::Utyug})
    for(auto view:{NumberView::Front,NumberView::Rear})
    for(int path=0;path<6;++path)
    {
        APosadkaMode game;
        game.controller.pawn=game.controller.target=game.Car;
        auto& s=game.Story;
        s.Place=Stop::Station;
        s.Lead=lead;
        game.shop=1000.;
        game.station=40.;
        game.Car->speed=500.;
        // On the point, but no target yet. No accidental brake prompts.
        for(int i=0;i<15;++i) assert(!game.tick() && s.Mode==Phase::Travel);
        if(path==1)
        {
            game.Car->speed=0.;
            assert(!game.tick(Enter) && s.Place==Stop::Paint);
        }
        else
        {
            game.view=view;
            assert(!game.tick() && s.Mode==Phase::Brake);
            if(path==2 || path==3)
            {
                game.Pursuit.Stars=path==2;
                assert(!game.tick(path==3 ? R:None) && s.Mode==Phase::Travel);
                assert(!game.prints && !game.saves && !s.Caught);
                continue;
            }
            if(path==4) assert(!game.tick(BackSpace));
            else
            {
                for(int i=0;i<6;++i) assert(!game.tick());
                assert(s.Brake.Open());
                game.Car->speed=0.;
                game.controller.held=true;
                if(path==5) game.view=NumberView::Hidden;
                for(int i=0;i<42 && !game.saves;++i) assert(!game.tick());
            }
        }
        assert(game.saves==1 && game.prints==(path==0) && s.Caught==(path==0));
        assert(s.StationDriver==lead && s.Place==(s.Caught ? Stop::Square:Stop::Paint));
        assert((game.StationPhoto!=nullptr)==s.Caught && game.Talk.ShowPhoto()==s.Caught);
        assert(!game.tick(BackSpace) && (game.StationPhoto!=nullptr)==s.Caught && game.saves==1);
        if (!s.Caught) continue;
        for(int i=0;i<80;++i) assert(!game.tick() && game.StationPhoto);
        assert(game.tick(Tab) && s.Lead!=lead && game.saves==2 && game.StationPhoto);
        assert(!game.Talk.ShowPhoto());
        s.Mode=Phase::Choice;
        s.Time=12.;
        assert(game.tick(E) && game.Dispute.Open());
        assert(game.tick(One) && s.Place==Stop::Square && game.saves==2);
        assert(game.tick(BackSpace) && !game.Dispute.Open() && game.StationPhoto);
        assert(game.tick(E) && game.tick(Two));
        assert(game.tick(E) && game.tick(E) && game.Dispute.Answered());
        assert(game.tick(One) && game.tick(Two) && game.StationPhoto);
        assert(game.tick(BackSpace) && game.tick(One));
        assert(s.Final==Ending::Premiere && game.saves==3 && !game.StationPhoto);
    }
    std::cerr<<"Station adapter 24 cases, both roles, front/rear prints, cancellation and recovery OK\n";
    std::cerr<<"Shop routes="<<count<<" leads=2 replays=2 duplicate saves=0\n";
}
