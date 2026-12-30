// Из unreal/ — c++ -std=c++20 -Wall -Wextra -Werror -Wshadow -pedantic -UNDEBUG Tests/Projector.cpp -o /tmp/Projector
// /tmp/Projector > Projector.csv
#include "../Source/Posadka35/PosadkaStory.h"
#include "../Source/Posadka35/PosadkaProjector.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Step=Projector::Phase;
enum class Key { Idle,Arrow,Press,Hold,Tab,Retry,Skip };

struct Booth
{
    Projector Reel;
    Campaign Story;
    const double Dt;
    bool CanGive=true;
    int Attempts=0,Writes=0;

    explicit Booth(int Hz):Dt(1.f/Hz)
    {
        Story.Place=Stop::Projector;
        Story.Film=true;
        Reel.Start();
    }

    void Send(Key Button=Key::Idle,int Direction=0)
    {
        const auto Before=Story.Encode();
        const bool Exit=Reel.Open() && (Button==Key::Skip || (Button==Key::Press && Reel.Step==Step::Found));
        const bool Pass=Button==Key::Tab && (Reel.Step==Step::Pass || Reel.Step==Step::Second);
        const int Count=Attempts;
        const bool Done=Reel.Tick(Dt,Direction,Button==Key::Arrow,Button==Key::Press,
            Button==Key::Hold || Button==Key::Press,Button==Key::Tab,Button==Key::Retry,Button==Key::Skip,[&]
            {
                ++Attempts;
                if (!Story.Transfer(0.,true,true,[&]{return CanGive;})) return false;
                ++Writes;
                return true;
            });
        assert(Exit==Done && Attempts==Count+int(Pass));
        const auto Bytes=Story.Encode();
        if (Pass && CanGive)
        {
            assert(Bytes!=Before);
            Campaign Loaded;
            assert(Loaded.Decode(Bytes.data(),Bytes.size()));
            assert(Loaded.Place==Stop::Projector && Loaded.Mode==Phase::Travel && Loaded.Lead==Story.Lead);
            assert(Loaded.CanStart()==(Loaded.Lead==Hero::Tsarev));
        }
        else assert(Bytes==Before);
        assert(Reel.Lock>=0. && Reel.Lock<=1. && std::abs(Reel.Shift)<=100.);
        if (!Reel.Open()) return;
        assert(Reel.SecondRole()==(Story.Lead==Hero::Utyug));
        assert(Reel.Index>=0 && Reel.Index<8 && (Reel.Index>=4)==Reel.SecondRole());
        assert(Reel.Step==Step::First ? Reel.Pinned==-1 : Reel.Pinned>=0 && Reel.Pinned<4);
        const std::string_view Line=Reel.Prompt();
        assert(!Line.empty() && std::count_if(Line.begin(),Line.end(),[](unsigned char C)
            {return (C&0xc0)!=0x80;})<=60);
    }

    void Choose(int Panel)
    {
        for (int I=0;I<Panel%4;++I) Send(Key::Arrow,1);
        assert(Reel.Index==Panel);
        Send(Key::Press);
    }

    void Compare(int First=2,int Second=6)
    {
        Choose(First);
        assert(Reel.Step==Step::Pass && Reel.Pinned==First);
        Send(Key::Tab);
        Choose(Second);
    }
};

struct Counts { int Pairs=0,Matches=0,Misses=0; };

Counts Passage(int Hz)
{
    Counts Result;
    for (int I=0;I<4;++I) for (int J=4;J<8;++J)
    {
        Booth B(Hz);
        B.Compare(I,J);
        const bool Match=I==2 && J==6;
        assert(B.Reel.Step==(Match ? Step::Align:Step::Second));
        assert(B.Reel.Mistakes==int(!Match) && B.Writes==1);
        ++Result.Pairs;
        Result.Matches+=B.Reel.Step==Step::Align;
        Result.Misses+=B.Reel.Mistakes;
        if (!Match)
        {
            B.Send(Key::Tab);
            assert(B.Reel.Step==Step::First && B.Reel.Index==I);
            B.Send(Key::Retry);
            B.Compare();
            assert(B.Reel.Step==Step::Align && B.Writes==3);
        }
    }
    Booth B(Hz);
    B.Send(Key::Tab);
    B.Send(Key::Arrow,-1);
    for (int I=0;I<Hz;++I) B.Send(Key::Idle,-1);
    assert(B.Reel.Index==3);
    B.Send(Key::Arrow,1);
    assert(B.Reel.Index==0);
    B.Choose(2);
    B.CanGive=false;
    B.Send(Key::Tab);
    assert(B.Reel.Step==Step::Pass && B.Writes==0);
    B.CanGive=true;
    B.Send(Key::Tab);
    B.Send(Key::Arrow,-1);
    assert(B.Reel.Index==7);
    B.CanGive=false;
    B.Send(Key::Tab);
    assert(B.Reel.Step==Step::Second && B.Writes==1);
    B.Send(Key::Press);
    B.Send(Key::Arrow,-1);
    B.Send(Key::Press);
    assert(B.Reel.Step==Step::Align && B.Reel.Mistakes==1);
    B.Send(Key::Tab);
    assert(B.Writes==1);
    return Result;
}

