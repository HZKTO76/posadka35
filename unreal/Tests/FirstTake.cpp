// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG Tests/FirstTake.cpp -o /tmp/FirstTake
// /tmp/FirstTake > FirstTake.csv
// /tmp/FirstTake --key > FirstKey.csv
#include "../Source/Posadka35/PosadkaFirstTake.h"
#include "../Source/Posadka35/PosadkaTwoKeys.h"
#include <array>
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

Text Pass(int Hz,Hero Lead,bool Hit,int Press,int Release,bool Report)
{
    const bool Artist=Lead==Hero::Tsarev;
    const int Signal=8*Hz,Latest=41*Hz/4;
    const bool Held=Press>=Signal && Press<=Latest;
    const double Contact=10.25;
    const double Pause=Held ? std::clamp(Release/double(Hz)-Contact,0.,1.2):0.;
    const int Last=int(std::ceil((12.+Pause)*Hz-1.e-6));
    const double Dt=1.f/Hz;
    FirstTake F;
    F.Start(Lead,false);
    int T=0,Stops=0;
    while (F.Open())
    {
        const double Now=T/double(Hz);
        const double Wait=std::clamp(Now-Contact,0.,Pause);
        assert(T<Last && std::abs(F.Time+F.KeyWait()-Now)<2.e-6);
        assert(std::abs(F.KeyWait()-Wait)<1.e-6);
        const bool Grip=Held && T>Press && T<=Release && Now<Contact+1.2-1.e-6;
        assert(F.HoldingKey()==Grip);
        assert(F.WaitingKey()==(Grip && Now>=Contact));
        if (F.WaitingKey())
        {
            assert(F.Time==Contact && Text(F.Line()).starts_with("Держи второй ключ"));
            ++Stops;
        }
        const Text Prompt=F.Prompt();
        if (T==Signal-1) assert(Prompt==(Hit ? "Идёт запись":
            (Artist ? "Запоздал со знаком. Начало срезано.":"Запись пошла поздно. Начало срезано.")));
        if (T==Signal && Press>=Signal) assert(Prompt.starts_with("Зажми E"));
        if (Now>=11.45) assert(Prompt=="Идёт запись");
        if (Grip) assert(Prompt.starts_with("Отпусти E") && Prompt.ends_with(Artist ? "Передай ключ":"Прими ключ"));
        if (Held && T>Release && Now<Contact) assert(Prompt.starts_with("Довериться"));
        const bool Down=(Hit && T==(Artist?3:4)*Hz) || (T>=Press && T<Release);
        const double Before=F.Time;
        F.Advance(Dt,Down,false,false);
        assert(F.Time>=Before && F.KeyWait()<=1.2);
        ++T;
    }
    assert(T==Last && F.Time==12. && std::abs(F.KeyWait()-Pause)<1.e-6);
    assert(F.Hesitated()==(Pause+1.e-6>=.45) && F.Good()==Hit && F.Late()!=Hit);
    assert(!F.WaitingKey() && !F.HoldingKey());
    F.Close();
    Campaign C;
    C.Mode=Phase::Scene;
    const Text Words=F.Playback(C,"base");
    assert(Words.starts_with(Hit ? "Слышишь":"Кассета") && Words.size()<116);
    if (Report) std::printf("%d,%s,%d,%d,%d,%d,%.6f,%d,%d,\"%s\"\n",Hz,Artist?"tsarev":"utyug",
        Hit,Press,Release,Stops,F.KeyWait(),F.Hesitated(),T,Words.data());
    return Words;
}

void Key(int Hz,bool Report)
{
    std::array<Text,8> Replies;
    int Count=0;
    for (auto Lead:{Hero::Tsarev,Hero::Utyug})
    {
        for (bool Hit:{true,false})
        {
            const int Start=8*Hz,Contact=41*Hz/4,Long=14*Hz;
            const auto Check=[&](int Press,int Release){return Pass(Hz,Lead,Hit,Press,Release,Report);};
            const Text Trust=Check(Long,Long),Pause=Check(Start,Long);
            Replies[Count++]=Trust;
            Replies[Count++]=Pause;
            assert(Check(Start-1,Long)==Trust); // зажата до новой подсказки
            assert(Check(Start,9*Hz)==Trust); // отпустил ещё на общем плане
            assert(Check(Start,Contact)==Trust);
            assert(Check(Contact,Contact+1)==Trust);
            assert(Check(Contact,Long)==Pause); // край встречи, в т.ч. 30 Гц
            assert(Check(Contact+1,Long)==Trust);
            assert(Check(Start,107*Hz/10-1)==Trust);
            assert(Check(Start,107*Hz/10)==Pause);
        }
        for (bool Skip:{false,true})
        {
            FirstTake F;
            F.Start(Lead,false);
            for (int T=0;T<11*Hz;++T) assert(F.Advance(1.f/Hz,T>=8*Hz,false,false));
            assert(F.WaitingKey() && F.Hesitated());
            assert(F.Advance(1.f/Hz,true,Skip,true)==!Skip);
            if (Skip) F.Close();
            assert(!F.HoldingKey() && !F.Hesitated() && F.KeyWait()==0. && F.Time==0.);
            assert(Skip ? !F.Open() : (F.Lead==Lead && F.Early() && !F.Late()));
        }
    }
    for (int I=0;I<Count;++I) for (int J=0;J<I;++J) assert(Replies[I]!=Replies[J]);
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
    const bool Held=argc==3 && Text(argv[2])=="--hold";
    if ((argc==2 || Held) && Text(argv[1])=="--lines")
    {
        // Render samples at the middle of each 12 fps frame from a 120 Hz run.
        FirstTake F;
        F.Start(Hero::Tsarev,false);
        for (int T=0;T<(Held ? 1560:1440);++T)
        {
            if (T%10==5) std::printf("%.6f\t%s\t%s\t%s\n",F.Time+F.KeyWait(),Name(F.Speaker()),F.Line(),F.Prompt());
            F.Advance(1./120.,T==420 || (Held && T>=1080 && T<1350),false,false);
        }
        return !F.Open() && F.Good() && std::abs(F.KeyWait()-double(Held))<1.e-6 ? 0:1;
    }
    const bool Keys=argc==2 && Text(argv[1])=="--key";
    if (argc!=1 && !Keys) return 2;
    if (Keys) std::puts("hz,lead,rec,press,release,contact_frames,wait_s,hesitated,total_frames,reply");
    for (int Hz:{30,60,120}) Key(Hz,Keys);
    if (Keys) return 0;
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
