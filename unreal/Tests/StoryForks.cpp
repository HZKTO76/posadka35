// Two ways through the same night. Confirm, interrupt, reload and compare.
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaFinale.h"
#include "../Source/Posadka35/PosadkaSideJob.h"
#include "../Source/Posadka35/PosadkaDraft.h"
#include "../Source/Posadka35/PosadkaHandoff.h"
#include <cassert>
#include <cstdio>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;
Campaign Reload(const Campaign& c)
{
    const auto save=c.Encode();
    Campaign next;
    assert(next.Decode(save.data(),save.size()) && next.Encode()==save);
    assert(Text(Chapter(c))==Chapter(next));
    return next;
}

void Do(Campaign& c,int hz,Job decision,bool mix)
{
    assert(SideJob::Destination(c)==(mix ? Stop::Garage:Stop::Parts));
    if (!SideJob::RightHero(c))
    {
        assert(!c.Transfer(0,true,true,[]{return false;}));
        assert(c.Transfer(0,true,true,[]{return true;}));
        c=Reload(c);
    }
    const double dt=1./hz;
    const auto before=c.Encode();
    SideJob task;
    assert(task.Start(c,5,0) && task.IsMix()==mix);
    if (mix && c.Place==Stop::Station)
    {
        assert(Text(task.Line()).find(c.Keys==Job::Kept ? "Сменщик":"Гром")!=Text::npos);
        assert(Text(Draft(c)[3]).find("дуэт")!=Text::npos);
        assert(Text(Handoff(c).Answer).find(c.Keys==Job::Kept ? "такси":"мастер")!=Text::npos);
    }
    assert(!task.Tick(c,dt,1,false,false,false));
    assert(!task.Tick(c,dt,0,true,true,false));
    assert(!task.Tick(c,dt,0,true,true,true) && !task.Open() && before==c.Encode());
    c=Reload(c);
    assert(task.Start(c,5,0));
    assert(!task.Tick(c,dt,int(decision),false,false,false));
    for (int i=0;i<3*hz && task.Waiting();++i) assert(!task.Tick(c,dt,0,false,false,false));
    const int steps=mix ? 3*hz/2:hz;
    for (int i=0;i<steps;++i)
    {
        const bool saved=task.Tick(c,dt,0,i==0,true,false);
        assert(saved==(i+1==steps) && saved==!task.Open());
    }
    assert(!task.Open() && before!=c.Encode());
    c=Reload(c);
    assert((mix ? c.Mix:c.Keys)==decision && !task.Start(c,5,0));
}

Campaign Run(int hz,bool late,Job keys,Job mix,bool film,bool together)
{
    Campaign c;
    c.Place=Stop::Shop;
    c.Compared=c.Film=film;
    if (!late) Do(c,hz,mix,true);
    assert(!c.Advance(.1,{.Press=true}) && !c.Advance(.1,{.Skip=true}));
    assert(c.Advance(.1,{.Pick=together ? 1:2}) && c.Place==Stop::Station);
    Do(c,hz,keys,false);
    if (late)
    {
        const auto retry=c;
        assert(retry.Mix==Job::Missed);
        Do(c,hz,mix,true);
        if (keys==Job::Broken && mix==Job::Kept && !together)
            assert(retry.Resolve(2)==Ending::UtyugAlone && c.Resolve(2)==Ending::Premiere);
    }
    if (c.Lead!=Hero::Tsarev) assert(c.Swap(0,true,true));
    assert(SideJob::Destination(c)==Stop::End);
    return Reload(c);
}

void References()
{
    using namespace PosadkaReunion;
    Situation s;
    s.Near=Place::Garage;
    s.Clear=s.Utug=s.Night=s.ByCar=true;
    s.Gap=240;
    auto m=Choose(s,2);
    assert(m.Pair && m.SpeakerUtug() && Text(m.Words()).find("уронили")!=Text::npos);
    m.Seconds=3.5;
    assert(!m.SpeakerUtug() && Text(m.Words()).find("Ниже")!=Text::npos);
    for (bool* field:{&s.Clear,&s.Utug,&s.Night,&s.ByCar})
    {
        *field=false;
        assert(Text(Choose(s,2).Words()).find("уронили")==Text::npos);
        *field=true;
    }
    for (int hz:{30,60,120}) for (bool continued:{false,true})
    {
        Life life;
        Situation away;
        away.Present=true;
        away.Gap=1800.;
        const double dt=1./hz;
        for (int frame=0;frame<90*hz;++frame) life.Tick(dt,away,0);
        auto meeting=s;
        meeting.Present=meeting.Switched=true;
        const Activity idle{meeting,2,1.};
        life.Tick(dt,meeting,2,continued ? &idle:nullptr);
        assert(life.Now().Pair && life.Now().SpeakerUtug());
        assert(Text(life.Now().Words()).find("уронили")!=Text::npos);
        meeting.Switched=false;
        for (int frame=0;frame<3*hz;++frame) life.Tick(dt,meeting,0);
        assert(life.Now().Active() && !life.Now().SpeakerUtug());
        assert(Text(life.Now().Words()).find("Ниже")!=Text::npos);
        meeting.Cancel=true;
        life.Tick(dt,meeting,0);
        assert(!life.Now().Active());
    }
    for (int hz:{30,60,120}) for (bool swap:{false,true})
    {
        const double dt=1./hz;
        Campaign c;
        c.Place=Stop::Station;
        c.Lead=Hero::Utyug;
        assert(c.Advance(dt,{.Press=true}) && c.Place==Stop::Paint);
        c=Reload(c);
        if (swap) assert(c.Swap(0,true,true));
        assert(!c.Advance(dt,{.Press=true}) && c.Mode==Phase::Scene);
        for (int i=0;i<12*hz;++i)
        {
            const auto line=CurrentLine(c);
            const bool punch=i>=4*hz && i<8*hz;
            assert((Text(line.Words).find("фиаско")!=Text::npos)==(swap && punch));
            if (swap)
            {
                assert(line.Camera==(punch ? Shot::Driver : i<4*hz ? Shot::Witness:Shot::Establish));
                assert(Text(line.Speaker)==(punch ? "Царёв":"Утюг"));
            }
            assert(c.Advance(dt,{})==(i+1==12*hz));
        }
        assert(c.Place==Stop::Square && !c.Caught);
    }
}
}

int main()
{
    References();
    std::puts("hz,keys,mix,film,together,private,live,order_identical");
    for (int hz:{30,60,120}) for (Job keys:{Job::Kept,Job::Broken})
    for (Job mix:{Job::Kept,Job::Broken}) for (bool film:{false,true}) for (bool together:{false,true})
    {
        auto early=Run(hz,false,keys,mix,film,together);
        auto late=Run(hz,true,keys,mix,film,together);
        assert(early.Encode()==late.Encode());
        std::printf("%d,%d,%d,%d,%d,%d,%d,1\n",hz,int(keys),int(mix),film,together,
                    int(late.Resolve(1)),int(late.Resolve(2)));
        late.Mode=Phase::Brake;
        late.Tripod=true;
        late.Time=1.;
        late.Focus=.4;
        auto face=[&](Hero h){return PosadkaFace::Story(late,h,{},late.Time,false);};
        assert(face(late.Partner()).Squint>face(late.Lead).Squint);
        assert(face(late.Partner()).Brow<0 && face(late.Lead).Brow>0);
    }
}
