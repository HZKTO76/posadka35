// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG Tests/FirstTake.cpp -o /tmp/FirstTake
// /tmp/FirstTake > FirstTake.csv
#include "../Source/Posadka35/PosadkaFirstTake.h"
#include "../Source/Posadka35/PosadkaTwoKeys.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using Text=std::string_view;

void Run(int Hz,Hero Lead,int Edge,bool Held,int Release)
{
    const bool Artist=Lead==Hero::Tsarev;
    const int First=(Artist ? 3:4)*Hz,Last=First+Hz;
    const bool Success=Edge>=First && Edge<Last && (!Held || Release<Edge);
    FirstTake F;
    F.Start(Lead,Held);
    assert(F.Open() && F.Time==0. && F.Lead==Lead && !F.Good() && !F.Late());
    assert(Text(F.Prompt()).find("E")!=Text::npos);
    const double Dt=1.f/Hz;
    int Frames=0,Missing=0,Window=0;
    while (F.Open())
    {
        assert(Frames<12*Hz && std::abs(F.Time-Frames/double(Hz))<1.e-6);
        if (F.Window())
        {
            assert(Frames>=First && Frames<Last);
            assert(std::abs(F.Remaining()-(Last-Frames)/double(Hz))<1.e-6);
            ++Window;
        }
        else assert(F.Remaining()==0.);
        const auto Speaker=Frames>=2*Hz && Frames<4*Hz ? Hero::Utyug:Hero::Tsarev;
        assert(F.Speaker()==Speaker && *F.Prompt());
        const Text Words=F.Line();
        if (Frames>=4*Hz && Frames<6*Hz) assert(Words=="Утюгу. Первому ряду.");
        if (Frames==8*Hz) assert(Words.starts_with(Success ? "Пусть дождь":"…"));
        if (Frames>=9*Hz) assert(Words.find("второй ключ")!=Text::npos);
        if (Words.empty())
        {
            assert(!Success && Frames>=6*Hz && Frames<6.72*Hz);
            ++Missing;
        }
        if (Frames==54*Hz/10 || Frames==56*Hz/10 || Frames==59*Hz/10)
            assert(F.Good()==Success && F.Late()!=Success && F.Speaker()==Hero::Tsarev);
        const bool Down=(Held && Frames<Release) || Frames==Edge;
        const bool Active=F.Advance(Dt,Down,false,false);
        ++Frames;
        assert(Active==(Frames<12*Hz));
    }
    assert(Frames==12*Hz && F.Time==12. && F.Good()==Success && F.Late()!=Success);
    assert(Missing==(Success ? 0:int(std::ceil(.72*Hz))));
    assert(Window==(Success ? Edge-First+1:Hz));
    assert(!F.Advance(Dt,true,false,true) && !*F.Line() && !*F.Prompt());
    F.Close();
    Campaign C;
    C.Mode=Phase::Scene;
    assert(Text(F.Playback(C,"base")).starts_with(Success ? "Слышишь":"Кассета"));
    C.Time=4.;
    assert(Text(F.Playback(C,"base"))=="base");
    C.Place=Stop::Station;
    C.Time=0.;
    assert(Text(F.Playback(C,"base"))=="base");
    std::printf("%d,%s,%d,%d,%d,%d,%d,%d,%d\n",Hz,Artist ? "tsarev":"utyug",Edge,Held,Release,
                Window,F.Good(),Missing,Frames);
}

void Replay(int Hz,Hero Lead)
{
    const double Dt=1.f/Hz;
    FirstTake F;
    assert(!F.Open() && !F.Advance(Dt,true,false,false));
    F.Start(Lead,false);
    for (double Delta:{0.,-Dt,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()})
        assert(F.Advance(Delta,true,false,false) && F.Time==0.);
    for (int I=0;I<10*Hz;++I) assert(F.Advance(Dt,false,false,false));
    assert(F.Late() && F.Advance(Dt,true,false,true));
    assert(F.Early() && F.Lead==Lead && F.Time==0. && !F.Late());
    while (!F.Window()) assert(F.Advance(Dt,true,false,false));
    assert(F.Advance(Dt,true,false,false) && !F.Good());
    assert(F.Advance(Dt,false,false,false) && !F.Early());
    assert(F.Advance(Dt,true,false,false) && F.Good());
    assert(!F.Advance(Dt,false,true,true) && !F.Open());
    F.Close();
    Campaign C;
    C.Mode=Phase::Scene;
    assert(Text(F.Playback(C,"skip"))=="skip");
}
}

int main(int argc,char** argv)
{
    if (argc==2 && Text(argv[1])=="--lines")
    {
        // Render samples at the middle of each 12 fps frame from a 120 Hz run.
        FirstTake F;
        F.Start(Hero::Tsarev,false);
        for (int T=0;T<1440;++T)
        {
            if (T%10==5) std::printf("%.6f\t%s\t%s\t%s\n",F.Time,Name(F.Speaker()),F.Line(),F.Prompt());
            F.Advance(1./120.,T==420,false,false);
        }
        return !F.Open() && F.Good() ? 0:1;
    }
    if (argc!=1) return 2;
    std::puts("hz,lead,press_frame,held_at_start,release_frame,window_frames,success,clipped_frames,total_frames");
    for (int Hz:{30,60,120}) for (auto Lead:{Hero::Tsarev,Hero::Utyug})
    {
        const int Signal=Hz*(Lead==Hero::Tsarev ? 3:4);
        for (int Edge:{-1,Signal-1,Signal,Signal+Hz-1,Signal+Hz}) Run(Hz,Lead,Edge,false,0);
        Run(Hz,Lead,Signal,true,12*Hz);
        Run(Hz,Lead,Signal,true,Signal-1);
        Replay(Hz,Lead);
    }
}
