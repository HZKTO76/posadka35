// bash Tests/ResumeCampaign.sh Saved/Resume
// A node is exactly the byte sequence saved by the game. Unlike a linear
// walkthrough, each outgoing edge starts from a fresh TickStory host.
#include "PosadkaProof.h"
#include <map>
#include <queue>
#include <set>

namespace
{
using namespace EKeys;
using namespace PosadkaStory;
using Save=std::array<uint8_t,8>;
using Edges=std::map<Save,std::set<Save>>;

Campaign read(const Save& saved)
{
    Campaign c;
    assert(c.Decode(saved.data(),saved.size()) && c.Encode()==saved && !c.Legacy);
    assert(c.Mode==(c.Place==Stop::End ? Phase::Finished:Phase::Travel));
    assert(!c.Time && !c.Focus && !c.Brake.Time && !c.LostSight);
    return c;
}

struct Session : APosadkaMode
{
    Session(const Save& saved,int hz)
    {
        Story=read(saved);
        frameTime=1.f/hz;
        controller.target=controller.pawn=Car;
        shop=1000.;
        hasBills=true;
    }
    void hold(int frames,FKey arrow=None)
    {
        controller.held=arrow==None;
        controller.arrow=arrow;
        for (int i=0;i<frames;++i) assert(tick(i || arrow!=None ? None:E));
        controller.held=false;
        controller.arrow=None;
    }
    void choice(FKey pick)
    {
        assert(tick(Enter));
        if (Debut.Open()) assert(tick(BackSpace));
        assert(tick(BackSpace) && Story.Mode==Phase::Choice && tick(pick));
    }
    void inspect(int hz,bool solve)
    {
        const bool film=Story.Film;
        club=parts=10.;
        assert(tick(Enter) && (film ? Reel.Open():Order.Open()));
        if (solve)
        {
            assert(tick(Right) && tick(Right) && tick(E) && tick(Tab));
            // Closing the game now leaves the opposite hero in charge.
            // The graph must find a way out from this checkpoint too.
            auto partial=read(checkpoint);
            assert(saves==1 && !partial.CanStart() && !partial.Compared && !partial.Receipt);
            if (film) assert(tick(Right) && tick(Right) && tick(E));
            hold(hz,Left);
            hold(hz/2);
            assert(tick());
            if (!film)
            {
                hold(2*hz,Right);
                hold(hz/2);
                assert(tick());
            }
            assert(tick(E));
        }
        else assert(tick(BackSpace));
        assert(tick(BackSpace) && Story.Place==Stop::Shop && saves==1+solve);
        assert(Story.Compared==(solve && film) && Story.Receipt==(solve && !film));
    }
    void errand(int hz,FKey pick)
    {
        const bool mix=SideJob::Destination(Story)==Stop::Garage;
        garage=parts=10.;
        assert(tick(E) && tick(pick));
        for (int i=0;i<3*hz && Errand.Waiting();++i) assert(tick());
        hold(mix ? 3*hz/2:hz);
        assert(!Errand.Open() && Remix.Open()==mix && saves==1);
        const auto loaded=read(checkpoint);
        assert(!SideJob::RightHero(loaded));
        if (mix)
        {
            assert(tick() && Remix.Open() && !Car->tick && saves==1);
            assert(tick(BackSpace) && !Remix.Open() && Car->tick && saves==1);
        }
        assert((mix ? loaded.Mix:loaded.Keys)==(pick==One ? Job::Kept:Job::Broken));
    }
    void stationary(int hz)
    {
        const auto before=Story.Encode();
        station=90.;
        view=NumberView::Front;
        vehicle.speed=500.;
        controller.held=true;
        tick(E);
        station=30.;
        tick();
        assert(Story.TripodArmed && Story.Mode==Phase::Travel && Story.Encode()==before);
        vehicle.speed=0.;
        tick();
        assert(!Story.TripodArmed && Story.Tripod && Story.Mode==Phase::Brake);
        for (int i=0;i<hz;++i) tick();
        assert(!saves && !prints && Story.Focus>0 && Story.Encode()==before);
        view=NumberView::Hidden;
        tick();
        assert(!Story.Focus);
        controller.held=false;
        tick();
        assert(!Story.Tripod && Story.Mode==Phase::Travel && !saves && !prints);
        controller.held=true;
        view=NumberView::Rear;
        tick(E);
        for (int i=0;i<2*hz && !Story.Caught;++i) tick();
        assert(Story.Caught && !Story.Tripod && prints==1 && saves==1 && Story.Place==Stop::Square);
    }
    void photo(int hz)
    {
        station=40.;
        view=NumberView::Front;
        vehicle.speed=500.;
        tick();
        assert(Story.Mode==Phase::Brake);
        for (int i=0;i<3*hz/5;++i) tick();
        assert(Story.Brake.Open());
        controller.held=true;
        vehicle.speed=0.;
        for (int i=0;i<hz && !Story.Caught;++i) tick();
        assert(Story.Caught && prints==1 && Story.Place==Stop::Square);
        assert(AfterPhoto.Apply(Story,{}).Brow<-.4f);
        for (int i=0;i<hz/4;++i) tick();
        assert(AfterPhoto.Apply(Story,{}).Glance>.14f);
        assert(Story.Encode()==checkpoint);
        Pursuit.Stars=1;
        tick();
        assert(AfterPhoto.Apply(Story,{})==PosadkaFace::Cue{});
    }
    void retake(int hz)
    {
        // Same marks as the walking proof. Positions, line of sight and
        // possession are supplied here, the exposure and retry are real.
        Proof trial;
        Sighting s{{-270.,80.,89.},{-580.,0.,89.},1.,true,true,true,false,true};
        assert(!trial.Tick(Story,s,frameTime) && trial.Marked());
        s.Down=false;
        assert(tick(Tab) && !trial.Tick(Story,s,frameTime));
        assert(read(checkpoint).Place==Stop::Paint);
        s.Down=true;
        for (int i=0;i<hz;++i)
            if (trial.Tick(Story,s,frameTime)) { RecordLead(); break; }
        assert(Story.SecondPass && Story.Place==Stop::Station && saves==2);
    }
};

Edges explore(int hz)
{
    Edges graph;
    std::queue<Save> pending;
    const auto enqueue=[&](Save saved)
    {
        if (graph.try_emplace(saved).second) pending.push(saved);
    };
    enqueue(Campaign{}.Encode());
    while (!pending.empty())
    {
        const auto origin=pending.front();
        pending.pop();
        const auto c=read(origin);
        const auto walk=[&](auto play)
        {
            Session g(origin,hz);
            play(g);
            assert(g.saves && g.checkpoint==g.Story.Encode() && g.checkpoint!=origin);
            const auto next=read(g.checkpoint);
            if (c.Place>=Stop::Shop)
                assert(c.Film==next.Film && c.Compared==next.Compared && c.Receipt==next.Receipt);
            if (c.Place>=Stop::Station) assert(c.Together==next.Together);
            if (c.Mix!=Job::Missed) assert(c.Mix==next.Mix);
            if (c.Keys!=Job::Missed) assert(c.Keys==next.Keys);
            if (c.Place>=Stop::Square) assert(c.StationDriver==next.StationDriver && c.Caught==next.Caught);
            graph.at(origin).insert(g.checkpoint);
            enqueue(g.checkpoint);
        };
        walk([&](Session& g)
        {
            assert(g.tick(Tab) && g.saves==1 && g.Story.Lead==c.Partner());
            Campaign expected=c;
            expected.Lead=c.Partner();
            assert(expected.Encode()==g.checkpoint);
        });
        if (SideJob::RightHero(c))
            for (auto pick:{One,Two}) walk([&](Session& g){g.errand(hz,pick);});
        switch (c.Place)
        {
        case Stop::Start:
        case Stop::Shop:
        case Stop::Square:
            for (auto pick:{One,Two})
                walk([&](Session& g){ g.shop=g.square=10.; g.choice(pick); });
            if (c.Clue()) walk([](Session& g)
            {
                g.garage=10.;
                assert(g.tick(Enter) && g.tick(BackSpace) && g.Story.Negative);
            });
            break;
        case Stop::Parts:
        case Stop::Projector:
            if (c.CanStart())
                for (bool solve:{false,true}) walk([&](Session& g){g.inspect(hz,solve);});
            break;
        case Stop::Station:
            walk([](Session& g){ g.station=10.; g.tick(Enter); assert(g.Story.Place==Stop::Paint); });
            walk([&](Session& g){g.photo(hz);});
            walk([&](Session& g){g.stationary(hz);});
            break;
        case Stop::Paint:
            walk([](Session& g){assert(g.tick(Enter) && g.tick(BackSpace) && g.Story.Place==Stop::Square);});
            if (c.Lead==c.StationDriver) walk([&](Session& g){g.retake(hz);});
            break;
        case Stop::Garage:
            assert(false); // a temporary scene, never a checkpoint
            break;
        case Stop::End:
        {
            Session g(origin,hz);
            assert(g.tick(Enter) && g.tick(BackSpace) && g.Story.Mode==Phase::Finished);
            assert(!g.saves && g.Story.Encode()==origin);
            break;
        }
        }
    }
    return graph;
}

// Independent enumeration of every v1/v2 payload with defined flag bits.
// Old v1 epilogues can still be loaded but no new campaign writes them.
// Rejecting a valid checkpoint or introducing an orphan must fail the test.
void checkRecords(const Edges& graph)
{
    std::size_t accepted=0;
    for (int version:{1,2})
    for (int where=0;where<256;++where)
    for (int flags=0;flags<128;++flags)
    for (int end=0;end<64;++end)
    {
        const Save saved{'P','3','5',uint8_t(version),uint8_t(where),uint8_t(flags),uint8_t(end),
                         uint8_t(73+11*where+17*flags+31*end)};
        Campaign c;
        if (!c.Decode(saved.data(),saved.size()) || c.Legacy) continue;
        assert(graph.contains(saved));
        ++accepted;
    }
    assert(accepted==graph.size() && accepted==2550);
}

// Work backwards from all completed stories. A swap or retry cycle by
// itself must not count as a way out.
void verify(const Edges& graph,int hz)
{
    Edges reverse;
    std::array<int,5> endings{};
    std::set<Save> reached;
    std::queue<Save> pending;
    int transitions=0,retries=0;
    for (const auto& [saved,next]:graph)
    {
        const auto c=read(saved);
        retries+=c.SecondPass;
        if (c.Place==Stop::End)
        {
            ++endings.at(int(c.Final));
            pending.push(saved);
            reached.insert(saved);
        }
        for (auto dest:next) { reverse[dest].insert(saved); ++transitions; }
    }
    while (!pending.empty())
    {
        const auto node=pending.front();
        pending.pop();
        for (auto prev:reverse[node]) if (reached.insert(prev).second) pending.push(prev);
    }
    assert(reached.size()==graph.size());
    for (int n=1;n<=4;++n) assert(endings[n]>0);
    std::printf("%d,%zu,%d,%d,%d,%d,%d,%d,%zu\n",hz,graph.size(),transitions,retries,
        endings[1],endings[2],endings[3],endings[4],graph.size()-reached.size());
}
}

int main()
{
    fail=Fault::NoRoad; // no wedding set, a valid fallback after the shop
    std::puts("hz,saves,transitions,retries,premiere,tsarev_alone,utyug_alone,secret,dead_ends");
    const auto reference=explore(30);
    checkRecords(reference);
    verify(reference,30);
    for (int hz:{60,120})
    {
        const auto graph=explore(hz);
        assert(graph==reference);
        verify(graph,hz);
    }
}
