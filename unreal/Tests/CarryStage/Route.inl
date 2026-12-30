// Minimal engine surfaces used by TickStory through the shop checkpoint.
// Same campaign, Kros actor, stream loader, IK, retry and view restoration as in game.
#include "PosadkaKrosCue.h"
#include "PosadkaConfrontation.h"
#include "PosadkaWalkTalk.h"
#include <utility>

namespace EKeys { enum Key { None,PageDown,R,F6,BackSpace,E,Enter,SpaceBar,One,Two,Three,Four,Tab,F,Q }; }
using FKey=EKeys::Key;
namespace PosadkaLineup { constexpr int Torp=1; }
template<class T> bool IsValid(T* ptr){return ptr!=nullptr;}
template<class T> void Swap(T& a,T& b){std::swap(a,b);}
struct Keys: APlayerController
{
    FKey pressed=EKeys::None;
    bool held=false;
    bool WasInputKeyJustPressed(FKey key)const{return key==pressed;}
    bool IsInputKeyDown(FKey key)const{return (key==EKeys::E || key==EKeys::SpaceBar)&&held;}
};
struct Stationary: APosadkaCar
{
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
    PosadkaStory::Confrontation Dispute;
    PosadkaStory::KrosCue Memory;
    PosadkaStory::HandoffTalk Talk;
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
    bool PassKey(){return Story.Swap(0.,true,true);}
    void RecordLead(){if(!bStoryRehearsal)assert(SaveStory());}
    void StoryLight(bool){}
    bool SaveStory(){++saves;checkpoint=Story.Encode();return true;}
    double StoryDistance(PosadkaStory::Stop s)const{return s==PosadkaStory::Stop::Shop?shop:s==PosadkaStory::Stop::Station?station:1000.;}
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
        return TickStory(.1f);
    }
};
static void testRoute()
{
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
        assert(game.tick(BackSpace) && game.tick(Three));
        assert(s.Final==Ending::Sale && game.saves==3 && !game.StationPhoto);
    }
    std::cerr<<"Station adapter 24 cases, both roles, front/rear prints, cancellation and recovery OK\n";
    std::cerr<<"Shop routes="<<count<<" leads=2 replays=2 duplicate saves=0\n";
}