void Restart(int Hz)
{
    for (auto At:{Step::First,Step::Pass,Step::Second,Step::Align,Step::Found})
    {
        Booth B(Hz);
        if (At!=Step::First) B.Choose(2);
        if (At>=Step::Second) B.Send(Key::Tab);
        if (At>=Step::Align) B.Choose(6);
        if (At==Step::Found)
        {
            for (int I=0;I<Hz;++I) B.Send(Key::Idle,-1);
            for (int I=0;I<Hz/2;++I) B.Send(I ? Key::Hold:Key::Press);
        }
        assert(B.Reel.Step==At);
        auto Copy=B;
        Copy.Send(Key::Skip);
        assert(!Copy.Reel.Open() && !Copy.Reel.Solved);
        Copy.Send(Key::Skip);
        Copy.Send(Key::Tab);
        Copy.Send(Key::Retry);
        assert(!Copy.Reel.Open());
        B.Send(Key::Retry);
        const bool Second=At>=Step::Second;
        assert(B.Reel.Step==(Second ? Step::Second:Step::First));
        assert(B.Reel.Index==(Second ? 4:0) && B.Reel.Pinned==(Second ? 2:-1));
        assert(B.Reel.Shift==0. && B.Reel.Lock==0.);
    }
}

void Alignment(int Hz,Counts Results)
{
    Booth B(Hz);
    B.Compare();
    auto& Reel=B.Reel;
    for (double Dt:{0.,-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(!Reel.Tick(Dt,-1,false,true,true,false,false,false,[]{return false;}) && Reel.Shift==0.);
    for (int I=0;I<Hz;++I) B.Send(Key::Hold,-1);
    assert(std::abs(Reel.Shift-44.)<1.e-5 && Reel.Aligned());
    for (int I=0;I<Hz;++I) B.Send(Key::Hold);
    assert(Reel.Lock==0.);
    B.Send();
    B.Send(Key::Press);
    for (int I=0;I<Hz/4;++I) B.Send(Key::Hold);
    assert(Reel.Lock>0.);
    B.Send();
    assert(Reel.Lock==0.);
    B.Send(Key::Press);
    for (int I=0;I<Hz/3;++I) B.Send(Key::Hold,1);
    assert(!Reel.Aligned() && Reel.Lock==0.);
    for (int I=0;I<Hz/3;++I) B.Send(Key::Hold,-1);
    assert(Reel.Aligned() && Reel.Lock==0.);
    for (int I=0;I<Hz;++I) B.Send(Key::Hold);
    assert(Reel.Lock==0.);
    B.Send();
    int Frames=0;
    while (Frames<Hz && Reel.Step==Step::Align)
    {
        B.Send(Frames ? Key::Hold:Key::Press);
        ++Frames;
    }
    assert(Frames==Hz/2 && Reel.Step==Step::Found && Reel.Lock==1.);
    for (int I=0;I<Hz;++I) B.Send(Key::Hold);
    assert(Reel.Open());
    B.Send();
    B.Send(Key::Press);
    B.Send(Key::Press);
    assert(!Reel.Open() && Reel.Solved && B.Writes==1);
    std::printf("%d,%d,%d,%d,%.3f,%d,%.3f,%d\n",Hz,Results.Pairs,Results.Matches,Results.Misses,
                Reel.Shift,Frames,B.Dt*Frames,B.Writes);
    Reel.Start();
    assert(!Reel.Solved && Reel.Pinned==-1 && Reel.Lock==0. && Reel.Shift==0.);
}

void Limits()
{
    Booth B(60);
    B.Compare();
    for (int I=0;I<180;++I) B.Send(Key::Idle,1);
    assert(B.Reel.Shift==-100.);
    for (int I=0;I<360;++I) B.Send(Key::Idle,-1);
    assert(B.Reel.Shift==100.);
    for (double Shift:{41.,47.,40.99,47.01})
    {
        B.Reel.Shift=Shift;
        B.Send(Key::Press);
        assert((B.Reel.Lock>0.)==(Shift>=41. && Shift<=47.));
        B.Send();
    }
}
}

int main()
{
    std::puts("hz,pairs,matches,mismatches,shift_px,lock_frames,lock_seconds,driver_writes");
    for (int Hz:{30,60,120})
    {
        const auto Results=Passage(Hz);
        Restart(Hz);
        Alignment(Hz,Results);
    }
    Limits();
}
