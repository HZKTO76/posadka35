// Из unreal/ — c++ -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG Tests/SideJob.cpp -o /tmp/SideJob
// /tmp/SideJob > SideJob.csv
#include "../Source/Posadka35/PosadkaSideJob.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaStory;

void Caption(std::string_view Text)
{
    assert(!Text.empty() && std::count_if(Text.begin(),Text.end(),[](unsigned char C)
        {return (C&0xc0)!=0x80;})<=58);
}

void Restore(Campaign& C)
{
    const auto Bytes=C.Encode();
    Campaign Loaded;
    assert(Loaded.Decode(Bytes.data(),Bytes.size()));
    assert(Loaded.Mix==C.Mix && Loaded.Keys==C.Keys && Loaded.Compared==C.Compared);
    assert(Loaded.Encode()==Bytes && Loaded.Mode==Phase::Travel);
    C=Loaded;
}

void Guard(Campaign C)
{
    const auto Where=SideJob::Destination(C);
    const double Radius=Campaign::Radius(Where);
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    const auto Before=C.Encode();
    SideJob Task;
    Caption(SideJob::Offer(C));
    for (double Gap:{-1.,Radius+.01,Bad}) assert(!Task.Start(C,Gap,0.));
    for (double Speed:{-1.,1.,Bad}) assert(!Task.Start(C,0.,Speed));
    assert(Task.Start(C,Radius,.999) && !Task.Start(C,0.,0.));
    assert(!Task.Tick(C,.1,1,false,false,false));
    assert(!Task.Tick(C,.1,0,true,true,false));
    assert(!Task.Tick(C,.1,0,true,true,true) && !Task.Open() && C.Encode()==Before);

    // Выход из режима либо смена героя отменяют незавершённый выбор.
    assert(Task.Start(C,0.,0.));
    assert(C.Swap(0.,true,true) && !SideJob::RightHero(C));
    assert(SideJob::Destination(C)==Where && !Task.Tick(C,.1,2,true,true,false));
    assert(!Task.Open() && !Task.Start(C,0.,0.) && C.Swap(0.,true,true));
    assert(Task.Start(C,0.,0.));
    C.Mode=Phase::Scene;
    assert(SideJob::Destination(C)==Stop::End && !Task.Tick(C,.1,1,true,true,false));
    assert(!Task.Open() && !Task.Start(C,0.,0.) && C.Encode()==Before);
}

void Run(Campaign& C,int Hz,Job Plan)
{
    Guard(C);
    const bool Mix=C.Place==Stop::Shop;
    assert(SideJob::Destination(C)==(Mix ? Stop::Garage:Stop::Parts));
    if (Plan==Job::Missed) return;
    const auto Before=C.Encode();
    const auto Dt=1.f/Hz;
    SideJob Task;
    assert(Task.Start(C,0.,0.) && Task.IsMix()==Mix);
    Caption(Task.Title());
    Caption(Task.Line());
    Caption(Task.Prompt());
    for (int I:{1,2})
    {
        Caption(Task.Option(I));
        Caption(Task.Consequence(I));
    }
    const int Choice=Plan==Job::Kept ? 1:2;
    const auto Tick=[&](int Pick,bool Press,bool Held)
    {
        assert(Task.Open() && C.Encode()==Before);
        const bool Saved=Task.Tick(C,Dt,Pick,Press,Held,false);
        assert(Task.Progress>=0. && Task.Progress<1.);
        if (Task.Open())
        {
            Caption(Task.Line());
            Caption(Task.Prompt());
            assert(!Saved && C.Encode()==Before);
        }
        return Saved;
    };

    assert(!Tick(3,true,true) && Task.Choice==Job::Missed);
    assert(!Tick(3-Choice,false,false));
    assert(!Tick(0,true,true) && Task.Progress>0.);
    assert(!Tick(Choice,true,true) && Task.Choice==Plan && Task.Progress==0.);
    int Wait=0;
    while (Task.Waiting() && Wait<3*Hz)
    {
        assert(!Tick(0,Wait==0,true));
        ++Wait;
    }
    assert(Wait==(!Mix && Plan==Job::Kept ? 5*Hz/2:0));
    // Нельзя подтвердить старым удержанием или накопить время частями.
    for (int I=0;I<2*Hz;++I) assert(!Tick(0,false,true) && Task.Progress==0.);
    assert(!Tick(0,false,false));
    for (int I=0;I<Hz/2;++I) assert(!Tick(0,!I,true));
    assert(Task.Progress>0. && !Tick(0,false,false) && Task.Progress==0.);
    int Frames=0,Writes=0;
    while (Task.Open() && Frames<2*Hz)
    {
        Writes+=Tick(0,Frames==0,true);
        ++Frames;
    }
    assert(Writes==1 && !Task.Open() && Frames==(Mix ? 3*Hz/2:Hz));
    assert((Mix ? C.Mix:C.Keys)==Plan);
    assert(!Task.Tick(C,Dt,Choice,true,true,false) && !Task.Start(C,0.,0.));
    Restore(C);
    assert(SideJob::Destination(C)==Stop::End);
    std::printf("%d,%s,%d,%d,%d,%d\n",Hz,Mix ? "mix":"keys",Choice,Wait,Frames,Writes);
}

void Route(int Hz,Job Mix,Job Keys)
{
    Campaign C;
    C.Place=Stop::Shop;
    C.Film=C.Compared=true;
    Run(C,Hz,Mix);
    Input In;
    In.Press=true;
    assert(!C.Advance(.1,In) && C.Mode==Phase::Scene && SideJob::Destination(C)==Stop::End);
    In.Skip=true;
    assert(!C.Advance(.1,In) && C.Mode==Phase::Choice);
    In.Pick=1;
    assert(C.Advance(.1,In) && C.Place==Stop::Station);
    Restore(C);
    assert(C.Mix==Mix && !SideJob::RightHero(C) && C.Swap(0.,true,true));
    Run(C,Hz,Keys);
    In={};
    In.Press=true;
    assert(C.Advance(.1,In) && C.Place==Stop::Paint && C.Swap(0.,true,true));
    assert(C.Retake() && C.SecondPass && SideJob::Destination(C)==Stop::End);
    Restore(C);
    assert(C.Mix==Mix && C.Keys==Keys && C.Compared && !SideJob::RightHero(C));
}
}

int main()
{
    std::puts("hz,task,pick,wait_frames,hold_frames,writes");
    for (int Hz:{30,60,120})
    {
        Route(Hz,Job::Kept,Job::Kept);
        Route(Hz,Job::Broken,Job::Broken);
        Route(Hz,Job::Missed,Job::Missed);
    }
}
